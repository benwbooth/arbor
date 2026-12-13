#include "ben_common.hpp"

int64_t wl_server___i32_sext(int64_t v) {
  BEN_TRACE_FN("wl_server___i32_sext", "src/wl_server.ben", 155);
  BEN_TRACE_LINE(156);
  auto u = (v & static_cast<int64_t>(4294967295LL));
  BEN_TRACE_LINE(157);
  if ((u >= static_cast<int64_t>(2147483648LL))) {
    return (u - static_cast<int64_t>(4294967296LL));
  }
  BEN_TRACE_LINE(159);
  return u;
}

WlLibc wl_server__wl_load_libc() {
  BEN_TRACE_FN("wl_server__wl_load_libc", "src/wl_server.ben", 161);
  BEN_TRACE_LINE(162);
  auto h = ben::ffi_dlopen(ben::String("libc.so.6"));
  return WlLibc{ben::ffi_dlsym(h, ben::String("socket")), ben::ffi_dlsym(h, ben::String("bind")), ben::ffi_dlsym(h, ben::String("connect")), ben::ffi_dlsym(h, ben::String("listen")), ben::ffi_dlsym(h, ben::String("accept")), ben::ffi_dlsym(h, ben::String("recvmsg")), ben::ffi_dlsym(h, ben::String("send")), ben::ffi_dlsym(h, ben::String("close")), ben::ffi_dlsym(h, ben::String("unlink")), ben::ffi_dlsym(h, ben::String("open")), ben::ffi_dlsym(h, ben::String("flock")), ben::ffi_dlsym(h, ben::String("stat")), ben::ffi_dlsym(h, ben::String("fcntl")), ben::ffi_dlsym(h, ben::String("poll")), ben::ffi_dlsym(h, ben::String("mmap")), ben::ffi_dlsym(h, ben::String("munmap")), ben::ffi_dlsym(h, ben::String("memmove")), ben::ffi_dlsym(h, ben::String("clock_gettime"))};
}

int64_t wl_server__wl_now_ms(const WlLibc& libc) {
  BEN_TRACE_FN("wl_server__wl_now_ms", "src/wl_server.ben", 185);
  BEN_TRACE_LINE(186);
  int64_t ms = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(187);
  {
    auto ts = ben::ffi_alloc(static_cast<int64_t>(16LL));
    (void)(ben::ffi_call2(libc.fn_clock_gettime, static_cast<int64_t>(1LL), ts));
    auto sec = ben::ffi_read_i64(ts, static_cast<int64_t>(0LL));
    auto nsec = ben::ffi_read_i64(ts, static_cast<int64_t>(8LL));
    ben::ffi_free(ts);
    ms = ((sec * static_cast<int64_t>(1000LL)) + (nsec / static_cast<int64_t>(1000000LL)));
  }
  BEN_TRACE_LINE(195);
  return ms;
}

void wl_server__wl_set_nonblock(const WlLibc& libc, int64_t fd) {
  BEN_TRACE_FN("wl_server__wl_set_nonblock", "src/wl_server.ben", 197);
  BEN_TRACE_LINE(198);
  if ((fd < static_cast<int64_t>(0LL))) {
    return;
  }
  BEN_TRACE_LINE(200);
  {
    auto fl = wl_server___i32_sext(ben::ffi_call3(libc.fn_fcntl, fd, static_cast<int64_t>(3LL), static_cast<int64_t>(0LL)));
    if ((fl >= static_cast<int64_t>(0LL))) {
      (void)(ben::ffi_call3(libc.fn_fcntl, fd, static_cast<int64_t>(4LL), (fl | static_cast<int64_t>(2048LL))));
    }
    (void)(ben::ffi_call3(libc.fn_fcntl, fd, static_cast<int64_t>(2LL), static_cast<int64_t>(1LL)));
  }
}

bool wl_server__wl_socket_is_live(const WlLibc& libc, const ben::String& path) {
  BEN_TRACE_FN("wl_server__wl_socket_is_live", "src/wl_server.ben", 208);
  BEN_TRACE_LINE(209);
  if ((path.empty() || (libc.fn_connect == static_cast<int64_t>(0LL)))) {
    return false;
  }
  BEN_TRACE_LINE(211);
  auto alive = false;
  BEN_TRACE_LINE(212);
  {
    auto pfd = wl_server___i32_sext(ben::ffi_call3(libc.fn_socket, static_cast<int64_t>(1LL), static_cast<int64_t>(526337LL), static_cast<int64_t>(0LL)));
    if ((pfd >= static_cast<int64_t>(0LL))) {
      auto addr = ben::ffi_alloc(static_cast<int64_t>(110LL));
      ben::ffi_memset(addr, static_cast<int64_t>(0LL), static_cast<int64_t>(110LL));
      ben::ffi_write_u8(addr, static_cast<int64_t>(0LL), static_cast<int64_t>(1LL));
      ben::ffi_write_u8(addr, static_cast<int64_t>(1LL), static_cast<int64_t>(0LL));
      auto plen = __ben_field_or_len(path);
      if ((plen > static_cast<int64_t>(107LL))) {
        plen = static_cast<int64_t>(107LL);
      }
      ben::ffi_memcpy((addr + static_cast<int64_t>(2LL)), ben::ffi_cstr(path), plen);
      auto cr = wl_server___i32_sext(ben::ffi_call3(libc.fn_connect, pfd, addr, static_cast<int64_t>(110LL)));
      ben::ffi_free(addr);
      (void)(ben::ffi_call1(libc.fn_close, pfd));
      if ((cr == static_cast<int64_t>(0LL))) {
        alive = true;
      }
    }
  }
  BEN_TRACE_LINE(229);
  return alive;
}

int64_t wl_server__wl_acquire_lock(const WlLibc& libc, const ben::String& path) {
  BEN_TRACE_FN("wl_server__wl_acquire_lock", "src/wl_server.ben", 232);
  BEN_TRACE_LINE(233);
  if (((path.empty() || (libc.fn_open == static_cast<int64_t>(0LL))) || (libc.fn_flock == static_cast<int64_t>(0LL)))) {
    return (-static_cast<int64_t>(1LL));
  }
  BEN_TRACE_LINE(235);
  auto lock_path = (ben::to_str(path) + ben::String(".lock"));
  BEN_TRACE_LINE(236);
  int64_t lfd = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(237);
  {
    lfd = wl_server___i32_sext(ben::ffi_call3(libc.fn_open, ben::ffi_cstr(lock_path), static_cast<int64_t>(524354LL), static_cast<int64_t>(416LL)));
    if ((lfd >= static_cast<int64_t>(0LL))) {
      auto fr = wl_server___i32_sext(ben::ffi_call2(libc.fn_flock, lfd, static_cast<int64_t>(6LL)));
      if ((fr != static_cast<int64_t>(0LL))) {
        (void)(ben::ffi_call1(libc.fn_close, lfd));
        lfd = (-static_cast<int64_t>(1LL));
      }
    }
  }
  BEN_TRACE_LINE(246);
  return lfd;
}

int64_t wl_server__wl_stat_ino(const WlLibc& libc, const ben::String& path) {
  BEN_TRACE_FN("wl_server__wl_stat_ino", "src/wl_server.ben", 249);
  BEN_TRACE_LINE(250);
  if ((path.empty() || (libc.fn_stat == static_cast<int64_t>(0LL)))) {
    return (-static_cast<int64_t>(1LL));
  }
  BEN_TRACE_LINE(252);
  int64_t ino = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(253);
  {
    auto sb = ben::ffi_alloc(static_cast<int64_t>(160LL));
    ben::ffi_memset(sb, static_cast<int64_t>(0LL), static_cast<int64_t>(160LL));
    auto sr = wl_server___i32_sext(ben::ffi_call2(libc.fn_stat, ben::ffi_cstr(path), sb));
    if ((sr == static_cast<int64_t>(0LL))) {
      ino = ben::ffi_read_i64(sb, static_cast<int64_t>(8LL));
    }
    ben::ffi_free(sb);
  }
  BEN_TRACE_LINE(260);
  return ino;
}

int64_t wl_server__wl_unix_listen_raw(const WlLibc& libc, const ben::String& path) {
  BEN_TRACE_FN("wl_server__wl_unix_listen_raw", "src/wl_server.ben", 262);
  BEN_TRACE_LINE(263);
  if (path.empty()) {
    return (-static_cast<int64_t>(1LL));
  }
  BEN_TRACE_LINE(265);
  (void)(ben::ffi_call1(libc.fn_unlink, ben::ffi_cstr(path)));
  auto fd = wl_server___i32_sext(ben::ffi_call3(libc.fn_socket, static_cast<int64_t>(1LL), static_cast<int64_t>(524289LL), static_cast<int64_t>(0LL)));
  if ((fd < static_cast<int64_t>(0LL))) {
    return (-static_cast<int64_t>(1LL));
  }
  auto addr = ben::ffi_alloc(static_cast<int64_t>(110LL));
  ben::ffi_memset(addr, static_cast<int64_t>(0LL), static_cast<int64_t>(110LL));
  ben::ffi_write_u8(addr, static_cast<int64_t>(0LL), static_cast<int64_t>(1LL));
  ben::ffi_write_u8(addr, static_cast<int64_t>(1LL), static_cast<int64_t>(0LL));
  auto plen = __ben_field_or_len(path);
  if ((plen > static_cast<int64_t>(107LL))) {
    plen = static_cast<int64_t>(107LL);
  }
  ben::ffi_memcpy((addr + static_cast<int64_t>(2LL)), ben::ffi_cstr(path), plen);
  auto br = wl_server___i32_sext(ben::ffi_call3(libc.fn_bind, fd, addr, static_cast<int64_t>(110LL)));
  ben::ffi_free(addr);
  if ((br != static_cast<int64_t>(0LL))) {
    (void)(ben::ffi_call1(libc.fn_close, fd));
    return (-static_cast<int64_t>(1LL));
  }
  auto lr = wl_server___i32_sext(ben::ffi_call2(libc.fn_listen, fd, static_cast<int64_t>(32LL)));
  if ((lr != static_cast<int64_t>(0LL))) {
    (void)(ben::ffi_call1(libc.fn_close, fd));
    return (-static_cast<int64_t>(1LL));
  }
  wl_server__wl_set_nonblock(libc, fd);
  return fd;
}

int64_t wl_server__wl_unix_listen(const WlLibc& libc, const ben::String& path) {
  BEN_TRACE_FN("wl_server__wl_unix_listen", "src/wl_server.ben", 291);
  BEN_TRACE_LINE(292);
  if (path.empty()) {
    return (-static_cast<int64_t>(1LL));
  }
  BEN_TRACE_LINE(294);
  if (wl_server__wl_socket_is_live(libc, path)) {
    return (-static_cast<int64_t>(1LL));
  }
  BEN_TRACE_LINE(296);
  return wl_server__wl_unix_listen_raw(libc, path);
}

