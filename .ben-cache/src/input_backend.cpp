#include "ben_common.hpp"

int64_t input_backend___inp_i32_sext(int64_t v) {
  BEN_TRACE_FN("input_backend___inp_i32_sext", "src/input_backend.ben", 35);
  BEN_TRACE_LINE(36);
  auto u = (v & static_cast<int64_t>(4294967295LL));
  BEN_TRACE_LINE(37);
  if ((u >= static_cast<int64_t>(2147483648LL))) {
    return (u - static_cast<int64_t>(4294967296LL));
  }
  BEN_TRACE_LINE(39);
  return u;
}

int64_t input_backend___inp_read_u16(int64_t ptr, int64_t off) {
  BEN_TRACE_FN("input_backend___inp_read_u16", "src/input_backend.ben", 41);
  BEN_TRACE_LINE(42);
  auto lo = ben::ffi_read_u8(ptr, off);
  auto hi = ben::ffi_read_u8(ptr, (off + static_cast<int64_t>(1LL)));
  return (lo | (hi << static_cast<int64_t>(8LL)));
}

int64_t input_backend___inp_clamp(int64_t v, int64_t lo, int64_t hi) {
  BEN_TRACE_FN("input_backend___inp_clamp", "src/input_backend.ben", 47);
  BEN_TRACE_LINE(48);
  if ((v < lo)) {
    return lo;
  }
  BEN_TRACE_LINE(50);
  if ((v > hi)) {
    return hi;
  }
  BEN_TRACE_LINE(52);
  return v;
}

InputBackend input_backend__input_empty(int64_t out_w, int64_t out_h) {
  BEN_TRACE_FN("input_backend__input_empty", "src/input_backend.ben", 54);
  BEN_TRACE_LINE(55);
  return InputBackend{false, {}, (out_w / static_cast<int64_t>(2LL)), (out_h / static_cast<int64_t>(2LL)), out_w, out_h, false, false, false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)};
}

InputBackend input_backend__input_init(int64_t out_w, int64_t out_h) {
  BEN_TRACE_FN("input_backend__input_init", "src/input_backend.ben", 72);
  BEN_TRACE_LINE(73);
  auto inp = input_backend__input_empty(out_w, out_h);
  BEN_TRACE_LINE(74);
  {
    auto h_libc = ben::ffi_dlopen(ben::String("libc.so.6"));
    inp.fn_open = ben::ffi_dlsym(h_libc, ben::String("open"));
    inp.fn_read = ben::ffi_dlsym(h_libc, ben::String("read"));
    inp.fn_close = ben::ffi_dlsym(h_libc, ben::String("close"));
    inp.fn_ioctl = ben::ffi_dlsym(h_libc, ben::String("ioctl"));
    if (((inp.fn_open == static_cast<int64_t>(0LL)) || (inp.fn_read == static_cast<int64_t>(0LL)))) {
      return inp;
    }
    auto abs_buf = ben::ffi_alloc(static_cast<int64_t>(24LL));
    int64_t idx = static_cast<int64_t>(0LL);
    while ((idx < static_cast<int64_t>(16LL))) {
      auto path = (ben::String("/dev/input/event") + ben::to_str(idx));
      auto fd = input_backend___inp_i32_sext(ben::ffi_call3(inp.fn_open, ben::ffi_cstr(path), static_cast<int64_t>(526336LL), static_cast<int64_t>(0LL)));
      if ((fd >= static_cast<int64_t>(0LL))) {
        auto has_abs = false;
        int64_t min_x = static_cast<int64_t>(0LL);
        int64_t max_x = static_cast<int64_t>(32767LL);
        int64_t min_y = static_cast<int64_t>(0LL);
        int64_t max_y = static_cast<int64_t>(32767LL);
        if ((inp.fn_ioctl != static_cast<int64_t>(0LL))) {
          ben::ffi_memset(abs_buf, static_cast<int64_t>(0LL), static_cast<int64_t>(24LL));
          auto rx = input_backend___inp_i32_sext(ben::ffi_call3(inp.fn_ioctl, fd, static_cast<int64_t>(2149074240LL), abs_buf));
          if ((rx == static_cast<int64_t>(0LL))) {
            auto ax_min = ben::ffi_read_i32(abs_buf, static_cast<int64_t>(4LL));
            auto ax_max = ben::ffi_read_i32(abs_buf, static_cast<int64_t>(8LL));
            if ((ax_max > ax_min)) {
              min_x = ax_min;
              max_x = ax_max;
              ben::ffi_memset(abs_buf, static_cast<int64_t>(0LL), static_cast<int64_t>(24LL));
              auto ry = input_backend___inp_i32_sext(ben::ffi_call3(inp.fn_ioctl, fd, static_cast<int64_t>(2149074241LL), abs_buf));
              if ((ry == static_cast<int64_t>(0LL))) {
                auto ay_min = ben::ffi_read_i32(abs_buf, static_cast<int64_t>(4LL));
                auto ay_max = ben::ffi_read_i32(abs_buf, static_cast<int64_t>(8LL));
                if ((ay_max > ay_min)) {
                  min_y = ay_min;
                  max_y = ay_max;
                  has_abs = true;
                }
              }
            }
          }
        }
        inp.devices.push_back(InputDevice{fd, path, has_abs, min_x, max_x, min_y, max_y});
      }
      idx += static_cast<int64_t>(1LL);
    }
    ben::ffi_free(abs_buf);
  }
  BEN_TRACE_LINE(128);
  if ((__ben_field_or_len(inp.devices) > static_cast<int64_t>(0LL))) {
    inp.active = true;
    ben::print((ben::String("INFO arbor-ben/input: opened ") + ben::to_str(__ben_field_or_len(inp.devices)) + ben::String(" evdev input device(s)")));
  }
  BEN_TRACE_LINE(131);
  return inp;
}

