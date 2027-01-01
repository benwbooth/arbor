"""Check normal lock release and locker termination in a private headless session."""
from pathlib import Path
import os
import socket
import struct
import subprocess
import sys
import tempfile
import time


def request(client, obj, opcode, body):
    client.sendall(struct.pack("=II", obj, ((8 + len(body)) << 16) | opcode) + body)


def receive(client):
    obj, header = struct.unpack("=II", client.recv(8, socket.MSG_WAITALL))
    size = (header >> 16) - 8
    return obj, header & 65535, client.recv(size, socket.MSG_WAITALL) if size else b""


def lock(path, expected):
    client = socket.socket(socket.AF_UNIX)
    client.settimeout(2)
    client.connect(str(path))
    request(client, 1, 1, struct.pack("=I", 2))
    interface = b"ext_session_lock_manager_v1\0"
    while True:
        obj, op, payload = receive(client)
        if obj == 2 and op == 0 and payload[8:].startswith(interface):
            break
    name = struct.unpack_from("=I", payload)[0]
    request(client, 2, 0, struct.pack("=II", name, len(interface)) +
            interface.ljust((len(interface) + 3) & ~3, b"\0") + struct.pack("=II", 1, 3))
    request(client, 3, 1, struct.pack("=I", 4))
    while True:
        obj, op, _ = receive(client)
        if obj == 4:
            if op != expected:
                raise RuntimeError(f"Expected lock event {expected}, received {op}")
            return client


with tempfile.TemporaryDirectory() as root:
    path = Path(root) / "wayland-test"
    env = dict(HOME=root, XDG_RUNTIME_DIR=root, PATH=os.environ["PATH"],
               ARBOR_WAYLAND_DISPLAY=path.name)
    with subprocess.Popen([sys.argv[1], "--headless"], env=env) as arbor:
        try:
            for _ in range(100):
                if path.is_socket():
                    break
                time.sleep(.02)
            with lock(path, 0) as owner:
                request(owner, 4, 2, b"")
                request(owner, 1, 0, struct.pack("=I", 5))
                while receive(owner)[0] != 5:
                    pass
            with lock(path, 0):
                pass
            time.sleep(.2)
            with lock(path, 1):
                pass
            print("Normal unlock and lock retention after client exit passed")
        finally:
            arbor.terminate()