WlServer wl_server__wl_server_start(const ben::String& display_name, int64_t output_w, int64_t output_h) {
  BEN_TRACE_FN("wl_server__wl_server_start", "src/wl_server.ben", 298);
  BEN_TRACE_LINE(299);
  auto libc = wl_server__wl_load_libc();
  BEN_TRACE_LINE(300);
  auto rt = env__get_env_or(ben::String("XDG_RUNTIME_DIR"), ben::String("/tmp"));
  BEN_TRACE_LINE(301);
  auto disp = display_name;
  BEN_TRACE_LINE(302);
  if (disp.empty()) {
    disp = ben::String("wayland-arbor-0");
  }
  BEN_TRACE_LINE(304);
  auto sock_path = (ben::to_str(rt) + ben::String("/") + ben::to_str(disp));
  BEN_TRACE_LINE(305);
  int64_t lock_fd = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(306);
  int64_t lfd = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(309);
  if ((!wl_server__wl_socket_is_live(libc, sock_path))) {
    lock_fd = wl_server__wl_acquire_lock(libc, sock_path);
    if ((lock_fd >= static_cast<int64_t>(0LL))) {
      lfd = wl_server__wl_unix_listen_raw(libc, sock_path);
      if ((lfd < static_cast<int64_t>(0LL))) {
        {
          (void)(ben::ffi_call1(libc.fn_close, lock_fd));
        }
        lock_fd = (-static_cast<int64_t>(1LL));
      }
    }
  }
  BEN_TRACE_LINE(319);
  if ((lfd < static_cast<int64_t>(0LL))) {
    int64_t slot = static_cast<int64_t>(0LL);
    while (((slot < static_cast<int64_t>(32LL)) && (lfd < static_cast<int64_t>(0LL)))) {
      auto cand = (ben::String("wayland-arbor-") + ben::to_str(slot));
      auto cand_path = (ben::to_str(rt) + ben::String("/") + ben::to_str(cand));
      if ((!wl_server__wl_socket_is_live(libc, cand_path))) {
        auto cl = wl_server__wl_acquire_lock(libc, cand_path);
        if ((cl >= static_cast<int64_t>(0LL))) {
          auto cf = wl_server__wl_unix_listen_raw(libc, cand_path);
          if ((cf >= static_cast<int64_t>(0LL))) {
            disp = cand;
            sock_path = cand_path;
            lock_fd = cl;
            lfd = cf;
          } else {
            {
              (void)(ben::ffi_call1(libc.fn_close, cl));
            }
          }
        }
      }
      slot += static_cast<int64_t>(1LL);
    }
  }
  BEN_TRACE_LINE(338);
  auto ino = wl_server__wl_stat_ino(libc, sock_path);
  BEN_TRACE_LINE(339);
  auto now_ms = wl_server__wl_now_ms(libc);
  BEN_TRACE_LINE(340);
  return WlServer{lfd, lock_fd, ben::move(ino), ben::move(now_ms), ben::move(sock_path), ben::move(disp), output_w, output_h, static_cast<int64_t>(1LL), static_cast<int64_t>(1LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), {}, {}, false, ben::move(libc)};
}

void wl_server__wl_server_health_check(WlServer& srv) {
  BEN_TRACE_FN("wl_server__wl_server_health_check", "src/wl_server.ben", 363);
  BEN_TRACE_LINE(364);
  if (((srv.listen_fd < static_cast<int64_t>(0LL)) || srv.socket_path.empty())) {
    return;
  }
  BEN_TRACE_LINE(366);
  auto now_ms = wl_server__wl_now_ms(srv.libc);
  BEN_TRACE_LINE(367);
  if (((now_ms - srv.last_health_ms) < static_cast<int64_t>(2000LL))) {
    return;
  }
  BEN_TRACE_LINE(369);
  srv.last_health_ms = ben::move(now_ms);
  BEN_TRACE_LINE(370);
  auto cur_ino = wl_server__wl_stat_ino(srv.libc, srv.socket_path);
  BEN_TRACE_LINE(371);
  if (((cur_ino > static_cast<int64_t>(0LL)) && (cur_ino == srv.socket_ino))) {
    return;
  }
  BEN_TRACE_LINE(374);
  if (((cur_ino > static_cast<int64_t>(0LL)) && wl_server__wl_socket_is_live(srv.libc, srv.socket_path))) {
    return;
  }
  BEN_TRACE_LINE(376);
  auto new_fd = wl_server__wl_unix_listen_raw(srv.libc, srv.socket_path);
  BEN_TRACE_LINE(377);
  if ((new_fd >= static_cast<int64_t>(0LL))) {
    auto old_fd = srv.listen_fd;
    srv.listen_fd = ben::move(new_fd);
    srv.socket_ino = wl_server__wl_stat_ino(srv.libc, srv.socket_path);
    {
      (void)(ben::ffi_call1(srv.libc.fn_close, old_fd));
    }
    ben::print((ben::String("WARN arbor-ben: Wayland socket ") + ben::to_str(srv.socket_path) + ben::String(" was removed externally; rebound cleanly (clients preserved)")));
  }
}

int64_t wl_server__wl_next_serial(WlServer& srv) {
  BEN_TRACE_FN("wl_server__wl_next_serial", "src/wl_server.ben", 385);
  BEN_TRACE_LINE(386);
  auto s = srv.next_serial;
  BEN_TRACE_LINE(387);
  srv.next_serial += static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(388);
  return s;
}

WlMsg wl_server__wl_msg_new(int64_t obj_id, int64_t opcode) {
  BEN_TRACE_FN("wl_server__wl_msg_new", "src/wl_server.ben", 394);
  BEN_TRACE_LINE(395);
  ben::Array<int64_t> w;
  BEN_TRACE_LINE(396);
  w.push_back(obj_id);
  BEN_TRACE_LINE(397);
  w.push_back(opcode);
  BEN_TRACE_LINE(398);
  return WlMsg{ben::move(w)};
}

void wl_server__wl_msg_u32(WlMsg& m, int64_t v) {
  BEN_TRACE_FN("wl_server__wl_msg_u32", "src/wl_server.ben", 400);
  BEN_TRACE_LINE(401);
  m.words.push_back((v & static_cast<int64_t>(4294967295LL)));
}

