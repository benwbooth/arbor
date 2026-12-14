#!/usr/bin/env python3
"""
Automated end-to-end interactive Wayland protocol test for arbor-ben:
1. Launches arbor_ben --headless at 5120x2160 with real libxkbcommon.so.0.
2. Connects a real Wayland client over WAYLAND_DISPLAY:
   - Verifies wp_fractional_scale_v1 sends preferred_scale(156) (130%) and wl_output.scale(2).
   - Verifies wl_keyboard.keymap delivers a valid XKB v1 keymap fd via SCM_RIGHTS.
   - Maps a zwlr_layer_surface_v1 ("hearth-menubar", Top layer, anchor=TOP|LEFT|RIGHT, height=28).
   - Drives real pointer motion + click via `arbor_ben msg InjectPointer 16 14` and `InjectClick 16 14`.
   - Verifies wl_pointer.enter + motion + button (press/release) + frame with exact local coords (16, 14).
   - Tests xdg_wm_base.create_positioner + xdg_surface.get_popup + zwlr_layer_surface_v1.get_popup.
   - Tests clicking an interactive overlay layer_surface (keyboard_interactivity=2) + InjectKey 30.
"""
import array
import os
import select
import socket
import struct
import subprocess
import sys
import tempfile
import time

def wl_pack_str(s: str) -> bytes:
    b = s.encode("utf-8") + b"\x00"
    pad = (4 - (len(b) % 4)) % 4
    return struct.pack("<I", len(b)) + b + (b"\x00" * pad)

def wl_pack_msg(obj_id: int, opcode: int, payload: bytes = b"") -> bytes:
    size = 8 + len(payload)
    return struct.pack("<II", obj_id, (size << 16) | opcode) + payload

class WlTestClient:
    def __init__(self, sock_path: str):
        self.sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        self.sock.connect(sock_path)
        self.sock.setblocking(False)
        self.buf = bytearray()
        self.fds = []
        self.next_id = 2
        self.globals = {}
        self.events = []

    def alloc_id(self) -> int:
        oid = self.next_id
        self.next_id += 1
        return oid

    def send(self, obj_id: int, opcode: int, payload: bytes = b"", fd: int = None):
        data = wl_pack_msg(obj_id, opcode, payload)
        if fd is not None:
            anc = [(socket.SOL_SOCKET, socket.SCM_RIGHTS, array.array("i", [fd]))]
            self.sock.sendmsg([data], anc)
        else:
            self.sock.sendall(data)

    def pump(self, timeout: float = 0.2):
        deadline = time.time() + timeout
        while True:
            rem = deadline - time.time()
            if rem <= 0:
                break
            r, _, _ = select.select([self.sock], [], [], min(rem, 0.05))
            if not r:
                continue
            try:
                data, ancdata, _, _ = self.sock.recvmsg(65536, socket.CMSG_SPACE(64))
            except BlockingIOError:
                continue
            if not data:
                break
            self.buf.extend(data)
            for cmsg_level, cmsg_type, cmsg_data in ancdata:
                if cmsg_level == socket.SOL_SOCKET and cmsg_type == socket.SCM_RIGHTS:
                    arr = array.array("i")
                    arr.frombytes(cmsg_data[:len(cmsg_data) - (len(cmsg_data) % arr.itemsize)])
                    self.fds.extend(arr)
            self._parse()

    def _parse(self):
        pos = 0
        while pos + 8 <= len(self.buf):
            obj_id, sz_op = struct.unpack_from("<II", self.buf, pos)
            op = sz_op & 0xFFFF
            sz = (sz_op >> 16) & 0xFFFF
            if sz < 8 or pos + sz > len(self.buf):
                break
            payload = bytes(self.buf[pos + 8:pos + sz])
            self.events.append((obj_id, op, payload))
            pos += sz
        if pos > 0:
            del self.buf[:pos]

    def close(self):
        for fd in self.fds:
            try:
                os.close(fd)
            except OSError:
                pass
        self.sock.close()

