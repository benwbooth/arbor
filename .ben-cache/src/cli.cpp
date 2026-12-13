#include "ben_common.hpp"

CliAction cli___exit_act(int64_t code) {
  BEN_TRACE_FN("cli___exit_act", "src/cli.ben", 21);
  BEN_TRACE_LINE(22);
  return CliAction{true, code, ben::String(""), false, false, {}, {}, {}, {}, ben::String(""), {}};
}

ben::String cli__cli_version_str() {
  BEN_TRACE_FN("cli__cli_version_str", "src/cli.ben", 24);
  BEN_TRACE_LINE(25);
  return ben::String("arbor 26.04 (arbor-ben)");
}

ben::String cli__cli_help_text() {
  BEN_TRACE_FN("cli__cli_help_text", "src/cli.ben", 27);
  BEN_TRACE_LINE(28);
  return ben::String("A Wayland compositor with a docking layout under a zoomable camera\n\nUsage: arbor [OPTIONS] [-- <COMMAND>...]\n       arbor <SUBCOMMAND>\n\nSubcommands:\n  msg          Communicate with the running arbor instance\n  validate     Validate the config file\n  panic        Cause a panic to check if the backtraces are good\n  completions  Generate shell completions\n  help         Print this message or the help of the given subcommand(s)\n\nArguments:\n  [COMMAND]...  Command to run upon compositor startup\n\nOptions:\n  -c, --config <CONFIG>  Path to config file (default: `$XDG_CONFIG_HOME/arbor/config.kdl`)\n      --session          Import environment globally to systemd and D-Bus, run D-Bus services\n      --supervise        Run under a supervisor keeping Wayland, IPC and X11 sockets\n  -h, --help             Print help\n  -V, --version          Print version");
}

ben::String cli__cli_msg_help_text() {
  BEN_TRACE_FN("cli__cli_msg_help_text", "src/cli.ben", 30);
  BEN_TRACE_LINE(31);
  return ben::String("Communicate with the running arbor instance\n\nUsage: arbor msg [OPTIONS] <COMMAND>\n\nCommands:\n  outputs              List connected outputs\n  workspaces           List workspaces\n  windows              List open windows\n  layers               List open layer-shell surfaces\n  keyboard-layouts     Get the configured keyboard layouts\n  focused-output       Print information about the focused output\n  focused-window       Print information about the focused window\n  pick-window          Pick a window with the mouse\n  pick-color           Pick a color from the screen\n  action               Perform an action\n  output               Change output configuration temporarily\n  create-output        Add a virtual output\n  remove-output        Remove a headless output\n  event-stream         Continuously receive events\n  version              Print running arbor version\n  request-error        Request an error from the running instance\n  overview-state       Print the overview state\n  docking              Print the docking state of the focused workspace\n  casts                List screencasts\n  session              Save, restore or clear saved session\n  glass                Set liquid glass shapes under a layer-shell surface\n  global-shortcuts     List registered global shortcuts\n\nOptions:\n  -j, --json  Format output as JSON\n  -h, --help  Print help");
}