void wl_server__wl_msg_str(WlMsg& m, const ben::String& s) {
  BEN_TRACE_FN("wl_server__wl_msg_str", "src/wl_server.ben", 403);
  BEN_TRACE_LINE(404);
  auto slen = (__ben_field_or_len(s) + static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(405);
  m.words.push_back(slen);
  BEN_TRACE_LINE(406);
  auto wcount = ((slen + static_cast<int64_t>(3LL)) / static_cast<int64_t>(4LL));
  BEN_TRACE_LINE(407);
  {
    auto cp = ben::ffi_cstr(s);
    int64_t i = static_cast<int64_t>(0LL);
    while ((i < wcount)) {
      int64_t word = static_cast<int64_t>(0LL);
      int64_t b = static_cast<int64_t>(0LL);
      while ((b < static_cast<int64_t>(4LL))) {
        auto idx = ((i * static_cast<int64_t>(4LL)) + b);
        int64_t ch = static_cast<int64_t>(0LL);
        if ((idx < __ben_field_or_len(s))) {
          ch = ben::ffi_read_u8(cp, idx);
        }
        int64_t shift = static_cast<int64_t>(1LL);
        if ((b == static_cast<int64_t>(1LL))) {
          shift = static_cast<int64_t>(256LL);
        } else {
          if ((b == static_cast<int64_t>(2LL))) {
            shift = static_cast<int64_t>(65536LL);
          } else {
            if ((b == static_cast<int64_t>(3LL))) {
              shift = static_cast<int64_t>(16777216LL);
            }
          }
        }
        word += (ch * shift);
        b += static_cast<int64_t>(1LL);
      }
      m.words.push_back(word);
      i += static_cast<int64_t>(1LL);
    }
  }
}

void wl_server__wl_msg_array_u32(WlMsg& m, const ben::Array<int64_t>& vals) {
  BEN_TRACE_FN("wl_server__wl_msg_array_u32", "src/wl_server.ben", 430);
  BEN_TRACE_LINE(431);
  m.words.push_back((__ben_field_or_len(vals) * static_cast<int64_t>(4LL)));
  BEN_TRACE_LINE(432);
  { auto __ben_iter = vals;
  for (const auto& v : __ben_iter) {
    m.words.push_back((v & static_cast<int64_t>(4294967295LL)));
  } }
}

bool wl_server__wl_send_msg(const WlLibc& libc, int64_t fd, WlMsg& m) {
  BEN_TRACE_FN("wl_server__wl_send_msg", "src/wl_server.ben", 435);
  BEN_TRACE_LINE(436);
  if (((fd < static_cast<int64_t>(0LL)) || (__ben_field_or_len(m.words) < static_cast<int64_t>(2LL)))) {
    return false;
  }
  BEN_TRACE_LINE(438);
  auto byte_len = (__ben_field_or_len(m.words) * static_cast<int64_t>(4LL));
  BEN_TRACE_LINE(439);
  auto op = (ben::get_idx<1>(m.words) & static_cast<int64_t>(65535LL));
  BEN_TRACE_LINE(440);
  m.words.set(static_cast<int64_t>(1LL), (((byte_len << static_cast<int64_t>(16LL)) | op) & static_cast<int64_t>(4294967295LL)));
  BEN_TRACE_LINE(441);
  auto ok = false;
  BEN_TRACE_LINE(442);
  {
    auto buf = ben::ffi_alloc(byte_len);
    int64_t i = static_cast<int64_t>(0LL);
    while ((i < __ben_field_or_len(m.words))) {
      ben::ffi_write_i32(buf, (i * static_cast<int64_t>(4LL)), m.words[i]);
      i += static_cast<int64_t>(1LL);
    }
    auto sent = ben::ffi_call4(libc.fn_send, fd, buf, byte_len, static_cast<int64_t>(16384LL));
    ben::ffi_free(buf);
    ok = (sent == byte_len);
  }
  BEN_TRACE_LINE(452);
  return ok;
}

void wl_server__wl_send_delete_id(const WlLibc& libc, int64_t fd, int64_t obj_id) {
  BEN_TRACE_FN("wl_server__wl_send_delete_id", "src/wl_server.ben", 455);
  BEN_TRACE_LINE(456);
  auto m = wl_server__wl_msg_new(static_cast<int64_t>(1LL), static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(457);
  wl_server__wl_msg_u32(m, obj_id);
  BEN_TRACE_LINE(458);
  (void)(wl_server__wl_send_msg(libc, fd, m));
}

void wl_server__wl_send_callback_done(const WlLibc& libc, int64_t fd, int64_t cb_id, int64_t data) {
  BEN_TRACE_FN("wl_server__wl_send_callback_done", "src/wl_server.ben", 460);
  BEN_TRACE_LINE(461);
  auto m = wl_server__wl_msg_new(cb_id, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(462);
  wl_server__wl_msg_u32(m, data);
  BEN_TRACE_LINE(463);
  (void)(wl_server__wl_send_msg(libc, fd, m));
  BEN_TRACE_LINE(464);
  wl_server__wl_send_delete_id(libc, fd, cb_id);
}

void wl_server__wl_send_registry_global(const WlLibc& libc, int64_t fd, int64_t reg_id, int64_t name, const ben::String& iface, int64_t ver) {
  BEN_TRACE_FN("wl_server__wl_send_registry_global", "src/wl_server.ben", 466);
  BEN_TRACE_LINE(467);
  auto m = wl_server__wl_msg_new(reg_id, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(468);
  wl_server__wl_msg_u32(m, name);
  BEN_TRACE_LINE(469);
  wl_server__wl_msg_str(m, iface);
  BEN_TRACE_LINE(470);
  wl_server__wl_msg_u32(m, ver);
  BEN_TRACE_LINE(471);
  (void)(wl_server__wl_send_msg(libc, fd, m));
}

void wl_server__wl_send_shm_format(const WlLibc& libc, int64_t fd, int64_t shm_id, int64_t fmt) {
  BEN_TRACE_FN("wl_server__wl_send_shm_format", "src/wl_server.ben", 473);
  BEN_TRACE_LINE(474);
  auto m = wl_server__wl_msg_new(shm_id, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(475);
  wl_server__wl_msg_u32(m, fmt);
  BEN_TRACE_LINE(476);
  (void)(wl_server__wl_send_msg(libc, fd, m));
}

void wl_server__wl_send_seat_caps(const WlLibc& libc, int64_t fd, int64_t seat_id) {
  BEN_TRACE_FN("wl_server__wl_send_seat_caps", "src/wl_server.ben", 478);
  BEN_TRACE_LINE(480);
  auto m = wl_server__wl_msg_new(seat_id, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(481);
  wl_server__wl_msg_u32(m, static_cast<int64_t>(3LL));
  BEN_TRACE_LINE(482);
  (void)(wl_server__wl_send_msg(libc, fd, m));
  BEN_TRACE_LINE(483);
  auto m2 = wl_server__wl_msg_new(seat_id, static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(484);
  wl_server__wl_msg_str(m2, ben::String("seat0"));
  BEN_TRACE_LINE(485);
  (void)(wl_server__wl_send_msg(libc, fd, m2));
}

void wl_server__wl_send_output_info(const WlLibc& libc, int64_t fd, int64_t out_id, int64_t w, int64_t h) {
  BEN_TRACE_FN("wl_server__wl_send_output_info", "src/wl_server.ben", 487);
  BEN_TRACE_LINE(489);
  auto m0 = wl_server__wl_msg_new(out_id, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(490);
  wl_server__wl_msg_u32(m0, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(491);
  wl_server__wl_msg_u32(m0, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(492);
  wl_server__wl_msg_u32(m0, static_cast<int64_t>(340LL));
  BEN_TRACE_LINE(493);
  wl_server__wl_msg_u32(m0, static_cast<int64_t>(190LL));
  BEN_TRACE_LINE(494);
  wl_server__wl_msg_u32(m0, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(495);
  wl_server__wl_msg_str(m0, ben::String("Arbor"));
  BEN_TRACE_LINE(496);
  wl_server__wl_msg_str(m0, ben::String("Arbor-Virtual-1"));
  BEN_TRACE_LINE(497);
  wl_server__wl_msg_u32(m0, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(498);
  (void)(wl_server__wl_send_msg(libc, fd, m0));
  BEN_TRACE_LINE(500);
  auto m1 = wl_server__wl_msg_new(out_id, static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(501);
  wl_server__wl_msg_u32(m1, static_cast<int64_t>(3LL));
  BEN_TRACE_LINE(502);
  wl_server__wl_msg_u32(m1, w);
  BEN_TRACE_LINE(503);
  wl_server__wl_msg_u32(m1, h);
  BEN_TRACE_LINE(504);
  wl_server__wl_msg_u32(m1, static_cast<int64_t>(60000LL));
  BEN_TRACE_LINE(505);
  (void)(wl_server__wl_send_msg(libc, fd, m1));
  BEN_TRACE_LINE(507);
  auto m2 = wl_server__wl_msg_new(out_id, static_cast<int64_t>(2LL));
  BEN_TRACE_LINE(508);
  wl_server__wl_msg_u32(m2, static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(509);
  (void)(wl_server__wl_send_msg(libc, fd, m2));
  BEN_TRACE_LINE(511);
  auto m3 = wl_server__wl_msg_new(out_id, static_cast<int64_t>(3LL));
  BEN_TRACE_LINE(512);
  (void)(wl_server__wl_send_msg(libc, fd, m3));
}

void wl_server__wl_send_buffer_release(const WlLibc& libc, int64_t fd, int64_t buf_id) {
  BEN_TRACE_FN("wl_server__wl_send_buffer_release", "src/wl_server.ben", 514);
  BEN_TRACE_LINE(515);
  if ((buf_id <= static_cast<int64_t>(0LL))) {
    return;
  }
  BEN_TRACE_LINE(517);
  auto m = wl_server__wl_msg_new(buf_id, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(518);
  (void)(wl_server__wl_send_msg(libc, fd, m));
}

void wl_server__wl_send_xdg_configure(const WlLibc& libc, int64_t fd, int64_t xdg_surf_id, int64_t toplevel_id, int64_t w, int64_t h, bool maximized, bool activated, int64_t serial) {
  BEN_TRACE_FN("wl_server__wl_send_xdg_configure", "src/wl_server.ben", 520);
  BEN_TRACE_LINE(521);
  if ((toplevel_id > static_cast<int64_t>(0LL))) {
    ben::Array<int64_t> states;
    if (maximized) {
      states.push_back(static_cast<int64_t>(1LL));
    }
    if (activated) {
      states.push_back(static_cast<int64_t>(4LL));
    }
    auto mt = wl_server__wl_msg_new(toplevel_id, static_cast<int64_t>(0LL));
    wl_server__wl_msg_u32(mt, w);
    wl_server__wl_msg_u32(mt, h);
    wl_server__wl_msg_array_u32(mt, states);
    (void)(wl_server__wl_send_msg(libc, fd, mt));
  }
  BEN_TRACE_LINE(532);
  if ((xdg_surf_id > static_cast<int64_t>(0LL))) {
    auto ms = wl_server__wl_msg_new(xdg_surf_id, static_cast<int64_t>(0LL));
    wl_server__wl_msg_u32(ms, serial);
    (void)(wl_server__wl_send_msg(libc, fd, ms));
  }
}

void wl_server__wl_send_xdg_close(const WlLibc& libc, int64_t fd, int64_t toplevel_id) {
  BEN_TRACE_FN("wl_server__wl_send_xdg_close", "src/wl_server.ben", 537);
  BEN_TRACE_LINE(538);
  if ((toplevel_id > static_cast<int64_t>(0LL))) {
    auto m = wl_server__wl_msg_new(toplevel_id, static_cast<int64_t>(1LL));
    (void)(wl_server__wl_send_msg(libc, fd, m));
  }
}

void wl_server__wl_send_layer_configure(const WlLibc& libc, int64_t fd, int64_t layer_surf_id, int64_t serial, int64_t w, int64_t h) {
  BEN_TRACE_FN("wl_server__wl_send_layer_configure", "src/wl_server.ben", 542);
  BEN_TRACE_LINE(543);
  if ((layer_surf_id > static_cast<int64_t>(0LL))) {
    auto m = wl_server__wl_msg_new(layer_surf_id, static_cast<int64_t>(0LL));
    wl_server__wl_msg_u32(m, serial);
    wl_server__wl_msg_u32(m, w);
    wl_server__wl_msg_u32(m, h);
    (void)(wl_server__wl_send_msg(libc, fd, m));
  }
}

void wl_server__wl_send_deco_configure(const WlLibc& libc, int64_t fd, int64_t deco_id, int64_t mode) {
  BEN_TRACE_FN("wl_server__wl_send_deco_configure", "src/wl_server.ben", 550);
  BEN_TRACE_LINE(551);
  auto m = wl_server__wl_msg_new(deco_id, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(552);
  wl_server__wl_msg_u32(m, mode);
  BEN_TRACE_LINE(553);
  (void)(wl_server__wl_send_msg(libc, fd, m));
}

void wl_server__wl_send_frac_scale(const WlLibc& libc, int64_t fd, int64_t frac_id, int64_t scale_120) {
  BEN_TRACE_FN("wl_server__wl_send_frac_scale", "src/wl_server.ben", 555);
  BEN_TRACE_LINE(556);
  auto m = wl_server__wl_msg_new(frac_id, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(557);
  wl_server__wl_msg_u32(m, scale_120);
  BEN_TRACE_LINE(558);
  (void)(wl_server__wl_send_msg(libc, fd, m));
}

void wl_server__wl_send_pointer_enter(WlServer& srv, int64_t client_idx, int64_t surf_obj_id, int64_t sx, int64_t sy) {
  BEN_TRACE_FN("wl_server__wl_send_pointer_enter", "src/wl_server.ben", 561);
  BEN_TRACE_LINE(562);
  if (((client_idx < static_cast<int64_t>(0LL)) || (client_idx >= __ben_field_or_len(srv.clients)))) {
    return;
  }
  BEN_TRACE_LINE(564);
  auto c = srv.clients[client_idx];
  BEN_TRACE_LINE(565);
  if (((!c.alive) || (c.pointer_id <= static_cast<int64_t>(0LL)))) {
    return;
  }
  BEN_TRACE_LINE(567);
  auto serial = wl_server__wl_next_serial(srv);
  BEN_TRACE_LINE(568);
  auto m = wl_server__wl_msg_new(c.pointer_id, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(569);
  wl_server__wl_msg_u32(m, serial);
  BEN_TRACE_LINE(570);
  wl_server__wl_msg_u32(m, surf_obj_id);
  BEN_TRACE_LINE(571);
  wl_server__wl_msg_u32(m, (sx * static_cast<int64_t>(256LL)));
  BEN_TRACE_LINE(572);
  wl_server__wl_msg_u32(m, (sy * static_cast<int64_t>(256LL)));
  BEN_TRACE_LINE(573);
  (void)(wl_server__wl_send_msg(srv.libc, c.fd, m));
  BEN_TRACE_LINE(574);
  auto mf = wl_server__wl_msg_new(c.pointer_id, static_cast<int64_t>(5LL));
  BEN_TRACE_LINE(575);
  (void)(wl_server__wl_send_msg(srv.libc, c.fd, mf));
}

void wl_server__wl_send_pointer_motion(WlServer& srv, int64_t client_idx, int64_t sx, int64_t sy) {
  BEN_TRACE_FN("wl_server__wl_send_pointer_motion", "src/wl_server.ben", 577);
  BEN_TRACE_LINE(578);
  if (((client_idx < static_cast<int64_t>(0LL)) || (client_idx >= __ben_field_or_len(srv.clients)))) {
    return;
  }
  BEN_TRACE_LINE(580);
  auto c = srv.clients[client_idx];
  BEN_TRACE_LINE(581);
  if (((!c.alive) || (c.pointer_id <= static_cast<int64_t>(0LL)))) {
    return;
  }
  BEN_TRACE_LINE(583);
  auto t = wl_server__wl_now_ms(srv.libc);
  BEN_TRACE_LINE(584);
  auto m = wl_server__wl_msg_new(c.pointer_id, static_cast<int64_t>(2LL));
  BEN_TRACE_LINE(585);
  wl_server__wl_msg_u32(m, t);
  BEN_TRACE_LINE(586);
  wl_server__wl_msg_u32(m, (sx * static_cast<int64_t>(256LL)));
  BEN_TRACE_LINE(587);
  wl_server__wl_msg_u32(m, (sy * static_cast<int64_t>(256LL)));
  BEN_TRACE_LINE(588);
  (void)(wl_server__wl_send_msg(srv.libc, c.fd, m));
  BEN_TRACE_LINE(589);
  auto mf = wl_server__wl_msg_new(c.pointer_id, static_cast<int64_t>(5LL));
  BEN_TRACE_LINE(590);
  (void)(wl_server__wl_send_msg(srv.libc, c.fd, mf));
}

void wl_server__wl_send_pointer_button(WlServer& srv, int64_t client_idx, int64_t button, int64_t state) {
  BEN_TRACE_FN("wl_server__wl_send_pointer_button", "src/wl_server.ben", 592);
  BEN_TRACE_LINE(593);
  if (((client_idx < static_cast<int64_t>(0LL)) || (client_idx >= __ben_field_or_len(srv.clients)))) {
    return;
  }
  BEN_TRACE_LINE(595);
  auto c = srv.clients[client_idx];
  BEN_TRACE_LINE(596);
  if (((!c.alive) || (c.pointer_id <= static_cast<int64_t>(0LL)))) {
    return;
  }
  BEN_TRACE_LINE(598);
  auto serial = wl_server__wl_next_serial(srv);
  BEN_TRACE_LINE(599);
  auto t = wl_server__wl_now_ms(srv.libc);
  BEN_TRACE_LINE(600);
  auto m = wl_server__wl_msg_new(c.pointer_id, static_cast<int64_t>(3LL));
  BEN_TRACE_LINE(601);
  wl_server__wl_msg_u32(m, serial);
  BEN_TRACE_LINE(602);
  wl_server__wl_msg_u32(m, t);
  BEN_TRACE_LINE(603);
  wl_server__wl_msg_u32(m, button);
  BEN_TRACE_LINE(604);
  wl_server__wl_msg_u32(m, state);
  BEN_TRACE_LINE(605);
  (void)(wl_server__wl_send_msg(srv.libc, c.fd, m));
  BEN_TRACE_LINE(606);
  auto mf = wl_server__wl_msg_new(c.pointer_id, static_cast<int64_t>(5LL));
  BEN_TRACE_LINE(607);
  (void)(wl_server__wl_send_msg(srv.libc, c.fd, mf));
}

void wl_server__wl_send_pointer_axis(WlServer& srv, int64_t client_idx, int64_t axis, int64_t delta_px) {
  BEN_TRACE_FN("wl_server__wl_send_pointer_axis", "src/wl_server.ben", 609);
  BEN_TRACE_LINE(610);
  if (((client_idx < static_cast<int64_t>(0LL)) || (client_idx >= __ben_field_or_len(srv.clients)))) {
    return;
  }
  BEN_TRACE_LINE(612);
  auto c = srv.clients[client_idx];
  BEN_TRACE_LINE(613);
  if (((!c.alive) || (c.pointer_id <= static_cast<int64_t>(0LL)))) {
    return;
  }
  BEN_TRACE_LINE(615);
  auto t = wl_server__wl_now_ms(srv.libc);
  BEN_TRACE_LINE(616);
  auto m = wl_server__wl_msg_new(c.pointer_id, static_cast<int64_t>(4LL));
  BEN_TRACE_LINE(617);
  wl_server__wl_msg_u32(m, t);
  BEN_TRACE_LINE(618);
  wl_server__wl_msg_u32(m, axis);
  BEN_TRACE_LINE(619);
  wl_server__wl_msg_u32(m, (delta_px * static_cast<int64_t>(256LL)));
  BEN_TRACE_LINE(620);
  (void)(wl_server__wl_send_msg(srv.libc, c.fd, m));
  BEN_TRACE_LINE(621);
  auto mf = wl_server__wl_msg_new(c.pointer_id, static_cast<int64_t>(5LL));
  BEN_TRACE_LINE(622);
  (void)(wl_server__wl_send_msg(srv.libc, c.fd, mf));
}

void wl_server__wl_send_keyboard_enter(WlServer& srv, int64_t client_idx, int64_t surf_obj_id) {
  BEN_TRACE_FN("wl_server__wl_send_keyboard_enter", "src/wl_server.ben", 624);
  BEN_TRACE_LINE(625);
  if (((client_idx < static_cast<int64_t>(0LL)) || (client_idx >= __ben_field_or_len(srv.clients)))) {
    return;
  }
  BEN_TRACE_LINE(627);
  auto c = srv.clients[client_idx];
  BEN_TRACE_LINE(628);
  if (((!c.alive) || (c.keyboard_id <= static_cast<int64_t>(0LL)))) {
    return;
  }
  BEN_TRACE_LINE(630);
  auto serial = wl_server__wl_next_serial(srv);
  BEN_TRACE_LINE(631);
  ben::Array<int64_t> keys;
  BEN_TRACE_LINE(632);
  auto m = wl_server__wl_msg_new(c.keyboard_id, static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(633);
  wl_server__wl_msg_u32(m, serial);
  BEN_TRACE_LINE(634);
  wl_server__wl_msg_u32(m, surf_obj_id);
  BEN_TRACE_LINE(635);
  wl_server__wl_msg_array_u32(m, keys);
  BEN_TRACE_LINE(636);
  (void)(wl_server__wl_send_msg(srv.libc, c.fd, m));
}

void wl_server__wl_send_keyboard_key(WlServer& srv, int64_t client_idx, int64_t keycode, int64_t state) {
  BEN_TRACE_FN("wl_server__wl_send_keyboard_key", "src/wl_server.ben", 638);
  BEN_TRACE_LINE(639);
  if (((client_idx < static_cast<int64_t>(0LL)) || (client_idx >= __ben_field_or_len(srv.clients)))) {
    return;
  }
  BEN_TRACE_LINE(641);
  auto c = srv.clients[client_idx];
  BEN_TRACE_LINE(642);
  if (((!c.alive) || (c.keyboard_id <= static_cast<int64_t>(0LL)))) {
    return;
  }
  BEN_TRACE_LINE(644);
  auto serial = wl_server__wl_next_serial(srv);
  BEN_TRACE_LINE(645);
  auto t = wl_server__wl_now_ms(srv.libc);
  BEN_TRACE_LINE(646);
  auto m = wl_server__wl_msg_new(c.keyboard_id, static_cast<int64_t>(3LL));
  BEN_TRACE_LINE(647);
  wl_server__wl_msg_u32(m, serial);
  BEN_TRACE_LINE(648);
  wl_server__wl_msg_u32(m, t);
  BEN_TRACE_LINE(649);
  wl_server__wl_msg_u32(m, keycode);
  BEN_TRACE_LINE(650);
  wl_server__wl_msg_u32(m, state);
  BEN_TRACE_LINE(651);
  (void)(wl_server__wl_send_msg(srv.libc, c.fd, m));
}

void wl_server__wl_send_keyboard_modifiers(WlServer& srv, int64_t client_idx, int64_t depressed, int64_t latched, int64_t locked, int64_t group) {
  BEN_TRACE_FN("wl_server__wl_send_keyboard_modifiers", "src/wl_server.ben", 653);
  BEN_TRACE_LINE(654);
  if (((client_idx < static_cast<int64_t>(0LL)) || (client_idx >= __ben_field_or_len(srv.clients)))) {
    return;
  }
  BEN_TRACE_LINE(656);
  auto c = srv.clients[client_idx];
  BEN_TRACE_LINE(657);
  if (((!c.alive) || (c.keyboard_id <= static_cast<int64_t>(0LL)))) {
    return;
  }
  BEN_TRACE_LINE(659);
  auto serial = wl_server__wl_next_serial(srv);
  BEN_TRACE_LINE(660);
  auto m = wl_server__wl_msg_new(c.keyboard_id, static_cast<int64_t>(4LL));
  BEN_TRACE_LINE(661);
  wl_server__wl_msg_u32(m, serial);
  BEN_TRACE_LINE(662);
  wl_server__wl_msg_u32(m, depressed);
  BEN_TRACE_LINE(663);
  wl_server__wl_msg_u32(m, latched);
  BEN_TRACE_LINE(664);
  wl_server__wl_msg_u32(m, locked);
  BEN_TRACE_LINE(665);
  wl_server__wl_msg_u32(m, group);
  BEN_TRACE_LINE(666);
  (void)(wl_server__wl_send_msg(srv.libc, c.fd, m));
}

int64_t wl_server___find_client_idx(const WlServer& srv, int64_t client_id) {
  BEN_TRACE_FN("wl_server___find_client_idx", "src/wl_server.ben", 669);
  BEN_TRACE_LINE(670);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(671);
  while ((i < __ben_field_or_len(srv.clients))) {
    if ((srv.clients[i].id == client_id)) {
      return i;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(675);
  return (-static_cast<int64_t>(1LL));
}

void wl_server___client_add_obj(WlSrvClient& c, int64_t id, const ben::String& iface, int64_t target_id) {
  BEN_TRACE_FN("wl_server___client_add_obj", "src/wl_server.ben", 677);
  BEN_TRACE_LINE(678);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(679);
  while ((i < __ben_field_or_len(c.objs))) {
    if ((c.objs[i].id == id)) {
      c.objs.set(i, WlObj{id, iface, target_id});
      return;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(684);
  c.objs.push_back(WlObj{id, iface, target_id});
}

WlObj wl_server___client_find_obj(const WlSrvClient& c, int64_t id) {
  BEN_TRACE_FN("wl_server___client_find_obj", "src/wl_server.ben", 686);
  BEN_TRACE_LINE(687);
  { auto __ben_iter = c.objs;
  for (const auto& o : __ben_iter) {
    if ((o.id == id)) {
      return o;
    }
  } }
  BEN_TRACE_LINE(690);
  return WlObj{static_cast<int64_t>(0LL), ben::String(""), static_cast<int64_t>(0LL)};
}

int64_t wl_server___client_pop_fd(WlSrvClient& c) {
  BEN_TRACE_FN("wl_server___client_pop_fd", "src/wl_server.ben", 692);
  BEN_TRACE_LINE(693);
  if (c.recv_fds.empty()) {
    return (-static_cast<int64_t>(1LL));
  }
  BEN_TRACE_LINE(695);
  auto fd = ben::get_idx<0>(c.recv_fds);
  BEN_TRACE_LINE(696);
  ben::Array<int64_t> rest;
  BEN_TRACE_LINE(697);
  int64_t i = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(698);
  while ((i < __ben_field_or_len(c.recv_fds))) {
    rest.push_back(c.recv_fds[i]);
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(701);
  c.recv_fds = ben::move(rest);
  BEN_TRACE_LINE(702);
  return fd;
}

int64_t wl_server___find_surface_idx(const WlServer& srv, int64_t client_id, int64_t surf_obj_id) {
  BEN_TRACE_FN("wl_server___find_surface_idx", "src/wl_server.ben", 704);
  BEN_TRACE_LINE(705);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(706);
  while ((i < __ben_field_or_len(srv.surfaces))) {
    auto s = srv.surfaces[i];
    if (((s.client_id == client_id) && (s.obj_id == surf_obj_id))) {
      return i;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(711);
  return (-static_cast<int64_t>(1LL));
}

int64_t wl_server__wl_find_surface_by_gid(const WlServer& srv, int64_t gid) {
  BEN_TRACE_FN("wl_server__wl_find_surface_by_gid", "src/wl_server.ben", 713);
  BEN_TRACE_LINE(714);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(715);
  while ((i < __ben_field_or_len(srv.surfaces))) {
    if ((srv.surfaces[i].global_id == gid)) {
      return i;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(719);
  return (-static_cast<int64_t>(1LL));
}

int64_t wl_server___find_pool_idx(const WlSrvClient& c, int64_t pool_id) {
  BEN_TRACE_FN("wl_server___find_pool_idx", "src/wl_server.ben", 721);
  BEN_TRACE_LINE(722);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(723);
  while ((i < __ben_field_or_len(c.pools))) {
    if ((c.pools[i].id == pool_id)) {
      return i;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(727);
  return (-static_cast<int64_t>(1LL));
}

int64_t wl_server___find_buf_idx(const WlSrvClient& c, int64_t buf_id) {
  BEN_TRACE_FN("wl_server___find_buf_idx", "src/wl_server.ben", 729);
  BEN_TRACE_LINE(730);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(731);
  while ((i < __ben_field_or_len(c.buffers))) {
    if ((c.buffers[i].id == buf_id)) {
      return i;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(735);
  return (-static_cast<int64_t>(1LL));
}

int64_t wl_server__wl_accept_clients(WlServer& srv) {
  BEN_TRACE_FN("wl_server__wl_accept_clients", "src/wl_server.ben", 738);
  BEN_TRACE_LINE(739);
  if ((srv.listen_fd < static_cast<int64_t>(0LL))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(741);
  int64_t accepted = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(742);
  while (true) {
    auto cfd = [&]() { return wl_server___i32_sext(ben::ffi_call3(srv.libc.fn_accept, srv.listen_fd, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)));
}();
    if ((cfd < static_cast<int64_t>(0LL))) {
      break;
    }
    wl_server__wl_set_nonblock(srv.libc, cfd);
    auto cid = srv.next_client_id;
    srv.next_client_id += static_cast<int64_t>(1LL);
    auto rbuf = [&]() { return ben::ffi_alloc(static_cast<int64_t>(65536LL));
}();
    ben::Array<WlObj> objs = [&]() { auto _v0 = WlObj{static_cast<int64_t>(1LL), ben::String("wl_display"), static_cast<int64_t>(0LL)}; ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
    srv.clients.push_back(WlSrvClient{cid, cfd, true, rbuf, static_cast<int64_t>(65536LL), static_cast<int64_t>(0LL), {}, objs, {}, {}, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)});
    accepted += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(770);
  return accepted;
}

void wl_server___disconnect_client(WlServer& srv, int64_t ci) {
  BEN_TRACE_FN("wl_server___disconnect_client", "src/wl_server.ben", 772);
  BEN_TRACE_LINE(773);
  auto c = srv.clients[ci];
  BEN_TRACE_LINE(774);
  if ((!c.alive)) {
    return;
  }
  BEN_TRACE_LINE(776);
  c.alive = false;
  BEN_TRACE_LINE(777);
  {
    if ((c.fd >= static_cast<int64_t>(0LL))) {
      (void)(ben::ffi_call1(srv.libc.fn_close, c.fd));
      c.fd = (-static_cast<int64_t>(1LL));
    }
    if ((c.recv_buf != static_cast<int64_t>(0LL))) {
      ben::ffi_free(c.recv_buf);
      c.recv_buf = static_cast<int64_t>(0LL);
    }
    { auto __ben_iter = c.recv_fds;
    for (const auto& f : __ben_iter) {
      if ((f >= static_cast<int64_t>(0LL))) {
        (void)(ben::ffi_call1(srv.libc.fn_close, f));
      }
    } }
    { auto __ben_iter = c.pools;
    for (const auto& pl : __ben_iter) {
      if ((((pl.mapped_ptr != static_cast<int64_t>(0LL)) && (pl.mapped_ptr != (-static_cast<int64_t>(1LL)))) && (pl.size > static_cast<int64_t>(0LL)))) {
        (void)(ben::ffi_call2(srv.libc.fn_munmap, pl.mapped_ptr, pl.size));
      }
      if ((pl.fd >= static_cast<int64_t>(0LL))) {
        (void)(ben::ffi_call1(srv.libc.fn_close, pl.fd));
      }
    } }
  }
  BEN_TRACE_LINE(792);
  c.recv_fds = {};
  BEN_TRACE_LINE(793);
  srv.clients.set(ci, c);
  BEN_TRACE_LINE(795);
  int64_t si = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(796);
  while ((si < __ben_field_or_len(srv.surfaces))) {
    if ((srv.surfaces[si].client_id == c.id)) {
      auto sf = srv.surfaces[si];
      sf.closed = true;
      sf.mapped = false;
      sf.committed_pixels = static_cast<int64_t>(0LL);
      srv.surfaces.set(si, sf);
      srv.needs_composite = true;
    }
    si += static_cast<int64_t>(1LL);
  }
}

ben::String wl_server___read_wl_string(int64_t buf, int64_t off, int64_t max_off) {
  BEN_TRACE_FN("wl_server___read_wl_string", "src/wl_server.ben", 806);
  BEN_TRACE_LINE(807);
  if (((off + static_cast<int64_t>(4LL)) > max_off)) {
    return ben::String("");
  }
  BEN_TRACE_LINE(809);
  auto slen = [&]() { return ben::ffi_read_u32(buf, off);
}();
  BEN_TRACE_LINE(811);
  if (((slen <= static_cast<int64_t>(1LL)) || (((off + static_cast<int64_t>(4LL)) + slen) > max_off))) {
    return ben::String("");
  }
  BEN_TRACE_LINE(813);
  return ben::ffi_read_cstr(((buf + off) + static_cast<int64_t>(4LL)));
}

int64_t wl_server___wl_string_words(int64_t buf, int64_t off) {
  BEN_TRACE_FN("wl_server___wl_string_words", "src/wl_server.ben", 816);
  BEN_TRACE_LINE(817);
  auto slen = [&]() { return ben::ffi_read_u32(buf, off);
}();
  BEN_TRACE_LINE(819);
  return (static_cast<int64_t>(1LL) + ((slen + static_cast<int64_t>(3LL)) / static_cast<int64_t>(4LL)));
}

void wl_server___handle_client_msg(WlServer& srv, int64_t ci, int64_t obj_id, int64_t op, int64_t msg_ptr, int64_t msg_bytes) {
  BEN_TRACE_FN("wl_server___handle_client_msg", "src/wl_server.ben", 821);
  BEN_TRACE_LINE(822);
  auto c = srv.clients[ci];
  BEN_TRACE_LINE(823);
  auto obj = wl_server___client_find_obj(c, obj_id);
  BEN_TRACE_LINE(824);
  auto iface = obj.iface;
  BEN_TRACE_LINE(825);
  auto fd = c.fd;
  BEN_TRACE_LINE(827);
  if (((obj_id == static_cast<int64_t>(1LL)) || (iface == ben::String("wl_display")))) {
    if (((op == static_cast<int64_t>(0LL)) && (msg_bytes >= static_cast<int64_t>(12LL)))) {
      auto cb_id = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(8LL));
}();
      auto serial = wl_server__wl_next_serial(srv);
      wl_server__wl_send_callback_done(srv.libc, fd, cb_id, serial);
    } else {
      if (((op == static_cast<int64_t>(1LL)) && (msg_bytes >= static_cast<int64_t>(12LL)))) {
        auto reg_id = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(8LL));
}();
        wl_server___client_add_obj(c, reg_id, ben::String("wl_registry"), static_cast<int64_t>(0LL));
        srv.clients.set(ci, c);
        wl_server__wl_send_registry_global(srv.libc, fd, reg_id, static_cast<int64_t>(1LL), ben::String("wl_compositor"), static_cast<int64_t>(4LL));
        wl_server__wl_send_registry_global(srv.libc, fd, reg_id, static_cast<int64_t>(2LL), ben::String("wl_shm"), static_cast<int64_t>(1LL));
        wl_server__wl_send_registry_global(srv.libc, fd, reg_id, static_cast<int64_t>(3LL), ben::String("xdg_wm_base"), static_cast<int64_t>(2LL));
        wl_server__wl_send_registry_global(srv.libc, fd, reg_id, static_cast<int64_t>(4LL), ben::String("zwlr_layer_shell_v1"), static_cast<int64_t>(4LL));
        wl_server__wl_send_registry_global(srv.libc, fd, reg_id, static_cast<int64_t>(5LL), ben::String("wl_seat"), static_cast<int64_t>(5LL));
        wl_server__wl_send_registry_global(srv.libc, fd, reg_id, static_cast<int64_t>(6LL), ben::String("wl_output"), static_cast<int64_t>(2LL));
        wl_server__wl_send_registry_global(srv.libc, fd, reg_id, static_cast<int64_t>(7LL), ben::String("zxdg_decoration_manager_v1"), static_cast<int64_t>(1LL));
        wl_server__wl_send_registry_global(srv.libc, fd, reg_id, static_cast<int64_t>(8LL), ben::String("org_kde_kwin_appmenu_manager"), static_cast<int64_t>(1LL));
        wl_server__wl_send_registry_global(srv.libc, fd, reg_id, static_cast<int64_t>(9LL), ben::String("wp_fractional_scale_manager_v1"), static_cast<int64_t>(1LL));
      }
    }
    return;
  }
  BEN_TRACE_LINE(851);
  if ((iface == ben::String("wl_registry"))) {
    if (((op == static_cast<int64_t>(0LL)) && (msg_bytes >= static_cast<int64_t>(20LL)))) {
      auto biface = wl_server___read_wl_string(msg_ptr, static_cast<int64_t>(12LL), msg_bytes);
      auto sw = wl_server___wl_string_words(msg_ptr, static_cast<int64_t>(12LL));
      auto nid_off = ((static_cast<int64_t>(12LL) + (sw * static_cast<int64_t>(4LL))) + static_cast<int64_t>(4LL));
      if (((nid_off + static_cast<int64_t>(4LL)) <= msg_bytes)) {
        auto new_id = [&]() { return ben::ffi_read_u32(msg_ptr, nid_off);
}();
        wl_server___client_add_obj(c, new_id, biface, static_cast<int64_t>(0LL));
        if ((biface == ben::String("wl_seat"))) {
          c.seat_id = new_id;
        } else {
          if ((biface == ben::String("wl_output"))) {
            c.output_id = new_id;
          }
        }
        srv.clients.set(ci, c);
        if ((biface == ben::String("wl_shm"))) {
          wl_server__wl_send_shm_format(srv.libc, fd, new_id, static_cast<int64_t>(0LL));
          wl_server__wl_send_shm_format(srv.libc, fd, new_id, static_cast<int64_t>(1LL));
        } else {
          if ((biface == ben::String("wl_seat"))) {
            wl_server__wl_send_seat_caps(srv.libc, fd, new_id);
          } else {
            if ((biface == ben::String("wl_output"))) {
              wl_server__wl_send_output_info(srv.libc, fd, new_id, srv.output_w, srv.output_h);
            }
          }
        }
      }
    }
    return;
  }
  BEN_TRACE_LINE(875);
  if ((iface == ben::String("wl_compositor"))) {
    if (((op == static_cast<int64_t>(0LL)) && (msg_bytes >= static_cast<int64_t>(12LL)))) {
      auto sid = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(8LL));
}();
      auto gid = srv.next_surface_id;
      srv.next_surface_id += static_cast<int64_t>(1LL);
      wl_server___client_add_obj(c, sid, ben::String("wl_surface"), gid);
      srv.clients.set(ci, c);
      srv.surfaces.push_back(WlSurface{ben::move(gid), c.id, ben::move(sid), ben::String(""), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), ben::String(""), ben::String(""), ben::String(""), static_cast<int64_t>(2LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), {}, {}, false, false, false, false, false, false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), srv.output_w, srv.output_h, static_cast<int64_t>(0LL)});
    } else {
      if (((op == static_cast<int64_t>(1LL)) && (msg_bytes >= static_cast<int64_t>(12LL)))) {
        auto rid = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(8LL));
}();
        wl_server___client_add_obj(c, rid, ben::String("wl_region"), static_cast<int64_t>(0LL));
        srv.clients.set(ci, c);
      }
    }
    return;
  }
  BEN_TRACE_LINE(935);
  if ((iface == ben::String("wl_shm"))) {
    if (((op == static_cast<int64_t>(0LL)) && (msg_bytes >= static_cast<int64_t>(16LL)))) {
      auto pool_id = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(8LL));
}();
      auto psize = [&]() { return ben::ffi_read_i32(msg_ptr, static_cast<int64_t>(12LL));
}();
      auto pfd = wl_server___client_pop_fd(c);
      int64_t mptr = static_cast<int64_t>(0LL);
      if (((pfd >= static_cast<int64_t>(0LL)) && (psize > static_cast<int64_t>(0LL)))) {
        mptr = [&]() { return ben::ffi_call6(srv.libc.fn_mmap, static_cast<int64_t>(0LL), psize, static_cast<int64_t>(1LL), static_cast<int64_t>(1LL), pfd, static_cast<int64_t>(0LL));
}();
        if ((mptr == (-static_cast<int64_t>(1LL)))) {
          mptr = static_cast<int64_t>(0LL);
        }
      }
      c.pools.push_back(WlShmPool{pool_id, ben::move(pfd), ben::move(psize), mptr, false});
      wl_server___client_add_obj(c, pool_id, ben::String("wl_shm_pool"), pool_id);
      srv.clients.set(ci, c);
    }
    return;
  }
  BEN_TRACE_LINE(955);
  if ((iface == ben::String("wl_shm_pool"))) {
    if (((op == static_cast<int64_t>(0LL)) && (msg_bytes >= static_cast<int64_t>(32LL)))) {
      auto bid = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(8LL));
}();
      auto off = [&]() { return ben::ffi_read_i32(msg_ptr, static_cast<int64_t>(12LL));
}();
      auto bw = [&]() { return ben::ffi_read_i32(msg_ptr, static_cast<int64_t>(16LL));
}();
      auto bh = [&]() { return ben::ffi_read_i32(msg_ptr, static_cast<int64_t>(20LL));
}();
      auto bstride = [&]() { return ben::ffi_read_i32(msg_ptr, static_cast<int64_t>(24LL));
}();
      auto bfmt = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(28LL));
}();
      c.buffers.push_back(WlBuffer{bid, obj_id, ben::move(off), ben::move(bw), ben::move(bh), ben::move(bstride), ben::move(bfmt), false});
      wl_server___client_add_obj(c, bid, ben::String("wl_buffer"), bid);
      srv.clients.set(ci, c);
    } else {
      if ((op == static_cast<int64_t>(1LL))) {
        auto pi = wl_server___find_pool_idx(c, obj_id);
        if ((pi >= static_cast<int64_t>(0LL))) {
          auto pl = c.pools[pi];
          pl.destroyed = true;
          c.pools.set(pi, pl);
          srv.clients.set(ci, c);
        }
      } else {
        if (((op == static_cast<int64_t>(2LL)) && (msg_bytes >= static_cast<int64_t>(12LL)))) {
          auto nsize = [&]() { return ben::ffi_read_i32(msg_ptr, static_cast<int64_t>(8LL));
}();
          auto pi = wl_server___find_pool_idx(c, obj_id);
          if (((pi >= static_cast<int64_t>(0LL)) && (nsize > static_cast<int64_t>(0LL)))) {
            auto pl = c.pools[pi];
            if ((((pl.mapped_ptr != static_cast<int64_t>(0LL)) && (pl.mapped_ptr != (-static_cast<int64_t>(1LL)))) && (pl.size > static_cast<int64_t>(0LL)))) {
              {
                (void)(ben::ffi_call2(srv.libc.fn_munmap, pl.mapped_ptr, pl.size));
              }
            }
            int64_t mptr = static_cast<int64_t>(0LL);
            if ((pl.fd >= static_cast<int64_t>(0LL))) {
              mptr = [&]() { return ben::ffi_call6(srv.libc.fn_mmap, static_cast<int64_t>(0LL), nsize, static_cast<int64_t>(1LL), static_cast<int64_t>(1LL), pl.fd, static_cast<int64_t>(0LL));
}();
              if ((mptr == (-static_cast<int64_t>(1LL)))) {
                mptr = static_cast<int64_t>(0LL);
              }
            }
            pl.size = ben::move(nsize);
            pl.mapped_ptr = mptr;
            c.pools.set(pi, pl);
            srv.clients.set(ci, c);
          }
        }
      }
    }
    return;
  }
  BEN_TRACE_LINE(1003);
  if ((iface == ben::String("wl_buffer"))) {
    if ((op == static_cast<int64_t>(0LL))) {
      auto bi = wl_server___find_buf_idx(c, obj_id);
      if ((bi >= static_cast<int64_t>(0LL))) {
        auto b = c.buffers[bi];
        b.destroyed = true;
        c.buffers.set(bi, b);
        srv.clients.set(ci, c);
      }
    }
    return;
  }
  BEN_TRACE_LINE(1013);
  if ((iface == ben::String("wl_surface"))) {
    auto si = wl_server___find_surface_idx(srv, c.id, obj_id);
    if ((si < static_cast<int64_t>(0LL))) {
      return;
    }
    auto sf = srv.surfaces[si];
    if ((op == static_cast<int64_t>(0LL))) {
      sf.closed = true;
      sf.mapped = false;
      sf.committed_pixels = static_cast<int64_t>(0LL);
      srv.surfaces.set(si, sf);
      srv.needs_composite = true;
    } else {
      if (((op == static_cast<int64_t>(1LL)) && (msg_bytes >= static_cast<int64_t>(20LL)))) {
        auto bid = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(8LL));
}();
        sf.pending_buf_id = ben::move(bid);
        srv.surfaces.set(si, sf);
      } else {
        if (((op == static_cast<int64_t>(2LL)) || (op == static_cast<int64_t>(9LL)))) {
          sf.damaged = true;
          srv.surfaces.set(si, sf);
        } else {
          if (((op == static_cast<int64_t>(3LL)) && (msg_bytes >= static_cast<int64_t>(12LL)))) {
            auto cb_id = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(8LL));
}();
            sf.pending_frame_cbs.push_back(ben::move(cb_id));
            srv.surfaces.set(si, sf);
          } else {
            if (((op == static_cast<int64_t>(8LL)) && (msg_bytes >= static_cast<int64_t>(12LL)))) {
              auto sc = [&]() { return ben::ffi_read_i32(msg_ptr, static_cast<int64_t>(8LL));
}();
              if (((sc >= static_cast<int64_t>(1LL)) && (sc <= static_cast<int64_t>(4LL)))) {
                sf.buffer_scale = ben::move(sc);
                srv.surfaces.set(si, sf);
              }
            } else {
              if ((op == static_cast<int64_t>(6LL))) {
                { auto __ben_iter = sf.pending_frame_cbs;
                for (const auto& cb : __ben_iter) {
                  sf.active_frame_cbs.push_back(cb);
                } }
                sf.pending_frame_cbs = {};
                if ((sf.pending_buf_id > static_cast<int64_t>(0LL))) {
                  auto bi = wl_server___find_buf_idx(c, sf.pending_buf_id);
                  if ((bi >= static_cast<int64_t>(0LL))) {
                    auto b = c.buffers[bi];
                    auto pi = wl_server___find_pool_idx(c, b.pool_id);
                    if ((pi >= static_cast<int64_t>(0LL))) {
                      auto pl = c.pools[pi];
                      if ((((pl.mapped_ptr != static_cast<int64_t>(0LL)) && (pl.mapped_ptr != (-static_cast<int64_t>(1LL)))) && ((b.offset + (b.stride * b.height)) <= pl.size))) {
                        sf.committed_buf_id = b.id;
                        sf.committed_pixels = (pl.mapped_ptr + b.offset);
                        sf.buf_w = b.width;
                        sf.buf_h = b.height;
                        sf.buf_stride = b.stride;
                        sf.buf_format = b.format;
                        sf.mapped = true;
                        sf.damaged = true;
                      }
                    }
                  }
                }
                if ((!sf.configured_sent)) {
                  if (((sf.role == ben::String("xdg_toplevel")) && (sf.xdg_surface_id > static_cast<int64_t>(0LL)))) {
                    auto serial = wl_server__wl_next_serial(srv);
                    auto cw = sf.layout_w;
                    auto ch = sf.layout_h;
                    if ((cw <= static_cast<int64_t>(0LL))) {
                      cw = srv.output_w;
                    }
                    if ((ch <= static_cast<int64_t>(0LL))) {
                      ch = srv.output_h;
                    }
                    wl_server__wl_send_xdg_configure(srv.libc, fd, sf.xdg_surface_id, sf.xdg_toplevel_id, cw, ch, sf.maximized, true, serial);
                    sf.configured_sent = true;
                    if ((srv.focused_surface_gid == static_cast<int64_t>(0LL))) {
                      srv.focused_surface_gid = sf.global_id;
                      wl_server__wl_send_keyboard_enter(srv, ci, sf.obj_id);
                    }
                  } else {
                    if (((sf.role == ben::String("layer_surface")) && (sf.layer_surface_id > static_cast<int64_t>(0LL)))) {
                      auto serial = wl_server__wl_next_serial(srv);
                      auto cw = sf.req_w;
                      auto ch = sf.req_h;
                      if ((cw <= static_cast<int64_t>(0LL))) {
                        cw = srv.output_w;
                      }
                      if ((ch <= static_cast<int64_t>(0LL))) {
                        ch = srv.output_h;
                      }
                      sf.layout_w = cw;
                      sf.layout_h = ch;
                      wl_server__wl_send_layer_configure(srv.libc, fd, sf.layer_surface_id, serial, cw, ch);
                      sf.configured_sent = true;
                    }
                  }
                }
                srv.surfaces.set(si, sf);
                srv.needs_composite = true;
              }
            }
          }
        }
      }
    }
    return;
  }
  BEN_TRACE_LINE(1100);
  if ((iface == ben::String("xdg_wm_base"))) {
    if (((op == static_cast<int64_t>(2LL)) && (msg_bytes >= static_cast<int64_t>(16LL)))) {
      auto xs_id = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(8LL));
}();
      auto s_obj = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(12LL));
}();
      wl_server___client_add_obj(c, xs_id, ben::String("xdg_surface"), s_obj);
      srv.clients.set(ci, c);
      auto si = wl_server___find_surface_idx(srv, c.id, s_obj);
      if ((si >= static_cast<int64_t>(0LL))) {
        auto sf = srv.surfaces[si];
        sf.xdg_surface_id = ben::move(xs_id);
        srv.surfaces.set(si, sf);
      }
    }
    return;
  }
  BEN_TRACE_LINE(1116);
  if ((iface == ben::String("xdg_surface"))) {
    auto s_obj = obj.target_id;
    auto si = wl_server___find_surface_idx(srv, c.id, s_obj);
    if (((op == static_cast<int64_t>(1LL)) && (msg_bytes >= static_cast<int64_t>(12LL)))) {
      auto tl_id = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(8LL));
}();
      wl_server___client_add_obj(c, tl_id, ben::String("xdg_toplevel"), s_obj);
      srv.clients.set(ci, c);
      if ((si >= static_cast<int64_t>(0LL))) {
        auto sf = srv.surfaces[si];
        sf.role = ben::String("xdg_toplevel");
        sf.xdg_toplevel_id = ben::move(tl_id);
        srv.surfaces.set(si, sf);
      }
    } else {
      if (((op == static_cast<int64_t>(4LL)) && (si >= static_cast<int64_t>(0LL)))) {
        auto sf = srv.surfaces[si];
        sf.acked = true;
        srv.surfaces.set(si, sf);
      }
    }
    return;
  }
  BEN_TRACE_LINE(1137);
  if ((iface == ben::String("xdg_toplevel"))) {
    auto s_obj = obj.target_id;
    auto si = wl_server___find_surface_idx(srv, c.id, s_obj);
    if ((si < static_cast<int64_t>(0LL))) {
      return;
    }
    auto sf = srv.surfaces[si];
    if ((op == static_cast<int64_t>(0LL))) {
      sf.closed = true;
      sf.mapped = false;
      srv.surfaces.set(si, sf);
      srv.needs_composite = true;
    } else {
      if ((op == static_cast<int64_t>(2LL))) {
        sf.title = wl_server___read_wl_string(msg_ptr, static_cast<int64_t>(8LL), msg_bytes);
        srv.surfaces.set(si, sf);
        srv.needs_composite = true;
      } else {
        if ((op == static_cast<int64_t>(3LL))) {
          sf.app_id = wl_server___read_wl_string(msg_ptr, static_cast<int64_t>(8LL), msg_bytes);
          srv.surfaces.set(si, sf);
          srv.needs_composite = true;
        } else {
          if ((op == static_cast<int64_t>(9LL))) {
            sf.maximized = true;
            auto serial = wl_server__wl_next_serial(srv);
            wl_server__wl_send_xdg_configure(srv.libc, fd, sf.xdg_surface_id, sf.xdg_toplevel_id, srv.output_w, srv.output_h, true, true, serial);
            srv.surfaces.set(si, sf);
            srv.needs_composite = true;
          } else {
            if ((op == static_cast<int64_t>(10LL))) {
              sf.maximized = false;
              auto serial = wl_server__wl_next_serial(srv);
              wl_server__wl_send_xdg_configure(srv.libc, fd, sf.xdg_surface_id, sf.xdg_toplevel_id, sf.layout_w, sf.layout_h, false, true, serial);
              srv.surfaces.set(si, sf);
              srv.needs_composite = true;
            } else {
              if ((op == static_cast<int64_t>(13LL))) {
                sf.minimized = true;
                srv.surfaces.set(si, sf);
                srv.needs_composite = true;
              }
            }
          }
        }
      }
    }
    return;
  }
  BEN_TRACE_LINE(1179);
  if ((iface == ben::String("zwlr_layer_shell_v1"))) {
    if (((op == static_cast<int64_t>(0LL)) && (msg_bytes >= static_cast<int64_t>(28LL)))) {
      auto ls_id = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(8LL));
}();
      auto s_obj = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(12LL));
}();
      auto layer_v = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(20LL));
}();
      auto ns_str = wl_server___read_wl_string(msg_ptr, static_cast<int64_t>(24LL), msg_bytes);
      wl_server___client_add_obj(c, ls_id, ben::String("zwlr_layer_surface_v1"), s_obj);
      srv.clients.set(ci, c);
      auto si = wl_server___find_surface_idx(srv, c.id, s_obj);
      if ((si >= static_cast<int64_t>(0LL))) {
        auto sf = srv.surfaces[si];
        sf.role = ben::String("layer_surface");
        sf.layer_surface_id = ben::move(ls_id);
        sf.layer = ben::move(layer_v);
        sf.namespace_str = ns_str;
        if (sf.title.empty()) {
          sf.title = ben::move(ns_str);
        }
        srv.surfaces.set(si, sf);
      }
    }
    return;
  }
  BEN_TRACE_LINE(1203);
  if ((iface == ben::String("zwlr_layer_surface_v1"))) {
    auto s_obj = obj.target_id;
    auto si = wl_server___find_surface_idx(srv, c.id, s_obj);
    if ((si < static_cast<int64_t>(0LL))) {
      return;
    }
    auto sf = srv.surfaces[si];
    if (((op == static_cast<int64_t>(0LL)) && (msg_bytes >= static_cast<int64_t>(16LL)))) {
      sf.req_w = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(8LL));
}();
      sf.req_h = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(12LL));
}();
      srv.surfaces.set(si, sf);
    } else {
      if (((op == static_cast<int64_t>(1LL)) && (msg_bytes >= static_cast<int64_t>(12LL)))) {
        sf.anchor = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(8LL));
}();
        srv.surfaces.set(si, sf);
      } else {
        if (((op == static_cast<int64_t>(2LL)) && (msg_bytes >= static_cast<int64_t>(12LL)))) {
          sf.exclusive_zone = [&]() { return ben::ffi_read_i32(msg_ptr, static_cast<int64_t>(8LL));
}();
          srv.surfaces.set(si, sf);
          srv.needs_composite = true;
        } else {
          if (((op == static_cast<int64_t>(3LL)) && (msg_bytes >= static_cast<int64_t>(24LL)))) {
            sf.margin_top = [&]() { return ben::ffi_read_i32(msg_ptr, static_cast<int64_t>(8LL));
}();
            sf.margin_right = [&]() { return ben::ffi_read_i32(msg_ptr, static_cast<int64_t>(12LL));
}();
            sf.margin_bottom = [&]() { return ben::ffi_read_i32(msg_ptr, static_cast<int64_t>(16LL));
}();
            sf.margin_left = [&]() { return ben::ffi_read_i32(msg_ptr, static_cast<int64_t>(20LL));
}();
            srv.surfaces.set(si, sf);
          } else {
            if ((op == static_cast<int64_t>(6LL))) {
              sf.acked = true;
              srv.surfaces.set(si, sf);
            } else {
              if ((op == static_cast<int64_t>(7LL))) {
                sf.closed = true;
                sf.mapped = false;
                srv.surfaces.set(si, sf);
                srv.needs_composite = true;
              }
            }
          }
        }
      }
    }
    return;
  }
  BEN_TRACE_LINE(1250);
  if ((iface == ben::String("wl_seat"))) {
    if (((op == static_cast<int64_t>(0LL)) && (msg_bytes >= static_cast<int64_t>(12LL)))) {
      auto pid = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(8LL));
}();
      c.pointer_id = pid;
      wl_server___client_add_obj(c, pid, ben::String("wl_pointer"), static_cast<int64_t>(0LL));
      srv.clients.set(ci, c);
    } else {
      if (((op == static_cast<int64_t>(1LL)) && (msg_bytes >= static_cast<int64_t>(12LL)))) {
        auto kid = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(8LL));
}();
        c.keyboard_id = kid;
        wl_server___client_add_obj(c, kid, ben::String("wl_keyboard"), static_cast<int64_t>(0LL));
        srv.clients.set(ci, c);
        auto mr = wl_server__wl_msg_new(kid, static_cast<int64_t>(5LL));
        wl_server__wl_msg_u32(mr, static_cast<int64_t>(25LL));
        wl_server__wl_msg_u32(mr, static_cast<int64_t>(400LL));
        (void)(wl_server__wl_send_msg(srv.libc, fd, mr));
      }
    }
    return;
  }
  BEN_TRACE_LINE(1272);
  if ((iface == ben::String("zxdg_decoration_manager_v1"))) {
    if (((op == static_cast<int64_t>(1LL)) && (msg_bytes >= static_cast<int64_t>(16LL)))) {
      auto did = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(8LL));
}();
      wl_server___client_add_obj(c, did, ben::String("zxdg_toplevel_decoration_v1"), static_cast<int64_t>(0LL));
      srv.clients.set(ci, c);
      wl_server__wl_send_deco_configure(srv.libc, fd, did, static_cast<int64_t>(1LL));
    }
    return;
  }
  BEN_TRACE_LINE(1281);
  if ((iface == ben::String("wp_fractional_scale_manager_v1"))) {
    if (((op == static_cast<int64_t>(1LL)) && (msg_bytes >= static_cast<int64_t>(16LL)))) {
      auto fid = [&]() { return ben::ffi_read_u32(msg_ptr, static_cast<int64_t>(8LL));
}();
      wl_server___client_add_obj(c, fid, ben::String("wp_fractional_scale_v1"), static_cast<int64_t>(0LL));
      srv.clients.set(ci, c);
      wl_server__wl_send_frac_scale(srv.libc, fd, fid, static_cast<int64_t>(120LL));
    }
    return;
  }
}