ben::Array<int64_t> input_backend__input_collect_fds(const InputBackend& inp) {
  BEN_TRACE_FN("input_backend__input_collect_fds", "src/input_backend.ben", 133);
  BEN_TRACE_LINE(134);
  ben::Array<int64_t> fds;
  BEN_TRACE_LINE(135);
  { auto __ben_iter = inp.devices;
  for (const auto& d : __ben_iter) {
    if ((d.fd >= static_cast<int64_t>(0LL))) {
      fds.push_back(d.fd);
    }
  } }
  BEN_TRACE_LINE(138);
  return fds;
}

int64_t input_backend___inp_hit_surface(const WlServer& srv, int64_t px, int64_t py) {
  BEN_TRACE_FN("input_backend___inp_hit_surface", "src/input_backend.ben", 141);
  BEN_TRACE_LINE(143);
  int64_t i = (__ben_field_or_len(srv.surfaces) - static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(144);
  while ((i >= static_cast<int64_t>(0LL))) {
    auto sf = srv.surfaces[i];
    if (((((!sf.closed) && sf.mapped) && (sf.role == ben::String("layer_surface"))) && ((sf.layer == static_cast<int64_t>(2LL)) || (sf.layer == static_cast<int64_t>(3LL))))) {
      if (((((px >= sf.layout_x) && (px < (sf.layout_x + sf.layout_w))) && (py >= sf.layout_y)) && (py < (sf.layout_y + sf.layout_h)))) {
        return i;
      }
    }
    i -= static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(151);
  i = (__ben_field_or_len(srv.surfaces) - static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(152);
  while ((i >= static_cast<int64_t>(0LL))) {
    auto sf = srv.surfaces[i];
    if (((((!sf.closed) && sf.mapped) && (sf.role == ben::String("xdg_toplevel"))) && (!sf.minimized))) {
      if (((((px >= sf.layout_x) && (px < (sf.layout_x + sf.layout_w))) && (py >= sf.layout_y)) && (py < (sf.layout_y + sf.layout_h)))) {
        return i;
      }
    }
    i -= static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(159);
  i = (__ben_field_or_len(srv.surfaces) - static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(160);
  while ((i >= static_cast<int64_t>(0LL))) {
    auto sf = srv.surfaces[i];
    if (((((!sf.closed) && sf.mapped) && (sf.role == ben::String("layer_surface"))) && ((sf.layer == static_cast<int64_t>(0LL)) || (sf.layer == static_cast<int64_t>(1LL))))) {
      if (((((px >= sf.layout_x) && (px < (sf.layout_x + sf.layout_w))) && (py >= sf.layout_y)) && (py < (sf.layout_y + sf.layout_h)))) {
        return i;
      }
    }
    i -= static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(166);
  return (-static_cast<int64_t>(1LL));
}

int64_t input_backend___inp_find_client_idx(const WlServer& srv, int64_t client_id) {
  BEN_TRACE_FN("input_backend___inp_find_client_idx", "src/input_backend.ben", 168);
  BEN_TRACE_LINE(169);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(170);
  while ((i < __ben_field_or_len(srv.clients))) {
    if ((srv.clients[i].id == client_id)) {
      return i;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(174);
  return (-static_cast<int64_t>(1LL));
}

void input_backend___inp_update_pointer_pos(InputBackend& inp, WlServer& srv) {
  BEN_TRACE_FN("input_backend___inp_update_pointer_pos", "src/input_backend.ben", 176);
  BEN_TRACE_LINE(177);
  auto si = input_backend___inp_hit_surface(srv, inp.ptr_x, inp.ptr_y);
  BEN_TRACE_LINE(178);
  if ((si >= static_cast<int64_t>(0LL))) {
    auto sf = srv.surfaces[si];
    auto sx = (inp.ptr_x - sf.layout_x);
    auto sy = (inp.ptr_y - sf.layout_y);
    auto ci = input_backend___inp_find_client_idx(srv, sf.client_id);
    if ((ci >= static_cast<int64_t>(0LL))) {
      if ((srv.pointer_surface_gid != sf.global_id)) {
        srv.pointer_surface_gid = sf.global_id;
        wl_server__wl_send_pointer_enter(srv, ci, sf.obj_id, sx, sy);
      } else {
        wl_server__wl_send_pointer_motion(srv, ci, sx, sy);
      }
    }
  } else {
    srv.pointer_surface_gid = static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(191);
  srv.needs_composite = true;
}

int64_t input_backend___inp_mod_mask(const InputBackend& inp) {
  BEN_TRACE_FN("input_backend___inp_mod_mask", "src/input_backend.ben", 193);
  BEN_TRACE_LINE(194);
  int64_t m = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(195);
  if (inp.mod_shift) {
    m = (m | static_cast<int64_t>(1LL));
  }
  BEN_TRACE_LINE(197);
  if (inp.mod_ctrl) {
    m = (m | static_cast<int64_t>(4LL));
  }
  BEN_TRACE_LINE(199);
  if (inp.mod_alt) {
    m = (m | static_cast<int64_t>(8LL));
  }
  BEN_TRACE_LINE(201);
  if (inp.mod_super) {
    m = (m | static_cast<int64_t>(64LL));
  }
  BEN_TRACE_LINE(203);
  return m;
}

void input_backend___inp_handle_key(InputBackend& inp, WlServer& srv, ben::Array<WorkspaceState>& workspaces, int64_t& active_ws_idx, bool& overview_open, bool& should_quit, int64_t code, int64_t value) {
  BEN_TRACE_FN("input_backend___inp_handle_key", "src/input_backend.ben", 205);
  BEN_TRACE_LINE(207);
  if (((code >= static_cast<int64_t>(272LL)) && (code <= static_cast<int64_t>(279LL)))) {
    auto si = input_backend___inp_hit_surface(srv, inp.ptr_x, inp.ptr_y);
    if ((si >= static_cast<int64_t>(0LL))) {
      auto sf = srv.surfaces[si];
      auto ci = input_backend___inp_find_client_idx(srv, sf.client_id);
      if ((((value == static_cast<int64_t>(1LL)) && (sf.role == ben::String("xdg_toplevel"))) && (srv.focused_surface_gid != sf.global_id))) {
        srv.focused_surface_gid = sf.global_id;
        if ((ci >= static_cast<int64_t>(0LL))) {
          wl_server__wl_send_keyboard_enter(srv, ci, sf.obj_id);
        }
        srv.needs_composite = true;
      }
      if ((ci >= static_cast<int64_t>(0LL))) {
        int64_t btn_state = static_cast<int64_t>(0LL);
        if ((value != static_cast<int64_t>(0LL))) {
          btn_state = static_cast<int64_t>(1LL);
        }
        wl_server__wl_send_pointer_button(srv, ci, code, btn_state);
      }
    }
    return;
  }
  BEN_TRACE_LINE(225);
  auto pressed = (value != static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(226);
  auto mod_changed = false;
  BEN_TRACE_LINE(227);
  if (((code == static_cast<int64_t>(42LL)) || (code == static_cast<int64_t>(54LL)))) {
    inp.mod_shift = ben::move(pressed);
    mod_changed = true;
  } else {
    if (((code == static_cast<int64_t>(29LL)) || (code == static_cast<int64_t>(97LL)))) {
      inp.mod_ctrl = ben::move(pressed);
      mod_changed = true;
    } else {
      if (((code == static_cast<int64_t>(56LL)) || (code == static_cast<int64_t>(100LL)))) {
        inp.mod_alt = ben::move(pressed);
        mod_changed = true;
      } else {
        if (((code == static_cast<int64_t>(125LL)) || (code == static_cast<int64_t>(126LL)))) {
          inp.mod_super = ben::move(pressed);
          mod_changed = true;
        }
      }
    }
  }
  BEN_TRACE_LINE(241);
  if ((inp.mod_super && (value == static_cast<int64_t>(1LL)))) {
    if ((code == static_cast<int64_t>(16LL))) {
      if ((srv.focused_surface_gid > static_cast<int64_t>(0LL))) {
        wl_server__wl_close_surface(srv, srv.focused_surface_gid);
      }
      return;
    } else {
      if ((code == static_cast<int64_t>(15LL))) {
        overview_open = (!overview_open);
        srv.needs_composite = true;
        return;
      } else {
        if (((code >= static_cast<int64_t>(2LL)) && (code <= static_cast<int64_t>(10LL)))) {
          auto widx = (code - static_cast<int64_t>(2LL));
          if (((widx >= static_cast<int64_t>(0LL)) && (widx < __ben_field_or_len(workspaces)))) {
            active_ws_idx = ben::move(widx);
            srv.needs_composite = true;
          }
          return;
        } else {
          if (((code == static_cast<int64_t>(1LL)) && inp.mod_shift)) {
            should_quit = true;
            return;
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(265);
  if ((srv.focused_surface_gid > static_cast<int64_t>(0LL))) {
    auto si = wl_server__wl_find_surface_by_gid(srv, srv.focused_surface_gid);
    if ((si >= static_cast<int64_t>(0LL))) {
      auto sf = srv.surfaces[si];
      auto ci = input_backend___inp_find_client_idx(srv, sf.client_id);
      if ((ci >= static_cast<int64_t>(0LL))) {
        if (mod_changed) {
          wl_server__wl_send_keyboard_modifiers(srv, ci, input_backend___inp_mod_mask(inp), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
        }
        if (((value == static_cast<int64_t>(0LL)) || (value == static_cast<int64_t>(1LL)))) {
          wl_server__wl_send_keyboard_key(srv, ci, code, value);
        }
      }
    }
  }
}

void input_backend__input_dispatch(InputBackend& inp, WlServer& srv, ben::Array<WorkspaceState>& workspaces, int64_t& active_ws_idx, bool& overview_open, bool& should_quit) {
  BEN_TRACE_FN("input_backend__input_dispatch", "src/input_backend.ben", 277);
  BEN_TRACE_LINE(278);
  if (((!inp.active) || inp.devices.empty())) {
    return;
  }
  BEN_TRACE_LINE(281);
  auto ev_buf = [&]() { return ben::ffi_alloc(static_cast<int64_t>(1536LL));
}();
  BEN_TRACE_LINE(283);
  int64_t di = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(284);
  while ((di < __ben_field_or_len(inp.devices))) {
    auto dev = inp.devices[di];
    if ((dev.fd >= static_cast<int64_t>(0LL))) {
      auto n = [&]() { return ben::ffi_call3(inp.fn_read, dev.fd, ev_buf, static_cast<int64_t>(1536LL));
}();
      if ((n >= static_cast<int64_t>(24LL))) {
        auto count = (n / static_cast<int64_t>(24LL));
        auto ptr_moved = false;
        int64_t ei = static_cast<int64_t>(0LL);
        while ((ei < count)) {
          auto base = (ev_buf + (ei * static_cast<int64_t>(24LL)));
          auto ev_type = input_backend___inp_read_u16(base, static_cast<int64_t>(16LL));
          auto ev_code = input_backend___inp_read_u16(base, static_cast<int64_t>(18LL));
          auto ev_val = [&]() { return ben::ffi_read_i32(base, static_cast<int64_t>(20LL));
}();
          if ((ev_type == static_cast<int64_t>(1LL))) {
            input_backend___inp_handle_key(inp, srv, workspaces, active_ws_idx, overview_open, should_quit, ev_code, ev_val);
          } else {
            if ((ev_type == static_cast<int64_t>(2LL))) {
              if ((ev_code == static_cast<int64_t>(0LL))) {
                inp.ptr_x = input_backend___inp_clamp((inp.ptr_x + ev_val), static_cast<int64_t>(0LL), (inp.out_w - static_cast<int64_t>(1LL)));
                ptr_moved = true;
              } else {
                if ((ev_code == static_cast<int64_t>(1LL))) {
                  inp.ptr_y = input_backend___inp_clamp((inp.ptr_y + ev_val), static_cast<int64_t>(0LL), (inp.out_h - static_cast<int64_t>(1LL)));
                  ptr_moved = true;
                } else {
                  if ((ev_code == static_cast<int64_t>(8LL))) {
                    auto si = input_backend___inp_hit_surface(srv, inp.ptr_x, inp.ptr_y);
                    if ((si >= static_cast<int64_t>(0LL))) {
                      auto sf = srv.surfaces[si];
                      auto ci = input_backend___inp_find_client_idx(srv, sf.client_id);
                      if ((ci >= static_cast<int64_t>(0LL))) {
                        wl_server__wl_send_pointer_axis(srv, ci, static_cast<int64_t>(0LL), (static_cast<int64_t>(0LL) - (ev_val * static_cast<int64_t>(15LL))));
                      }
                    }
                  }
                }
              }
            } else {
              if ((ev_type == static_cast<int64_t>(3LL))) {
                if ((((ev_code == static_cast<int64_t>(0LL)) && dev.has_abs) && (dev.abs_max_x > dev.abs_min_x))) {
                  auto span = (dev.abs_max_x - dev.abs_min_x);
                  inp.ptr_x = input_backend___inp_clamp((((ev_val - dev.abs_min_x) * (inp.out_w - static_cast<int64_t>(1LL))) / span), static_cast<int64_t>(0LL), (inp.out_w - static_cast<int64_t>(1LL)));
                  ptr_moved = true;
                } else {
                  if ((((ev_code == static_cast<int64_t>(1LL)) && dev.has_abs) && (dev.abs_max_y > dev.abs_min_y))) {
                    auto span = (dev.abs_max_y - dev.abs_min_y);
                    inp.ptr_y = input_backend___inp_clamp((((ev_val - dev.abs_min_y) * (inp.out_h - static_cast<int64_t>(1LL))) / span), static_cast<int64_t>(0LL), (inp.out_h - static_cast<int64_t>(1LL)));
                    ptr_moved = true;
                  }
                }
              }
            }
          }
          ei += static_cast<int64_t>(1LL);
        }
        if (ptr_moved) {
          input_backend___inp_update_pointer_pos(inp, srv);
        }
      }
    }
    di += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(332);
  {
    ben::ffi_free(ev_buf);
  }
}

void input_backend__input_shutdown(InputBackend& inp) {
  BEN_TRACE_FN("input_backend__input_shutdown", "src/input_backend.ben", 335);
  BEN_TRACE_LINE(336);
  if ((inp.fn_close != static_cast<int64_t>(0LL))) {
    { auto __ben_iter = inp.devices;
    for (const auto& d : __ben_iter) {
      if ((d.fd >= static_cast<int64_t>(0LL))) {
        {
          (void)(ben::ffi_call1(inp.fn_close, d.fd));
        }
      }
    } }
  }
  BEN_TRACE_LINE(341);
  inp.devices = {};
  BEN_TRACE_LINE(342);
  inp.active = false;
}

