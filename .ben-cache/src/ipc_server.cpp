#include "ben_common.hpp"

int64_t ipc_server___ipc_i32_sext(int64_t v) {
  BEN_TRACE_FN("ipc_server___ipc_i32_sext", "src/ipc_server.ben", 18);
  BEN_TRACE_LINE(19);
  auto u = (v & static_cast<int64_t>(4294967295LL));
  BEN_TRACE_LINE(20);
  if ((u >= static_cast<int64_t>(2147483648LL))) {
    return (u - static_cast<int64_t>(4294967296LL));
  }
  BEN_TRACE_LINE(22);
  return u;
}

IpcServerState ipc_server__ipc_server_start(const WlLibc& libc, const ben::String& display_name) {
  BEN_TRACE_FN("ipc_server__ipc_server_start", "src/ipc_server.ben", 24);
  BEN_TRACE_LINE(25);
  auto sp = env__get_env_or(ben::String("ARBOR_SOCKET"), ben::String(""));
  BEN_TRACE_LINE(26);
  if (sp.empty()) {
    auto rt = env__get_env_or(ben::String("XDG_RUNTIME_DIR"), ben::String("/tmp"));
    sp = (ben::to_str(rt) + ben::String("/arbor.") + ben::to_str(display_name) + ben::String(".sock"));
    env__set_env(ben::String("ARBOR_SOCKET"), sp);
  }
  BEN_TRACE_LINE(30);
  env__set_env(ben::String("NIRI_SOCKET"), sp);
  BEN_TRACE_LINE(31);
  auto lfd = wl_server__wl_unix_listen(libc, sp);
  BEN_TRACE_LINE(32);
  return IpcServerState{ben::move(lfd), ben::move(sp), glass__glass_registry_new()};
}

ben::String ipc_server___json_str_or_null(const ben::String& s) {
  BEN_TRACE_FN("ipc_server___json_str_or_null", "src/ipc_server.ben", 38);
  BEN_TRACE_LINE(39);
  if (s.empty()) {
    return ben::String("null");
  }
  BEN_TRACE_LINE(41);
  return json__quote(s);
}

ben::String ipc_server___format_window_json(const WlSurface& sf, int64_t ws_id, bool is_focused, bool is_floating) {
  BEN_TRACE_FN("ipc_server___format_window_json", "src/ipc_server.ben", 43);
  BEN_TRACE_LINE(44);
  auto title_v = ipc_server___json_str_or_null(sf.title);
  BEN_TRACE_LINE(45);
  auto app_v = ipc_server___json_str_or_null(sf.app_id);
  BEN_TRACE_LINE(46);
  auto layout_obj = json__obj(ben::make_arr_or_tup((ben::String("\"window_size\":[") + ben::to_str(sf.layout_w) + ben::String(",") + ben::to_str(sf.layout_h) + ben::String("]")), (ben::String("\"tile_size\":[") + ben::to_str(sf.layout_w) + ben::String(",") + ben::to_str(sf.layout_h) + ben::String("]")), (ben::String("\"tile_pos_in_workspace_view\":[") + ben::to_str(sf.layout_x) + ben::String(",") + ben::to_str(sf.layout_y) + ben::String("]"))));
  BEN_TRACE_LINE(51);
  return json__obj(ben::make_arr_or_tup(json__kv_int(ben::String("id"), sf.global_id), (ben::String("\"title\":") + ben::to_str(title_v)), (ben::String("\"app_id\":") + ben::to_str(app_v)), ben::String("\"pid\":null"), json__kv_int(ben::String("workspace_id"), ws_id), json__kv_bool(ben::String("is_focused"), is_focused), json__kv_bool(ben::String("is_floating"), is_floating), json__kv_bool(ben::String("is_minimized"), sf.minimized), json__kv_bool(ben::String("is_urgent"), false), (ben::String("\"layout\":") + ben::to_str(layout_obj))));
}