void wl_server___read_client(WlServer& srv, int64_t ci) {
  BEN_TRACE_FN("wl_server___read_client", "src/wl_server.ben", 1291);
  BEN_TRACE_LINE(1292);
  auto c = srv.clients[ci];
  BEN_TRACE_LINE(1293);
  if (((!c.alive) || (c.fd < static_cast<int64_t>(0LL)))) {
    return;
  }
  BEN_TRACE_LINE(1295);
  int64_t reads = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1296);
  while (((reads < static_cast<int64_t>(16LL)) && c.alive)) {
    reads += static_cast<int64_t>(1LL);
    auto space = (c.recv_cap - c.recv_len);
    if ((space < static_cast<int64_t>(4096LL))) {
      break;
    }
    int64_t n = static_cast<int64_t>(0LL);
    {
      auto cmsg_cap = static_cast<int64_t>(256LL);
      auto cmsg = ben::ffi_alloc(cmsg_cap);
      ben::ffi_memset(cmsg, static_cast<int64_t>(0LL), cmsg_cap);
      auto iov = WlIovec{(c.recv_buf + c.recv_len), space};
      auto hdr = WlMsgHdr{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), reinterpret_cast<int64_t>(&(iov)), static_cast<int64_t>(1LL), cmsg, cmsg_cap, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)};
      n = ben::ffi_call3(srv.libc.fn_recvmsg, c.fd, reinterpret_cast<int64_t>(&(hdr)), static_cast<int64_t>(1073741888LL));
      if ((n > static_cast<int64_t>(0LL))) {
        c.recv_len += n;
        auto clen_total = hdr.msg_controllen;
        int64_t off = static_cast<int64_t>(0LL);
        while (((off + static_cast<int64_t>(16LL)) <= clen_total)) {
          auto clen = ben::ffi_read_i64(cmsg, off);
          if (((clen < static_cast<int64_t>(16LL)) || ((off + clen) > clen_total))) {
            break;
          }
          auto clevel = ben::ffi_read_i32(cmsg, (off + static_cast<int64_t>(8LL)));
          auto ctype = ben::ffi_read_i32(cmsg, (off + static_cast<int64_t>(12LL)));
          if (((clevel == static_cast<int64_t>(1LL)) && (ctype == static_cast<int64_t>(1LL)))) {
            auto nfds = ((clen - static_cast<int64_t>(16LL)) / static_cast<int64_t>(4LL));
            int64_t k = static_cast<int64_t>(0LL);
            while ((k < nfds)) {
              auto rfd = ben::ffi_read_i32(cmsg, ((off + static_cast<int64_t>(16LL)) + (k * static_cast<int64_t>(4LL))));
              if ((rfd >= static_cast<int64_t>(0LL))) {
                c.recv_fds.push_back(rfd);
              }
              k += static_cast<int64_t>(1LL);
            }
          }
          off += (((clen + static_cast<int64_t>(7LL)) / static_cast<int64_t>(8LL)) * static_cast<int64_t>(8LL));
        }
      }
      ben::ffi_free(cmsg);
    }
    srv.clients.set(ci, c);
    if ((n == static_cast<int64_t>(0LL))) {
      wl_server___disconnect_client(srv, ci);
      return;
    }
    if ((n < static_cast<int64_t>(0LL))) {
      break;
    }
    int64_t pos = static_cast<int64_t>(0LL);
    while (((pos + static_cast<int64_t>(8LL)) <= c.recv_len)) {
      auto obj_id = [&]() { return ben::ffi_read_u32(c.recv_buf, pos);
}();
      auto sz_op = [&]() { return ben::ffi_read_u32(c.recv_buf, (pos + static_cast<int64_t>(4LL)));
}();
      auto op = (sz_op & static_cast<int64_t>(65535LL));
      auto mbytes = ((sz_op >> static_cast<int64_t>(16LL)) & static_cast<int64_t>(65535LL));
      if (((mbytes < static_cast<int64_t>(8LL)) || ((pos + mbytes) > c.recv_len))) {
        break;
      }
      wl_server___handle_client_msg(srv, ci, obj_id, op, (c.recv_buf + pos), mbytes);
      c = srv.clients[ci];
      if ((!c.alive)) {
        return;
      }
      pos += mbytes;
    }
    if ((pos > static_cast<int64_t>(0LL))) {
      auto rem = (c.recv_len - pos);
      if ((rem > static_cast<int64_t>(0LL))) {
        {
          (void)(ben::ffi_call3(srv.libc.fn_memmove, c.recv_buf, (c.recv_buf + pos), rem));
        }
      }
      c.recv_len = rem;
      srv.clients.set(ci, c);
    }
  }
}