def main():
    arbor_bin = "/tmp/arbor-w1-wt/out/arbor_ben"
    runtime_dir = tempfile.mkdtemp(prefix="arbor-w1-test-")
    wdisp = f"wayland-arbor-test-{os.getpid()}"
    ipc_sock = os.path.join(runtime_dir, f"arbor.{wdisp}.sock")

    env = os.environ.copy()
    env["XDG_RUNTIME_DIR"] = runtime_dir
    env["ARBOR_WAYLAND_DISPLAY"] = wdisp
    env["ARBOR_SOCKET"] = ipc_sock
    env["ARBOR_HEADLESS"] = "1"
    env["ARBOR_WIDTH"] = "5120"
    env["ARBOR_HEIGHT"] = "2160"
    env.pop("ARBOR_SCALE", None)
    xkb_dir = "/nix/store/2crlnsk5l7xhmig18drssz3n1hfvk3x5-libxkbcommon-1.13.2/lib"
    if os.path.isdir(xkb_dir):
        env["LD_LIBRARY_PATH"] = xkb_dir + ":" + env.get("LD_LIBRARY_PATH", "")

    proc = subprocess.Popen(
        [arbor_bin, "--headless"],
        env=env,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
    )
    try:
        wl_sock = os.path.join(runtime_dir, wdisp)
        for _ in range(50):
            if os.path.exists(wl_sock) and os.path.exists(ipc_sock):
                break
            time.sleep(0.05)
        assert os.path.exists(wl_sock), "Wayland socket did not appear"
        assert os.path.exists(ipc_sock), "IPC socket did not appear"

        cli = WlTestClient(wl_sock)
        reg_id = cli.alloc_id()
        cli.send(1, 1, struct.pack("<I", reg_id))  # wl_display.get_registry
        cli.pump(0.15)

        for oid, op, payload in cli.events:
            if oid == reg_id and op == 0:
                name, slen = struct.unpack_from("<II", payload, 0)
                iface = payload[8:8 + slen - 1].decode("utf-8")
                ver_off = 8 + ((slen + 3) // 4) * 4
                ver = struct.unpack_from("<I", payload, ver_off)[0]
                cli.globals[iface] = (name, ver)

        print("GLOBALS:", sorted(cli.globals.keys()))
        assert "wp_fractional_scale_manager_v1" in cli.globals
        assert "zwlr_layer_shell_v1" in cli.globals
        assert "xdg_wm_base" in cli.globals

        def bind(iface):
            name, ver = cli.globals[iface]
            nid = cli.alloc_id()
            cli.send(reg_id, 0, struct.pack("<I", name) + wl_pack_str(iface) + struct.pack("<II", ver, nid))
            return nid

        comp_id = bind("wl_compositor")
        shm_id = bind("wl_shm")
        layer_shell_id = bind("zwlr_layer_shell_v1")
        seat_id = bind("wl_seat")
        output_id = bind("wl_output")
        frac_mgr_id = bind("wp_fractional_scale_manager_v1")
        xdg_wm_id = bind("xdg_wm_base")

        ptr_id = cli.alloc_id()
        cli.send(seat_id, 0, struct.pack("<I", ptr_id))  # get_pointer
        kb_id = cli.alloc_id()
        cli.send(seat_id, 1, struct.pack("<I", kb_id))  # get_keyboard

        cli.events.clear()
        cli.pump(0.2)

        # Verify wl_output.scale(2)
        out_scales = [struct.unpack_from("<I", p, 0)[0] for o, op, p in cli.events if o == output_id and op == 2]
        print("WL_OUTPUT_SCALES:", out_scales)
        assert out_scales == [2], f"Expected wl_output.scale=2 at 5120x2160, got {out_scales}"

        # Verify wl_keyboard.keymap (opcode 0) + valid XKB fd
        km_evts = [(op, struct.unpack_from("<II", p, 0)) for o, op, p in cli.events if o == kb_id and op == 0]
        print("WL_KEYBOARD_KEYMAP_EVENTS:", km_evts, "FDS:", len(cli.fds))
        assert len(km_evts) == 1, "Missing wl_keyboard.keymap event"
        km_fmt, km_size = km_evts[0][1]
        assert km_fmt == 1, f"Expected XKB_V1 format=1, got {km_fmt}"
        assert len(cli.fds) >= 1, "No keymap fd received via SCM_RIGHTS"
        km_fd = cli.fds.pop(0)
        km_bytes = os.pread(km_fd, km_size, 0)
        os.close(km_fd)
        km_text = km_bytes.rstrip(b"\x00").decode("utf-8", errors="replace")
        print(f"XKB_KEYMAP_LEN={len(km_text)} HEAD={km_text[:60]!r}")
        assert km_text.startswith("xkb_keymap {"), "Invalid XKB keymap header"
        assert "xkb_keycodes" in km_text and "xkb_symbols" in km_text, "XKB keymap missing sections"
        # Verify libxkbcommon parses the received memfd keymap cleanly
        if os.path.isdir(xkb_dir):
            import ctypes
            xkb = ctypes.CDLL(os.path.join(xkb_dir, "libxkbcommon.so.0"))
            xkb.xkb_context_new.restype = ctypes.c_void_p
            xkb.xkb_keymap_new_from_string.restype = ctypes.c_void_p
            xctx = xkb.xkb_context_new(0)
            xkm = xkb.xkb_keymap_new_from_string(ctypes.c_void_p(xctx), km_text.encode("utf-8"), 1, 0)
            assert xkm is not None and xkm != 0, "libxkbcommon failed to parse received keymap fd"
            print("XKB_KEYMAP_PARSED_BY_LIBXKBCOMMON: OK")

        # Create hearth-menubar layer surface + fractional scale object
        surf_id = cli.alloc_id()
        cli.send(comp_id, 0, struct.pack("<I", surf_id))  # create_surface
        frac_id = cli.alloc_id()
        cli.send(frac_mgr_id, 1, struct.pack("<II", frac_id, surf_id))  # get_fractional_scale

        ls_id = cli.alloc_id()
        cli.send(layer_shell_id, 0, struct.pack("<IIII", ls_id, surf_id, output_id, 2) + wl_pack_str("hearth-menubar"))
        cli.send(ls_id, 0, struct.pack("<II", 0, 28))     # set_size(0, 28)
        cli.send(ls_id, 1, struct.pack("<I", 1 | 4 | 8))  # set_anchor(TOP|LEFT|RIGHT)
        cli.send(ls_id, 2, struct.pack("<i", 28))         # set_exclusive_zone(28)
        cli.send(surf_id, 6)                              # commit (initial configure)

        cli.events.clear()
        cli.pump(0.2)

        # Verify wp_fractional_scale_v1.preferred_scale(156)
        frac_scales = [struct.unpack_from("<I", p, 0)[0] for o, op, p in cli.events if o == frac_id and op == 0]
        print("PREFERRED_SCALES:", frac_scales)
        assert frac_scales == [156], f"Expected preferred_scale(156), got {frac_scales}"

        # Verify layer_surface configure
        ls_cfg = [struct.unpack_from("<III", p, 0) for o, op, p in cli.events if o == ls_id and op == 0]
        print("LAYER_CONFIGURE:", ls_cfg)
        assert len(ls_cfg) >= 1, "Missing layer_surface configure"
        serial, cfg_w, cfg_h = ls_cfg[0]
        assert cfg_w == 3938 and cfg_h == 28, f"Expected logical 3938x28, got {cfg_w}x{cfg_h}"
        cli.send(ls_id, 6, struct.pack("<I", serial))  # ack_configure

        # Attach a real wl_shm buffer and commit so hearth-menubar is mapped
        shm_fd = os.memfd_create("menubar-shm")
        bw, bh = 3938, 28
        stride = bw * 4
        os.ftruncate(shm_fd, stride * bh)
        pool_id = cli.alloc_id()
        cli.send(shm_id, 0, struct.pack("<Ii", pool_id, stride * bh), fd=shm_fd)
        os.close(shm_fd)
        buf_id = cli.alloc_id()
        cli.send(pool_id, 0, struct.pack("<IiiiiI", buf_id, 0, bw, bh, stride, 0))
        cli.send(surf_id, 1, struct.pack("<Iii", buf_id, 0, 0))  # attach
        cli.send(surf_id, 6)  # commit
        cli.pump(0.15)

        # Drive pointer motion + click via arbor msg InjectPointer / InjectClick!
        cli.events.clear()
        r1 = subprocess.run([arbor_bin, "msg", "InjectPointer", "16", "14"], env=env, capture_output=True, text=True, check=True)
        print("IPC InjectPointer:", r1.stdout.strip())
        r2 = subprocess.run([arbor_bin, "msg", "InjectClick", "16", "14"], env=env, capture_output=True, text=True, check=True)
        print("IPC InjectClick:", r2.stdout.strip())
        cli.pump(0.2)

        ptr_evts = []
        for o, op, p in cli.events:
            if o == ptr_id:
                if op == 0:
                    ser, sf, fx, fy = struct.unpack_from("<IIii", p, 0)
                    ptr_evts.append(("enter", sf, fx / 256.0, fy / 256.0))
                elif op == 1:
                    ser, sf = struct.unpack_from("<II", p, 0)
                    ptr_evts.append(("leave", sf))
                elif op == 2:
                    t, fx, fy = struct.unpack_from("<Iii", p, 0)
                    ptr_evts.append(("motion", fx / 256.0, fy / 256.0))
                elif op == 3:
                    ser, t, btn, st = struct.unpack_from("<IIII", p, 0)
                    ptr_evts.append(("button", btn, st))
                elif op == 5:
                    ptr_evts.append(("frame",))
        print("POINTER_EVENTS:", ptr_evts)

        assert ("enter", surf_id, 16.0, 14.0) in ptr_evts, f"Missing enter(16,14) in {ptr_evts}"
        assert ("motion", 16.0, 14.0) in ptr_evts, f"Missing motion(16,14) in {ptr_evts}"
        assert ("button", 272, 1) in ptr_evts, f"Missing button press in {ptr_evts}"
        assert ("button", 272, 0) in ptr_evts, f"Missing button release in {ptr_evts}"
        assert ptr_evts.count(("frame",)) >= 4, f"Missing wl_pointer.frame events in {ptr_evts}"

        # Test xdg_popup dropdown attached to hearth-menubar via zwlr_layer_surface_v1.get_popup!
        pop_surf = cli.alloc_id()
        cli.send(comp_id, 0, struct.pack("<I", pop_surf))
        pos_id = cli.alloc_id()
        cli.send(xdg_wm_id, 1, struct.pack("<I", pos_id))  # create_positioner
        cli.send(pos_id, 1, struct.pack("<ii", 220, 180))  # set_size(220, 180)
        cli.send(pos_id, 2, struct.pack("<iiii", 8, 0, 40, 28))  # set_anchor_rect
        cli.send(pos_id, 3, struct.pack("<I", 6))  # anchor=bottom_left
        cli.send(pos_id, 4, struct.pack("<I", 8))  # gravity=bottom_right
        pop_xdg = cli.alloc_id()
        cli.send(xdg_wm_id, 2, struct.pack("<II", pop_xdg, pop_surf))
        pop_id = cli.alloc_id()
        cli.send(pop_xdg, 2, struct.pack("<III", pop_id, 0, pos_id))  # get_popup(parent=0)
        cli.send(ls_id, 5, struct.pack("<I", pop_id))  # zwlr_layer_surface_v1.get_popup
        cli.send(pop_surf, 6)  # commit
        cli.events.clear()
        cli.pump(0.2)
        pop_cfgs = [struct.unpack_from("<iiii", p, 0) for o, op, p in cli.events if o == pop_id and op == 0]
        print("XDG_POPUP_CONFIGURE:", pop_cfgs)
        assert pop_cfgs == [(8, 28, 220, 180)], f"Expected popup configure (8,28,220,180), got {pop_cfgs}"

        # Test interactive overlay layer surface (Spotlight) keyboard focus on click + InjectKey!
        ov_surf = cli.alloc_id()
        cli.send(comp_id, 0, struct.pack("<I", ov_surf))
        ov_ls = cli.alloc_id()
        cli.send(layer_shell_id, 0, struct.pack("<IIII", ov_ls, ov_surf, output_id, 3) + wl_pack_str("hearth-spotlight"))
        cli.send(ov_ls, 0, struct.pack("<II", 600, 80))
        cli.send(ov_ls, 4, struct.pack("<I", 2))  # keyboard_interactivity = ON_DEMAND(2)
        cli.send(ov_surf, 6)
        cli.pump(0.15)
        # Attach small shm buffer so overlay is mapped at center of 3938x1661 -> x=1669, y=790
        ov_fd = os.memfd_create("overlay-shm")
        os.ftruncate(ov_fd, 600 * 80 * 4)
        ov_pool = cli.alloc_id()
        cli.send(shm_id, 0, struct.pack("<Ii", ov_pool, 600 * 80 * 4), fd=ov_fd)
        os.close(ov_fd)
        ov_buf = cli.alloc_id()
        cli.send(ov_pool, 0, struct.pack("<IiiiiI", ov_buf, 0, 600, 80, 600 * 4, 0))
        cli.send(ov_surf, 1, struct.pack("<Iii", ov_buf, 0, 0))
        cli.send(ov_surf, 6)
        cli.pump(0.15)

        cli.events.clear()
        subprocess.run([arbor_bin, "msg", "InjectClick", "1900", "820"], env=env, capture_output=True, text=True, check=True)
        subprocess.run([arbor_bin, "msg", "InjectKey", "30"], env=env, capture_output=True, text=True, check=True)
        cli.pump(0.2)

        kb_enters = [struct.unpack_from("<II", p, 0)[1] for o, op, p in cli.events if o == kb_id and op == 1]
        kb_keys = [struct.unpack_from("<IIII", p, 0)[2:] for o, op, p in cli.events if o == kb_id and op == 3]
        print("OVERLAY_KB_ENTER:", kb_enters, "OVERLAY_KB_KEYS:", kb_keys)
        assert ov_surf in kb_enters, f"Expected keyboard enter on overlay surface {ov_surf}, got {kb_enters}"
        assert (30, 1) in kb_keys and (30, 0) in kb_keys, f"Expected key 30 press+release, got {kb_keys}"

        cli.close()
        print("ALL INTERACTIVE WAYLAND TESTS PASSED!")
    finally:
        proc.terminate()
        try:
            proc.wait(timeout=2)
        except subprocess.TimeoutExpired:
            proc.kill()

if __name__ == "__main__":
    main()
