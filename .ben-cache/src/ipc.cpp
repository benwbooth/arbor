#include "ben_common.hpp"

ben::String ipc__ipc_socket_path() {
  BEN_TRACE_FN("ipc__ipc_socket_path", "src/ipc.ben", 15);
  BEN_TRACE_LINE(16);
  auto p = env__get_env_or(ben::String("ARBOR_SOCKET"), ben::String(""));
  BEN_TRACE_LINE(17);
  if ((!p.empty())) {
    return p;
  }
  BEN_TRACE_LINE(19);
  return env__get_env_or(ben::String("NIRI_SOCKET"), ben::String(""));
}

ben::String ipc__ipc_build_request(const ben::String& cmd, const ben::String& arg1, const ben::String& arg2) {
  BEN_TRACE_FN("ipc__ipc_build_request", "src/ipc.ben", 21);
  BEN_TRACE_LINE(22);
  auto c = cmd.to_lower();
  BEN_TRACE_LINE(23);
  if ((c == ben::String("outputs"))) {
    return ben::String("\"Outputs\"");
  } else {
    if ((c == ben::String("workspaces"))) {
      return ben::String("\"Workspaces\"");
    } else {
      if ((c == ben::String("windows"))) {
        return ben::String("\"Windows\"");
      } else {
        if ((c == ben::String("layers"))) {
          return ben::String("\"Layers\"");
        } else {
          if (((c == ben::String("keyboard-layouts")) || (c == ben::String("keyboardlayouts")))) {
            return ben::String("\"KeyboardLayouts\"");
          } else {
            if (((c == ben::String("focused-output")) || (c == ben::String("focusedoutput")))) {
              return ben::String("\"FocusedOutput\"");
            } else {
              if (((c == ben::String("focused-window")) || (c == ben::String("focusedwindow")))) {
                return ben::String("\"FocusedWindow\"");
              } else {
                if (((c == ben::String("pick-window")) || (c == ben::String("pickwindow")))) {
                  return ben::String("\"PickWindow\"");
                } else {
                  if (((c == ben::String("pick-color")) || (c == ben::String("pickcolor")))) {
                    return ben::String("\"PickColor\"");
                  } else {
                    if (((c == ben::String("event-stream")) || (c == ben::String("eventstream")))) {
                      return ben::String("\"EventStream\"");
                    } else {
                      if ((c == ben::String("version"))) {
                        return ben::String("\"Version\"");
                      } else {
                        if (((c == ben::String("request-error")) || (c == ben::String("returnerror")))) {
                          return ben::String("\"ReturnError\"");
                        } else {
                          if (((c == ben::String("overview-state")) || (c == ben::String("overviewstate")))) {
                            return ben::String("\"OverviewState\"");
                          } else {
                            if ((c == ben::String("docking"))) {
                              return ben::String("\"Docking\"");
                            } else {
                              if ((c == ben::String("casts"))) {
                                return ben::String("\"Casts\"");
                              } else {
                                if (((c == ben::String("global-shortcuts")) || (c == ben::String("globalshortcuts")))) {
                                  return ben::String("\"GlobalShortcuts\"");
                                } else {
                                  if ((c == ben::String("action"))) {
                                    return (ben::String("{\"Action\":{\"") + ben::to_str(arg1) + ben::String("\":{}}}"));
                                  } else {
                                    if ((c == ben::String("create-output"))) {
                                      return (ben::String("{\"CreateOutput\":{\"name\":") + ben::to_str(json__quote(arg1)) + ben::String(",\"width\":1920,\"height\":1080}}"));
                                    } else {
                                      if ((c == ben::String("remove-output"))) {
                                        return (ben::String("{\"RemoveOutput\":{\"name\":") + ben::to_str(json__quote(arg1)) + ben::String("}}"));
                                      } else {
                                        if ((c == ben::String("glass"))) {
                                          return (ben::String("{\"SetGlass\":{\"namespace\":") + ben::to_str(json__quote(arg1)) + ben::String(",\"key\":") + ben::to_str(json__quote(arg2)) + ben::String("}}"));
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
                }
              }
            }
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(63);
  return (ben::String("\"") + ben::to_str(cmd) + ben::String("\""));
}

IpcReply ipc__ipc_send_request(const ben::String& sock_path, const ben::String& req_json) {
  BEN_TRACE_FN("ipc__ipc_send_request", "src/ipc.ben", 65);
  BEN_TRACE_LINE(66);
  if (sock_path.empty()) {
    return IpcReply{false, ben::String(""), ben::String("ARBOR_SOCKET / NIRI_SOCKET is not set; no running compositor socket found")};
  }
  BEN_TRACE_LINE(68);
  auto fd = net__unix_connect(sock_path, static_cast<int64_t>(2000LL));
  BEN_TRACE_LINE(69);
  if ((fd < static_cast<int64_t>(0LL))) {
    return IpcReply{false, ben::String(""), (ben::String("failed to connect to compositor socket '") + ben::to_str(sock_path) + ben::String("'"))};
  }
  BEN_TRACE_LINE(71);
  auto w = net__unix_write(fd, (ben::to_str(req_json) + ben::String("\n")));
  BEN_TRACE_LINE(72);
  if ((w <= static_cast<int64_t>(0LL))) {
    net__unix_close(fd);
    return IpcReply{false, ben::String(""), (ben::String("failed to write IPC request to '") + ben::to_str(sock_path) + ben::String("'"))};
  }
  BEN_TRACE_LINE(75);
  auto resp = net__unix_read_n(fd, static_cast<int64_t>(65536LL));
  BEN_TRACE_LINE(76);
  net__unix_close(fd);
  BEN_TRACE_LINE(77);
  if (resp.trim().empty()) {
    return IpcReply{false, ben::String(""), (ben::String("empty IPC reply from '") + ben::to_str(sock_path) + ben::String("'"))};
  }
  BEN_TRACE_LINE(79);
  return IpcReply{true, resp.trim(), ben::String("")};
}

ben::String ipc__ipc_format_local_state(const ben::String& cmd, const ArborConfig& cfg, const ben::Array<WorkspaceState>& workspaces, const ben::Array<WindowTile>& tiles, int64_t active_ws_idx, bool overview_open) {
  BEN_TRACE_FN("ipc__ipc_format_local_state", "src/ipc.ben", 81);
  BEN_TRACE_LINE(82);
  if ((cmd == ben::String("version"))) {
    return ben::String("{\"Ok\":{\"Version\":\"26.04 (arbor-ben)\"}}");
  } else {
    if ((cmd == ben::String("outputs"))) {
      ben::Array<ben::String> arr;
      { auto __ben_iter = cfg.outputs;
      for (const auto& o : __ben_iter) {
        arr.push_back(json__obj(ben::make_arr_or_tup(json__kv(ben::String("name"), o.name), json__kv(ben::String("mode"), o.mode), json__kv(ben::String("scale"), o.scale), json__kv_bool(ben::String("enabled"), o.enabled))));
      } }
      return (ben::String("{\"Ok\":{\"Outputs\":") + ben::to_str(json__arr(arr)) + ben::String("}}"));
    } else {
      if ((cmd == ben::String("workspaces"))) {
        ben::Array<ben::String> arr;
        int64_t idx = static_cast<int64_t>(0LL);
        { auto __ben_iter = workspaces;
        for (const auto& ws : __ben_iter) {
          arr.push_back(json__obj(ben::make_arr_or_tup(json__kv_int(ben::String("id"), ws.id), json__kv(ben::String("name"), ws.name), json__kv(ben::String("output"), ws.output_name), json__kv_bool(ben::String("is_active"), (idx == active_ws_idx)), json__kv(ben::String("camera_mode"), ws.camera.mode), json__kv_int(ben::String("zoom_pct"), ws.camera.zoom_pct))));
          idx += static_cast<int64_t>(1LL);
        } }
        return (ben::String("{\"Ok\":{\"Workspaces\":") + ben::to_str(json__arr(arr)) + ben::String("}}"));
      } else {
        if ((cmd == ben::String("windows"))) {
          ben::Array<ben::String> arr;
          { auto __ben_iter = tiles;
          for (const auto& wt : __ben_iter) {
            arr.push_back(json__obj(ben::make_arr_or_tup(json__kv_int(ben::String("id"), wt.id), json__kv(ben::String("app_id"), wt.app_id), json__kv(ben::String("title"), wt.title), json__kv_int(ben::String("workspace_id"), wt.workspace_id), json__kv_bool(ben::String("is_floating"), wt.floating), json__kv_bool(ben::String("has_glass"), wt.has_glass))));
          } }
          return (ben::String("{\"Ok\":{\"Windows\":") + ben::to_str(json__arr(arr)) + ben::String("}}"));
        } else {
          if ((cmd == ben::String("overview-state"))) {
            return (ben::String("{\"Ok\":{\"OverviewState\":{\"is_open\":") + ben::to_str(overview_open) + ben::String("}}}"));
          } else {
            if ((cmd == ben::String("docking"))) {
              auto ws = workspaces[active_ws_idx];
              return (ben::String("{\"Ok\":{\"Docking\":{\"enabled\":") + ben::to_str(cfg.docking_enabled) + ben::String(",\"camera_mode\":") + ben::to_str(json__quote(ws.camera.mode)) + ben::String(",\"zoom_pct\":") + ben::to_str(ws.camera.zoom_pct) + ben::String(",\"focused_tile\":") + ben::to_str(ws.dock_tree.focused_tile_id) + ben::String("}}}"));
            }
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(125);
  return ben::String("{\"Ok\":\"Handled\"}");
}