void wl_server__wl_server_dispatch(WlServer& srv) {
  BEN_TRACE_FN("wl_server__wl_server_dispatch", "src/wl_server.ben", 1361);
  BEN_TRACE_LINE(1362);
  (void)(wl_server__wl_accept_clients(srv));
  BEN_TRACE_LINE(1363);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1364);
  while ((i < __ben_field_or_len(srv.clients))) {
    if (srv.clients[i].alive) {
      wl_server___read_client(srv, i);
    }
    i += static_cast<int64_t>(1LL);
  }
}

void wl_server__wl_server_finish_frame(WlServer& srv) {
  BEN_TRACE_FN("wl_server__wl_server_finish_frame", "src/wl_server.ben", 1370);
  BEN_TRACE_LINE(1371);
  auto now_ms = wl_server__wl_now_ms(srv.libc);
  BEN_TRACE_LINE(1372);
  int64_t si = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1373);
  while ((si < __ben_field_or_len(srv.surfaces))) {
    auto sf = srv.surfaces[si];
    if (((!sf.closed) && ((__ben_field_or_len(sf.active_frame_cbs) > static_cast<int64_t>(0LL)) || (sf.damaged && (sf.committed_buf_id > static_cast<int64_t>(0LL)))))) {
      auto ci = wl_server___find_client_idx(srv, sf.client_id);
      if (((ci >= static_cast<int64_t>(0LL)) && srv.clients[ci].alive)) {
        auto cfd = srv.clients[ci].fd;
        { auto __ben_iter = sf.active_frame_cbs;
        for (const auto& cb : __ben_iter) {
          wl_server__wl_send_callback_done(srv.libc, cfd, cb, now_ms);
        } }
        sf.active_frame_cbs = {};
        if ((sf.damaged && (sf.committed_buf_id > static_cast<int64_t>(0LL)))) {
          wl_server__wl_send_buffer_release(srv.libc, cfd, sf.committed_buf_id);
          sf.damaged = false;
        }
        srv.surfaces.set(si, sf);
      }
    }
    si += static_cast<int64_t>(1LL);
  }
}