ben::String ipc_server___format_windows_reply(const WlServer& srv, int64_t active_ws_id) {
  BEN_TRACE_FN("ipc_server___format_windows_reply", "src/ipc_server.ben", 64);
  BEN_TRACE_LINE(65);
  ben::Array<ben::String> items;
  BEN_TRACE_LINE(66);
  { auto __ben_iter = srv.surfaces;
  for (const auto& sf : __ben_iter) {
    if ((((!sf.closed) && (sf.role == ben::String("xdg_toplevel"))) && (sf.mapped || sf.configured_sent))) {
      auto is_foc = (srv.focused_surface_gid == sf.global_id);
      items.push_back(ipc_server___format_window_json(sf, active_ws_id, is_foc, false));
    }
  } }
  BEN_TRACE_LINE(70);
  return (ben::String("{\"Ok\":{\"Windows\":") + ben::to_str(json__arr(items)) + ben::String("}}"));
}

ben::String ipc_server___format_focused_window_reply(const WlServer& srv, int64_t active_ws_id) {
  BEN_TRACE_FN("ipc_server___format_focused_window_reply", "src/ipc_server.ben", 72);
  BEN_TRACE_LINE(73);
  if ((srv.focused_surface_gid > static_cast<int64_t>(0LL))) {
    auto si = wl_server__wl_find_surface_by_gid(srv, srv.focused_surface_gid);
    if ((si >= static_cast<int64_t>(0LL))) {
      auto sf = srv.surfaces[si];
      if (((!sf.closed) && (sf.role == ben::String("xdg_toplevel")))) {
        return (ben::String("{\"Ok\":{\"FocusedWindow\":") + ben::to_str(ipc_server___format_window_json(sf, active_ws_id, true, false)) + ben::String("}}"));
      }
    }
  }
  BEN_TRACE_LINE(79);
  return ben::String("{\"Ok\":{\"FocusedWindow\":null}}");
}