ben::String cli__cli_completions_script(const ben::String& shell) {
  BEN_TRACE_FN("cli__cli_completions_script", "src/cli.ben", 33);
  BEN_TRACE_LINE(34);
  auto s = shell.to_lower();
  BEN_TRACE_LINE(35);
  if ((s == ben::String("bash"))) {
    return ben::String("_arbor() {\n    local i cur prev opts cmd\n    COMPREPLY=()\n    cur=\"${COMP_WORDS[COMP_CWORD]}\"\n    prev=\"${COMP_WORDS[COMP_CWORD-1]}\"\n    cmd=\"\"\n    for i in \"${COMP_WORDS[@]:1:COMP_CWORD-1}\"; do\n        case \"$i\" in\n            msg|validate|panic|completions|help) cmd=\"$i\"; break ;;\n        esac\n    done\n    case \"$cmd\" in\n        \"\")\n            opts=\"-c --config --session --supervise -h --help -V --version msg validate panic completions help\"\n            COMPREPLY=( $(compgen -W \"${opts}\" -- \"${cur}\") )\n            return 0\n            ;;\n        msg)\n            opts=\"-j --json -h --help outputs workspaces windows layers keyboard-layouts focused-output focused-window pick-window pick-color action output create-output remove-output event-stream version request-error overview-state docking casts session glass global-shortcuts\"\n            COMPREPLY=( $(compgen -W \"${opts}\" -- \"${cur}\") )\n            return 0\n            ;;\n        completions)\n            COMPREPLY=( $(compgen -W \"bash elvish fish powershell zsh nushell\" -- \"${cur}\") )\n            return 0\n            ;;\n    esac\n}\ncomplete -F _arbor -o bashdefault -o default arbor");
  } else {
    if ((s == ben::String("zsh"))) {
      return ben::String("#compdef arbor\n_arbor() {\n  local -a cmds\n  cmds=(\n    'msg:Communicate with the running arbor instance'\n    'validate:Validate the config file'\n    'panic:Cause a panic to check backtraces'\n    'completions:Generate shell completions'\n    'help:Print help'\n  )\n  _describe 'subcommand' cmds\n}\ncompdef _arbor arbor");
    } else {
      if ((s == ben::String("fish"))) {
        return ben::String("complete -c arbor -n '__fish_use_subcommand' -a 'msg' -d 'Communicate with the running arbor instance'\ncomplete -c arbor -n '__fish_use_subcommand' -a 'validate' -d 'Validate the config file'\ncomplete -c arbor -n '__fish_use_subcommand' -a 'panic' -d 'Cause a panic'\ncomplete -c arbor -n '__fish_use_subcommand' -a 'completions' -d 'Generate shell completions'");
      } else {
        if ((s == ben::String("elvish"))) {
          return ben::String("edit:completion:arg-completer[arbor] = {|@words| put msg validate panic completions help }");
        } else {
          if ((s == ben::String("powershell"))) {
            return ben::String("Register-ArgumentCompleter -Native -CommandName 'arbor' -ScriptBlock { 'msg','validate','panic','completions','help' }");
          } else {
            if ((s == ben::String("nushell"))) {
              return ben::String("export extern arbor [ --config(-c): path --session --supervise --help(-h) --version(-V) ]");
            }
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(47);
  return ben::String("");
}

int64_t cli___run_validate(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli___run_validate", "src/cli.ben", 49);
  BEN_TRACE_LINE(50);
  auto cfg_opt = ben::String("");
  BEN_TRACE_LINE(51);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(52);
  while ((i < __ben_field_or_len(args))) {
    auto a = args[i];
    if (((a == ben::String("-h")) || (a == ben::String("--help")))) {
      ben::print(ben::String("Validate the config file\n\nUsage: arbor validate [OPTIONS]\n\nOptions:\n  -c, --config <CONFIG>  Path to config file\n  -h, --help             Print help"));
      return static_cast<int64_t>(0LL);
    } else {
      if ((((a == ben::String("-c")) || (a == ben::String("--config"))) && ((i + static_cast<int64_t>(1LL)) < __ben_field_or_len(args)))) {
        cfg_opt = args[(i + static_cast<int64_t>(1LL))];
        i += static_cast<int64_t>(2LL);
        continue;
      } else {
        if (ben::str_starts_with(a, ben::String("--config="))) {
          cfg_opt = ben::ben_slice(a, static_cast<int64_t>(9LL), static_cast<int64_t>(a.size()));
        } else {
          ben::print((ben::String("error: unexpected argument '") + ben::to_str(a) + ben::String("' in 'arbor validate'")));
          return static_cast<int64_t>(2LL);
        }
      }
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(68);
  auto res = config__arbor_load_active_config(cfg_opt);
  BEN_TRACE_LINE(69);
  if (res.ok) {
    ben::print((ben::String("INFO arbor: config is valid (") + ben::to_str(res.config.source_path) + ben::String(", ") + ben::to_str(__ben_field_or_len(res.config.top_nodes)) + ben::String(" sections)")));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(72);
  ben::print((ben::String("ERROR arbor: invalid config: ") + ben::to_str(ben::RsValue::field_or_error(res))));
  BEN_TRACE_LINE(73);
  return static_cast<int64_t>(1LL);
}

int64_t cli___run_msg(const ben::Array<ben::String>& args) {
  BEN_TRACE_FN("cli___run_msg", "src/cli.ben", 75);
  BEN_TRACE_LINE(76);
  auto json_mode = false;
  BEN_TRACE_LINE(77);
  ben::Array<ben::String> pos;
  BEN_TRACE_LINE(78);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(79);
  while ((i < __ben_field_or_len(args))) {
    auto a = args[i];
    if (((a == ben::String("-h")) || (a == ben::String("--help")))) {
      ben::print(cli__cli_msg_help_text());
      return static_cast<int64_t>(0LL);
    } else {
      if (((a == ben::String("-j")) || (a == ben::String("--json")))) {
        json_mode = true;
      } else {
        pos.push_back(a);
      }
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(90);
  if ((__ben_field_or_len(pos) == static_cast<int64_t>(0LL))) {
    ben::print(cli__cli_msg_help_text());
    return static_cast<int64_t>(2LL);
  }
  BEN_TRACE_LINE(94);
  auto cmd = ben::get_idx<0>(pos);
  BEN_TRACE_LINE(95);
  auto arg1 = ben::String("");
  BEN_TRACE_LINE(96);
  auto arg2 = ben::String("");
  BEN_TRACE_LINE(97);
  if ((__ben_field_or_len(pos) >= static_cast<int64_t>(2LL))) {
    arg1 = ben::get_idx<1>(pos);
  }
  BEN_TRACE_LINE(99);
  if ((__ben_field_or_len(pos) >= static_cast<int64_t>(3LL))) {
    arg2 = ben::get_idx<2>(pos);
  }
  BEN_TRACE_LINE(102);
  auto req = ipc__ipc_build_request(cmd, arg1, arg2);
  BEN_TRACE_LINE(103);
  auto sock = ipc__ipc_socket_path();
  BEN_TRACE_LINE(104);
  auto reply = ipc__ipc_send_request(sock, req);
  BEN_TRACE_LINE(105);
  if (reply.ok) {
    if (json_mode) {
      ben::print(reply.raw);
    } else {
      ben::print(reply.raw);
    }
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(111);
  ben::print((ben::String("error: ") + ben::to_str(ben::RsValue::field_or_error(reply))));
  BEN_TRACE_LINE(112);
  return static_cast<int64_t>(1LL);
}

CliAction cli__cli_dispatch(const ben::Array<ben::String>& raw_args) {
  BEN_TRACE_FN("cli__cli_dispatch", "src/cli.ben", 114);
  BEN_TRACE_LINE(115);
  ben::Array<ben::String> args;
  BEN_TRACE_LINE(116);
  int64_t ai = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(117);
  while ((ai < __ben_field_or_len(raw_args))) {
    args.push_back(raw_args[ai]);
    ai += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(121);
  auto cfg_opt = ben::String("");
  BEN_TRACE_LINE(122);
  auto session_mode = false;
  BEN_TRACE_LINE(123);
  auto supervise_mode = false;
  BEN_TRACE_LINE(124);
  auto headless_mode = false;
  BEN_TRACE_LINE(125);
  auto drm_mode = false;
  BEN_TRACE_LINE(126);
  auto shell_ui_mode = false;
  BEN_TRACE_LINE(127);
  auto shot_path = ben::String("");
  BEN_TRACE_LINE(128);
  auto init_overlay = ben::String("");
  BEN_TRACE_LINE(129);
  ben::Array<ben::String> startup_cmd;
  BEN_TRACE_LINE(131);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(132);
  while ((i < __ben_field_or_len(args))) {
    auto a = args[i];
    if (((a == ben::String("-h")) || (a == ben::String("--help")))) {
      ben::print(cli__cli_help_text());
      return CliAction{true, static_cast<int64_t>(0LL), ben::String(""), false, false, {}, {}, {}, {}, ben::String(""), {}};
    } else {
      if (((a == ben::String("-V")) || (a == ben::String("--version")))) {
        ben::print(cli__cli_version_str());
        return CliAction{true, static_cast<int64_t>(0LL), ben::String(""), false, false, {}, {}, {}, {}, ben::String(""), {}};
      } else {
        if ((a == ben::String("help"))) {
          if ((((i + static_cast<int64_t>(1LL)) < __ben_field_or_len(args)) && (args[(i + static_cast<int64_t>(1LL))] == ben::String("msg")))) {
            ben::print(cli__cli_msg_help_text());
          } else {
            ben::print(cli__cli_help_text());
          }
          return CliAction{true, static_cast<int64_t>(0LL), ben::String(""), false, false, {}, {}, {}, {}, ben::String(""), {}};
        } else {
          if ((a == ben::String("validate"))) {
            ben::Array<ben::String> rest;
            auto k = (i + static_cast<int64_t>(1LL));
            while ((k < __ben_field_or_len(args))) {
              rest.push_back(args[k]);
              k += static_cast<int64_t>(1LL);
            }
            auto rc = cli___run_validate(rest);
            return CliAction{true, rc, ben::String(""), false, false, {}, {}, {}, {}, ben::String(""), {}};
          } else {
            if ((a == ben::String("msg"))) {
              ben::Array<ben::String> rest;
              auto k = (i + static_cast<int64_t>(1LL));
              while ((k < __ben_field_or_len(args))) {
                rest.push_back(args[k]);
                k += static_cast<int64_t>(1LL);
              }
              auto rc = cli___run_msg(rest);
              return CliAction{true, rc, ben::String(""), false, false, {}, {}, {}, {}, ben::String(""), {}};
            } else {
              if ((a == ben::String("completions"))) {
                if (((i + static_cast<int64_t>(1LL)) >= __ben_field_or_len(args))) {
                  ben::print(ben::String("error: missing shell argument (bash, elvish, fish, powershell, zsh, nushell)"));
                  return CliAction{true, static_cast<int64_t>(2LL), ben::String(""), false, false, {}, {}, {}, {}, ben::String(""), {}};
                }
                auto sc = cli__cli_completions_script(args[(i + static_cast<int64_t>(1LL))]);
                if (sc.empty()) {
                  ben::print((ben::String("error: unsupported shell '") + ben::to_str(args[(i + static_cast<int64_t>(1LL))]) + ben::String("'")));
                  return CliAction{true, static_cast<int64_t>(2LL), ben::String(""), false, false, {}, {}, {}, {}, ben::String(""), {}};
                }
                ben::print(sc);
                return CliAction{true, static_cast<int64_t>(0LL), ben::String(""), false, false, {}, {}, {}, {}, ben::String(""), {}};
              } else {
                if ((a == ben::String("panic"))) {
                  ben::print(ben::String("thread 'main' panicked at src/main.ben: explicit panic via 'arbor panic'"));
                  return CliAction{true, static_cast<int64_t>(101LL), ben::String(""), false, false, {}, {}, {}, {}, ben::String(""), {}};
                } else {
                  if ((((a == ben::String("-c")) || (a == ben::String("--config"))) && ((i + static_cast<int64_t>(1LL)) < __ben_field_or_len(args)))) {
                    cfg_opt = args[(i + static_cast<int64_t>(1LL))];
                    i += static_cast<int64_t>(2LL);
                    continue;
                  } else {
                    if (ben::str_starts_with(a, ben::String("--config="))) {
                      cfg_opt = ben::ben_slice(a, static_cast<int64_t>(9LL), static_cast<int64_t>(a.size()));
                    } else {
                      if ((a == ben::String("--session"))) {
                        session_mode = true;
                      } else {
                        if ((a == ben::String("--supervise"))) {
                          supervise_mode = true;
                        } else {
                          if ((a == ben::String("--headless"))) {
                            headless_mode = true;
                          } else {
                            if ((a == ben::String("--drm"))) {
                              drm_mode = true;
                            } else {
                              if ((a == ben::String("--shell-ui"))) {
                                shell_ui_mode = true;
                              } else {
                                if (((a == ben::String("--screenshot")) && ((i + static_cast<int64_t>(1LL)) < __ben_field_or_len(args)))) {
                                  shot_path = args[(i + static_cast<int64_t>(1LL))];
                                  i += static_cast<int64_t>(2LL);
                                  continue;
                                } else {
                                  if (((a == ben::String("--overlay")) && ((i + static_cast<int64_t>(1LL)) < __ben_field_or_len(args)))) {
                                    init_overlay = args[(i + static_cast<int64_t>(1LL))];
                                    i += static_cast<int64_t>(2LL);
                                    continue;
                                  } else {
                                    if ((a == ben::String("--"))) {
                                      auto k = (i + static_cast<int64_t>(1LL));
                                      while ((k < __ben_field_or_len(args))) {
                                        startup_cmd.push_back(args[k]);
                                        k += static_cast<int64_t>(1LL);
                                      }
                                      break;
                                    } else {
                                      if (ben::str_starts_with(a, ben::String("-"))) {
                                        ben::print((ben::String("error: unexpected argument '") + ben::to_str(a) + ben::String("'\n\n") + ben::to_str(cli__cli_help_text())));
                                        return CliAction{true, static_cast<int64_t>(2LL), ben::String(""), false, false, {}, {}, {}, {}, ben::String(""), {}};
                                      } else {
                                        ben::print((ben::String("error: unknown subcommand '") + ben::to_str(a) + ben::String("'\n\n") + ben::to_str(cli__cli_help_text())));
                                        return CliAction{true, static_cast<int64_t>(2LL), ben::String(""), false, false, {}, {}, {}, {}, ben::String(""), {}};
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
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(213);
  if ((supervise_mode || session_mode)) {
    if ((!cfg_opt.empty())) {
      auto chk = config__Config_load(cfg_opt);
      if ((!chk.ok)) {
        ben::print((ben::String("ERROR arbor::supervisor: ") + ben::to_str(ben::RsValue::field_or_error(chk))));
        return CliAction{true, static_cast<int64_t>(1LL), cfg_opt, session_mode, supervise_mode, {}, {}, {}, startup_cmd, shot_path, {}};
      }
    }
    auto disp = env__get_env_or(ben::String("DISPLAY"), ben::String(""));
    auto wdisp = env__get_env_or(ben::String("WAYLAND_DISPLAY"), ben::String(""));
    auto bshot = env__get_env_or(ben::String("BENUI_SCREENSHOT"), ben::String(""));
    if (((disp.empty() && wdisp.empty()) && bshot.empty())) {
      ben::print(ben::String("ERROR arbor::supervisor: no Wayland/X11 display or TTY seat available for --supervise/--session"));
      return CliAction{true, static_cast<int64_t>(1LL), cfg_opt, session_mode, supervise_mode, {}, {}, {}, startup_cmd, shot_path, {}};
    }
  }
  BEN_TRACE_LINE(226);
  return CliAction{false, static_cast<int64_t>(0LL), ben::move(cfg_opt), session_mode, supervise_mode, headless_mode, drm_mode, shell_ui_mode, ben::move(startup_cmd), ben::move(shot_path), ben::move(init_overlay)};
}