void wl_server__wl_configure_surface_size(WlServer& srv, int64_t surface_gid, int64_t x, int64_t y, int64_t w, int64_t h) {
  BEN_TRACE_FN("wl_server__wl_configure_surface_size", "src/wl_server.ben", 1389);
  BEN_TRACE_LINE(1390);
  auto si = wl_server__wl_find_surface_by_gid(srv, surface_gid);
  BEN_TRACE_LINE(1391);
  if ((si < static_cast<int64_t>(0LL))) {
    return;
  }
  BEN_TRACE_LINE(1393);
  auto sf = srv.surfaces[si];
  BEN_TRACE_LINE(1394);
  if ((sf.closed || (sf.role != ben::String("xdg_toplevel")))) {
    return;
  }
  BEN_TRACE_LINE(1396);
  sf.layout_x = x;
  BEN_TRACE_LINE(1397);
  sf.layout_y = y;
  BEN_TRACE_LINE(1398);
  auto changed = ((sf.layout_w != w) || (sf.layout_h != h));
  BEN_TRACE_LINE(1399);
  sf.layout_w = w;
  BEN_TRACE_LINE(1400);
  sf.layout_h = h;
  BEN_TRACE_LINE(1401);
  srv.surfaces.set(si, sf);
  BEN_TRACE_LINE(1402);
  if (((((changed && sf.configured_sent) && (sf.xdg_surface_id > static_cast<int64_t>(0LL))) && (w > static_cast<int64_t>(0LL))) && (h > static_cast<int64_t>(0LL)))) {
    auto ci = wl_server___find_client_idx(srv, sf.client_id);
    if (((ci >= static_cast<int64_t>(0LL)) && srv.clients[ci].alive)) {
      auto serial = wl_server__wl_next_serial(srv);
      auto is_foc = (srv.focused_surface_gid == sf.global_id);
      wl_server__wl_send_xdg_configure(srv.libc, srv.clients[ci].fd, sf.xdg_surface_id, sf.xdg_toplevel_id, w, h, sf.maximized, is_foc, serial);
    }
  }
}