ben::String ipc_server___format_workspaces_reply(const WlServer& srv, const ben::Array<WorkspaceState>& workspaces, int64_t active_ws_idx) {
  BEN_TRACE_FN("ipc_server___format_workspaces_reply", "src/ipc_server.ben", 81);
  BEN_TRACE_LINE(82);
  ben::Array<ben::String> items;
  BEN_TRACE_LINE(83);
  int64_t idx = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(84);
  while ((idx < __ben_field_or_len(workspaces))) {
    auto ws = workspaces[idx];
    auto is_act = (idx == active_ws_idx);
    auto active_win = ben::String("null");
    if ((is_act && (srv.focused_surface_gid > static_cast<int64_t>(0LL)))) {
      active_win = ben::to_str(srv.focused_surface_gid);
    }
    items.push_back(json__obj(ben::make_arr_or_tup(json__kv_int(ben::String("id"), ws.id), json__kv_int(ben::String("idx"), (idx + static_cast<int64_t>(1LL))), (ben::String("\"name\":") + ben::to_str(ipc_server___json_str_or_null(ws.name))), (ben::String("\"output\":") + ben::to_str(ipc_server___json_str_or_null(ws.output_name))), json__kv_bool(ben::String("is_urgent"), false), json__kv_bool(ben::String("is_active"), is_act), json__kv_bool(ben::String("is_focused"), is_act), (ben::String("\"active_window_id\":") + ben::to_str(active_win)))));
    idx += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(101);
  return (ben::String("{\"Ok\":{\"Workspaces\":") + ben::to_str(json__arr(items)) + ben::String("}}"));
}

ben::String ipc_server___format_outputs_reply(const WlServer& srv, const ArborConfig& cfg) {
  BEN_TRACE_FN("ipc_server___format_outputs_reply", "src/ipc_server.ben", 103);
  BEN_TRACE_LINE(104);
  ben::Array<ben::String> items;
  BEN_TRACE_LINE(105);
  auto out_name = ben::String("headless-1");
  BEN_TRACE_LINE(106);
  auto logical_obj = json__obj(ben::make_arr_or_tup(json__kv_int(ben::String("x"), static_cast<int64_t>(0LL)), json__kv_int(ben::String("y"), static_cast<int64_t>(0LL)), json__kv_int(ben::String("width"), srv.output_w), json__kv_int(ben::String("height"), srv.output_h), json__kv_int(ben::String("scale"), static_cast<int64_t>(1LL)), json__kv(ben::String("transform"), ben::String("Normal"))));
  BEN_TRACE_LINE(114);
  auto mode_obj = json__obj(ben::make_arr_or_tup(json__kv_int(ben::String("width"), srv.output_w), json__kv_int(ben::String("height"), srv.output_h), json__kv_int(ben::String("refresh_rate"), static_cast<int64_t>(60000LL)), json__kv_bool(ben::String("is_preferred"), true)));
  BEN_TRACE_LINE(120);
  auto out_obj = json__obj(ben::make_arr_or_tup(json__kv(ben::String("name"), out_name), json__kv(ben::String("make"), ben::String("Arbor")), json__kv(ben::String("model"), ben::String("Arbor-Virtual-1")), (ben::String("\"modes\":[") + ben::to_str(mode_obj) + ben::String("]")), json__kv_int(ben::String("current_mode"), static_cast<int64_t>(0LL)), (ben::String("\"logical\":") + ben::to_str(logical_obj))));
  BEN_TRACE_LINE(128);
  items.push_back((ben::String("\"") + ben::to_str(out_name) + ben::String("\":") + ben::to_str(out_obj)));
  BEN_TRACE_LINE(129);
  return (ben::String("{\"Ok\":{\"Outputs\":{") + ben::to_str(ben::get_idx<0>(items)) + ben::String("}}}"));
}

ben::String ipc_server___format_layers_reply(const WlServer& srv) {
  BEN_TRACE_FN("ipc_server___format_layers_reply", "src/ipc_server.ben", 131);
  BEN_TRACE_LINE(132);
  ben::Array<ben::String> items;
  BEN_TRACE_LINE(133);
  { auto __ben_iter = srv.surfaces;
  for (const auto& sf : __ben_iter) {
    if (((!sf.closed) && (sf.role == ben::String("layer_surface")))) {
      auto lname = ben::String("Top");
      if ((sf.layer == static_cast<int64_t>(0LL))) {
        lname = ben::String("Background");
      } else {
        if ((sf.layer == static_cast<int64_t>(1LL))) {
          lname = ben::String("Bottom");
        } else {
          if ((sf.layer == static_cast<int64_t>(3LL))) {
            lname = ben::String("Overlay");
          }
        }
      }
      items.push_back(json__obj(ben::make_arr_or_tup(json__kv(ben::String("namespace"), sf.namespace_str), json__kv(ben::String("output"), ben::String("headless-1")), json__kv(ben::String("layer"), lname), json__kv_int(ben::String("exclusive_zone"), sf.exclusive_zone), json__kv_int(ben::String("width"), sf.layout_w), json__kv_int(ben::String("height"), sf.layout_h))));
    }
  } }
  BEN_TRACE_LINE(150);
  return (ben::String("{\"Ok\":{\"Layers\":") + ben::to_str(json__arr(items)) + ben::String("}}"));
}

int64_t ipc_server___extract_int_after(const ben::String& text, const ben::String& key) {
  BEN_TRACE_FN("ipc_server___extract_int_after", "src/ipc_server.ben", 152);
  BEN_TRACE_LINE(153);
  auto pos = ben::str_index_of(text, key);
  BEN_TRACE_LINE(154);
  if ((pos < static_cast<int64_t>(0LL))) {
    return (-static_cast<int64_t>(1LL));
  }
  BEN_TRACE_LINE(156);
  auto i = (pos + __ben_field_or_len(key));
  BEN_TRACE_LINE(157);
  while ((i < __ben_field_or_len(text))) {
    auto b = ben::str_byte_at(text, i);
    if (((b >= static_cast<int64_t>(48LL)) && (b <= static_cast<int64_t>(57LL)))) {
      break;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(162);
  if ((i >= __ben_field_or_len(text))) {
    return (-static_cast<int64_t>(1LL));
  }
  BEN_TRACE_LINE(164);
  int64_t val = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(165);
  while ((i < __ben_field_or_len(text))) {
    auto b = ben::str_byte_at(text, i);
    if (((b < static_cast<int64_t>(48LL)) || (b > static_cast<int64_t>(57LL)))) {
      break;
    }
    val = ((val * static_cast<int64_t>(10LL)) + (b - static_cast<int64_t>(48LL)));
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(171);
  return val;
}

ben::String ipc_server__ipc_handle_request(IpcServerState& ipc_st, WlServer& srv, const ArborConfig& cfg, ben::Array<WorkspaceState>& workspaces, int64_t& active_ws_idx, bool& overview_open, bool& should_quit, const ben::String& req_raw) {
  BEN_TRACE_FN("ipc_server__ipc_handle_request", "src/ipc_server.ben", 173);
  BEN_TRACE_LINE(174);
  auto req = req_raw.trim();
  BEN_TRACE_LINE(175);
  auto active_ws_id = workspaces[active_ws_idx].id;
  BEN_TRACE_LINE(177);
  if (((req == ben::String("\"Version\"")) || (req == ben::String("\"version\"")))) {
    return ben::String("{\"Ok\":{\"Version\":\"26.04 (arbor-ben)\"}}");
  } else {
    if (((req == ben::String("\"Workspaces\"")) || (req == ben::String("\"workspaces\"")))) {
      return ipc_server___format_workspaces_reply(srv, workspaces, active_ws_idx);
    } else {
      if (((req == ben::String("\"Windows\"")) || (req == ben::String("\"windows\"")))) {
        return ipc_server___format_windows_reply(srv, active_ws_id);
      } else {
        if (((req == ben::String("\"FocusedWindow\"")) || (req == ben::String("\"focused-window\"")))) {
          return ipc_server___format_focused_window_reply(srv, active_ws_id);
        } else {
          if (((req == ben::String("\"Outputs\"")) || (req == ben::String("\"outputs\"")))) {
            return ipc_server___format_outputs_reply(srv, cfg);
          } else {
            if (((req == ben::String("\"FocusedOutput\"")) || (req == ben::String("\"focused-output\"")))) {
              return ben::String("{\"Ok\":{\"FocusedOutput\":{\"name\":\"headless-1\",\"make\":\"Arbor\",\"model\":\"Arbor-Virtual-1\"}}}");
            } else {
              if (((req == ben::String("\"Layers\"")) || (req == ben::String("\"layers\"")))) {
                return ipc_server___format_layers_reply(srv);
              } else {
                if (((req == ben::String("\"OverviewState\"")) || (req == ben::String("\"overview-state\"")))) {
                  return (ben::String("{\"Ok\":{\"OverviewState\":{\"is_open\":") + ben::to_str(overview_open) + ben::String("}}}"));
                } else {
                  if (((req == ben::String("\"Docking\"")) || (req == ben::String("\"docking\"")))) {
                    auto ws = workspaces[active_ws_idx];
                    return (ben::String("{\"Ok\":{\"Docking\":{\"enabled\":") + ben::to_str(cfg.docking_enabled) + ben::String(",\"camera_mode\":") + ben::to_str(json__quote(ws.camera.mode)) + ben::String(",\"zoom_pct\":") + ben::to_str(ws.camera.zoom_pct) + ben::String(",\"focused_tile\":") + ben::to_str(srv.focused_surface_gid) + ben::String("}}}"));
                  } else {
                    if ((req == ben::String("\"ReturnError\""))) {
                      return ben::String("{\"Err\":\"Requested error from arbor-ben\"}");
                    } else {
                      if (ben::contains_any(req, ben::String("SetGlass"))) {
                        auto tgt = GlassTarget{ben::String("hearth"), ben::String("headless-1"), false, ben::String("default")};
                        glass__glass_registry_set(ipc_st.glass_reg, tgt, srv.output_w, srv.output_h, {});
                        return ben::String("{\"Ok\":\"Handled\"}");
                      } else {
                        if (ben::contains_any(req, ben::String("Action"))) {
                          if ((ben::contains_any(req, ben::String("CloseWindow")) || ben::contains_any(req, ben::String("close-window")))) {
                            auto tid = ipc_server___extract_int_after(req, ben::String("\"id\""));
                            if ((tid <= static_cast<int64_t>(0LL))) {
                              tid = srv.focused_surface_gid;
                            }
                            if ((tid > static_cast<int64_t>(0LL))) {
                              wl_server__wl_close_surface(srv, tid);
                            }
                            return ben::String("{\"Ok\":\"Handled\"}");
                          } else {
                            if ((ben::contains_any(req, ben::String("FocusWindow")) || ben::contains_any(req, ben::String("focus-window")))) {
                              auto tid = ipc_server___extract_int_after(req, ben::String("\"id\""));
                              if ((tid > static_cast<int64_t>(0LL))) {
                                auto si = wl_server__wl_find_surface_by_gid(srv, tid);
                                if ((si >= static_cast<int64_t>(0LL))) {
                                  srv.focused_surface_gid = ben::move(tid);
                                  srv.needs_composite = true;
                                }
                              }
                              return ben::String("{\"Ok\":\"Handled\"}");
                            } else {
                              if ((ben::contains_any(req, ben::String("FocusWorkspaceDown")) || ben::contains_any(req, ben::String("focus-workspace-down")))) {
                                if (((active_ws_idx + static_cast<int64_t>(1LL)) < __ben_field_or_len(workspaces))) {
                                  active_ws_idx += static_cast<int64_t>(1LL);
                                  srv.needs_composite = true;
                                }
                                return ben::String("{\"Ok\":\"Handled\"}");
                              } else {
                                if ((ben::contains_any(req, ben::String("FocusWorkspaceUp")) || ben::contains_any(req, ben::String("focus-workspace-up")))) {
                                  if ((active_ws_idx > static_cast<int64_t>(0LL))) {
                                    active_ws_idx -= static_cast<int64_t>(1LL);
                                    srv.needs_composite = true;
                                  }
                                  return ben::String("{\"Ok\":\"Handled\"}");
                                } else {
                                  if ((ben::contains_any(req, ben::String("FocusWorkspace")) || ben::contains_any(req, ben::String("focus-workspace")))) {
                                    auto widx = ipc_server___extract_int_after(req, ben::String("reference"));
                                    if (((widx >= static_cast<int64_t>(1LL)) && (widx <= __ben_field_or_len(workspaces)))) {
                                      active_ws_idx = (widx - static_cast<int64_t>(1LL));
                                      srv.needs_composite = true;
                                    }
                                    return ben::String("{\"Ok\":\"Handled\"}");
                                  } else {
                                    if ((ben::contains_any(req, ben::String("ToggleOverview")) || ben::contains_any(req, ben::String("toggle-overview")))) {
                                      overview_open = (!overview_open);
                                      srv.needs_composite = true;
                                      return ben::String("{\"Ok\":\"Handled\"}");
                                    } else {
                                      if ((ben::contains_any(req, ben::String("Quit")) || ben::contains_any(req, ben::String("quit")))) {
                                        should_quit = true;
                                        return ben::String("{\"Ok\":\"Handled\"}");
                                      }
                                    }
                                  }
                                }
                              }
                            }
                          }
                          return ben::String("{\"Ok\":\"Handled\"}");
                        }
                      }
                    }
                  }
                }
              }
            }
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(243);
  return ben::String("{\"Err\":\"Unknown IPC request\"}");
}

void ipc_server__ipc_server_dispatch(IpcServerState& ipc_st, WlServer& srv, const ArborConfig& cfg, ben::Array<WorkspaceState>& workspaces, int64_t& active_ws_idx, bool& overview_open, bool& should_quit) {
  BEN_TRACE_FN("ipc_server__ipc_server_dispatch", "src/ipc_server.ben", 246);
  BEN_TRACE_LINE(247);
  if ((ipc_st.listen_fd < static_cast<int64_t>(0LL))) {
    return;
  }
  BEN_TRACE_LINE(249);
  while (true) {
    auto cfd = [&]() { return ipc_server___ipc_i32_sext(ben::ffi_call3(srv.libc.fn_accept, ipc_st.listen_fd, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)));
}();
    if ((cfd < static_cast<int64_t>(0LL))) {
      break;
    }
    auto req_str = ben::String("");
    {
      auto pfd = ben::ffi_alloc(static_cast<int64_t>(8LL));
      ben::ffi_write_i32(pfd, static_cast<int64_t>(0LL), cfd);
      ben::ffi_write_u8(pfd, static_cast<int64_t>(4LL), static_cast<int64_t>(1LL));
      ben::ffi_write_u8(pfd, static_cast<int64_t>(5LL), static_cast<int64_t>(0LL));
      ben::ffi_write_u8(pfd, static_cast<int64_t>(6LL), static_cast<int64_t>(0LL));
      ben::ffi_write_u8(pfd, static_cast<int64_t>(7LL), static_cast<int64_t>(0LL));
      auto pr = ipc_server___ipc_i32_sext(ben::ffi_call3(srv.libc.fn_poll, pfd, static_cast<int64_t>(1LL), static_cast<int64_t>(50LL)));
      ben::ffi_free(pfd);
      if ((pr > static_cast<int64_t>(0LL))) {
        auto buf = ben::ffi_alloc(static_cast<int64_t>(16384LL));
        auto fn_read = ben::ffi_dlsym(ben::ffi_dlopen(ben::String("libc.so.6")), ben::String("read"));
        auto n = ben::ffi_call3(fn_read, cfd, buf, static_cast<int64_t>(16383LL));
        if ((n > static_cast<int64_t>(0LL))) {
          ben::ffi_write_u8(buf, n, static_cast<int64_t>(0LL));
          req_str = ben::ffi_read_cstr(buf);
        }
        ben::ffi_free(buf);
      }
    }
    if ((!req_str.trim().empty())) {
      auto reply = ipc_server__ipc_handle_request(ipc_st, srv, cfg, workspaces, active_ws_idx, overview_open, should_quit, req_str);
      auto out_line = (ben::to_str(reply) + ben::String("\n"));
      {
        (void)(ben::ffi_call4(srv.libc.fn_send, cfd, ben::ffi_cstr(out_line), __ben_field_or_len(out_line), static_cast<int64_t>(16384LL)));
      }
    }
    {
      (void)(ben::ffi_call1(srv.libc.fn_close, cfd));
    }
  }
}

void ipc_server__ipc_server_shutdown(IpcServerState& ipc_st, const WlLibc& libc) {
  BEN_TRACE_FN("ipc_server__ipc_server_shutdown", "src/ipc_server.ben", 281);
  BEN_TRACE_LINE(282);
  if ((ipc_st.listen_fd >= static_cast<int64_t>(0LL))) {
    {
      (void)(ben::ffi_call1(libc.fn_close, ipc_st.listen_fd));
      if ((!ipc_st.socket_path.empty())) {
        (void)(ben::ffi_call1(libc.fn_unlink, ben::ffi_cstr(ipc_st.socket_path)));
      }
    }
    ipc_st.listen_fd = (-static_cast<int64_t>(1LL));
  }
}