void wl_server__wl_close_surface(WlServer& srv, int64_t surface_gid) {
  BEN_TRACE_FN("wl_server__wl_close_surface", "src/wl_server.ben", 1410);
  BEN_TRACE_LINE(1411);
  auto si = wl_server__wl_find_surface_by_gid(srv, surface_gid);
  BEN_TRACE_LINE(1412);
  if ((si < static_cast<int64_t>(0LL))) {
    return;
  }
  BEN_TRACE_LINE(1414);
  auto sf = srv.surfaces[si];
  BEN_TRACE_LINE(1415);
  auto ci = wl_server___find_client_idx(srv, sf.client_id);
  BEN_TRACE_LINE(1416);
  if ((((ci >= static_cast<int64_t>(0LL)) && srv.clients[ci].alive) && (sf.xdg_toplevel_id > static_cast<int64_t>(0LL)))) {
    wl_server__wl_send_xdg_close(srv.libc, srv.clients[ci].fd, sf.xdg_toplevel_id);
  }
}

void wl_server__wl_server_shutdown(WlServer& srv) {
  BEN_TRACE_FN("wl_server__wl_server_shutdown", "src/wl_server.ben", 1420);
  BEN_TRACE_LINE(1421);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1422);
  while ((i < __ben_field_or_len(srv.clients))) {
    if (srv.clients[i].alive) {
      wl_server___disconnect_client(srv, i);
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(1426);
  if ((srv.listen_fd >= static_cast<int64_t>(0LL))) {
    {
      (void)(ben::ffi_call1(srv.libc.fn_close, srv.listen_fd));
      if ((!srv.socket_path.empty())) {
        auto cur_ino = wl_server__wl_stat_ino(srv.libc, srv.socket_path);
        if ((cur_ino == srv.socket_ino)) {
          (void)(ben::ffi_call1(srv.libc.fn_unlink, ben::ffi_cstr(srv.socket_path)));
        }
      }
    }
    srv.listen_fd = (-static_cast<int64_t>(1LL));
  }
  BEN_TRACE_LINE(1434);
  if ((srv.lock_fd >= static_cast<int64_t>(0LL))) {
    {
      (void)(ben::ffi_call1(srv.libc.fn_close, srv.lock_fd));
      if ((!srv.socket_path.empty())) {
        (void)(ben::ffi_call1(srv.libc.fn_unlink, ben::ffi_cstr((ben::to_str(srv.socket_path) + ben::String(".lock")))));
      }
    }
    srv.lock_fd = (-static_cast<int64_t>(1LL));
  }
}

