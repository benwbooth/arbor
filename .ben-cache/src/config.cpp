#include "ben_common.hpp"

ben::Array<ArborBind> config__arbor_default_binds() {
  BEN_TRACE_FN("config__arbor_default_binds", "src/config.ben", 71);
  BEN_TRACE_LINE(72);
  return ben::make_arr_or_tup(ArborBind{ben::String("Mod+Shift+Slash"), ben::String("show-hotkey-overlay"), ben::String("Show Important Hotkeys"), false}, ArborBind{ben::String("Mod+T"), ben::String("spawn alacritty"), ben::String("Open a Terminal: alacritty"), false}, ArborBind{ben::String("Mod+D"), ben::String("spawn fuzzel"), ben::String("Run an Application: fuzzel"), false}, ArborBind{ben::String("Mod+O"), ben::String("toggle-overview"), ben::String("Overview: All Windows and Workspaces"), false}, ArborBind{ben::String("Mod+Q"), ben::String("close-window"), ben::String("Close Focused Window"), false}, ArborBind{ben::String("Mod+H / Left"), ben::String("focus-column-left"), ben::String("Focus Tile / Column Left"), false}, ArborBind{ben::String("Mod+L / Right"), ben::String("focus-column-right"), ben::String("Focus Tile / Column Right"), false}, ArborBind{ben::String("Mod+Ctrl+H/L"), ben::String("move-column-left/right"), ben::String("Move Tile in Dock Tree"), false}, ArborBind{ben::String("Mod+R"), ben::String("switch-preset-column-width"), ben::String("Switch Preset Column Widths"), false}, ArborBind{ben::String("Mod+F"), ben::String("maximize-column"), ben::String("Toggle Maximize Tile"), false}, ArborBind{ben::String("Mod+V"), ben::String("toggle-window-floating"), ben::String("Move Window Between Floating and Tiling"), false}, ArborBind{ben::String("Alt+Tab"), ben::String("next-window"), ben::String("MRU Window Switcher (Alt+Tab)"), false}, ArborBind{ben::String("Print"), ben::String("screenshot"), ben::String("Take an Interactive Screenshot"), false}, ArborBind{ben::String("Mod+Shift+E"), ben::String("quit"), ben::String("Exit arbor"), false});
}

ArborConfig config__arbor_default_config() {
  BEN_TRACE_FN("config__arbor_default_config", "src/config.ben", 89);
  BEN_TRACE_LINE(90);
  return ArborConfig{ben::String("built-in default"), true, static_cast<int64_t>(16LL), true, static_cast<int64_t>(4LL), ben::String("#7fc8ff"), false, true, true, true, true, ben::String("follow"), ben::String("~/Pictures/Screenshots/Screenshot from %Y-%m-%d %H-%M-%S.png"), true, false, ArborGlassCfg{true, static_cast<int64_t>(100LL), static_cast<int64_t>(8LL), static_cast<int64_t>(1LL), static_cast<int64_t>(80LL), static_cast<int64_t>(70LL)}, ben::make_arr_or_tup(ArborOutputCfg{ben::String("headless-1"), ben::String("1920x1080@60"), ben::String("1.0"), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), true}, ArborOutputCfg{ben::String("eDP-1"), ben::String("2560x1600@120"), ben::String("2.0"), static_cast<int64_t>(1920LL), static_cast<int64_t>(0LL), true}), config__arbor_default_binds(), [&]() { auto _v0 = ben::String("waybar"); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }(), ben::make_arr_or_tup(ben::String("input"), ben::String("layout"), ben::String("binds"), ben::String("glass"), ben::String("animations"), ben::String("session-restore"))};
}

ben::String config__arbor_default_config_path() {
  BEN_TRACE_FN("config__arbor_default_config_path", "src/config.ben", 123);
  BEN_TRACE_LINE(124);
  auto xdg = env__get_env_or(ben::String("XDG_CONFIG_HOME"), ben::String(""));
  BEN_TRACE_LINE(125);
  if ((!xdg.empty())) {
    return (ben::to_str(xdg) + ben::String("/arbor/config.kdl"));
  }
  BEN_TRACE_LINE(127);
  auto home = env__get_env_or(ben::String("HOME"), ben::String("/tmp"));
  BEN_TRACE_LINE(128);
  return (ben::to_str(home) + ben::String("/.config/arbor/config.kdl"));
}

ben::String config__arbor_resolve_config_path(const ben::String& cli_opt) {
  BEN_TRACE_FN("config__arbor_resolve_config_path", "src/config.ben", 130);
  BEN_TRACE_LINE(131);
  if ((!cli_opt.empty())) {
    return cli_opt;
  }
  BEN_TRACE_LINE(133);
  auto env_cfg = env__get_env_or(ben::String("ARBOR_CONFIG"), ben::String(""));
  BEN_TRACE_LINE(134);
  if ((!env_cfg.empty())) {
    return env_cfg;
  }
  BEN_TRACE_LINE(136);
  return config__arbor_default_config_path();
}

bool config___is_ws(int64_t b) {
  BEN_TRACE_FN("config___is_ws", "src/config.ben", 138);
  BEN_TRACE_LINE(139);
  return ((((b == static_cast<int64_t>(32LL)) || (b == static_cast<int64_t>(9LL))) || (b == static_cast<int64_t>(10LL))) || (b == static_cast<int64_t>(13LL)));
}

bool config___is_ident_char(int64_t b) {
  BEN_TRACE_FN("config___is_ident_char", "src/config.ben", 141);
  BEN_TRACE_LINE(142);
  if (((b >= static_cast<int64_t>(97LL)) && (b <= static_cast<int64_t>(122LL)))) {
    return true;
  }
  BEN_TRACE_LINE(144);
  if (((b >= static_cast<int64_t>(65LL)) && (b <= static_cast<int64_t>(90LL)))) {
    return true;
  }
  BEN_TRACE_LINE(146);
  if (((b >= static_cast<int64_t>(48LL)) && (b <= static_cast<int64_t>(57LL)))) {
    return true;
  }
  BEN_TRACE_LINE(148);
  return (((((((b == static_cast<int64_t>(45LL)) || (b == static_cast<int64_t>(95LL))) || (b == static_cast<int64_t>(46LL))) || (b == static_cast<int64_t>(43LL))) || (b == static_cast<int64_t>(64LL))) || (b == static_cast<int64_t>(58LL))) || (b == static_cast<int64_t>(36LL)));
}

bool config___is_known_top_node(const ben::String& name) {
  BEN_TRACE_FN("config___is_known_top_node", "src/config.ben", 150);
  BEN_TRACE_LINE(151);
  return ((((((((((((((((((((((((((((name == ben::String("input")) || (name == ben::String("output"))) || (name == ben::String("layout"))) || (name == ben::String("spawn-at-startup"))) || (name == ben::String("spawn-sh-at-startup"))) || (name == ben::String("hotkey-overlay"))) || (name == ben::String("clipboard"))) || (name == ben::String("session-restore"))) || (name == ben::String("accessibility"))) || (name == ben::String("prefer-no-csd"))) || (name == ben::String("screenshot-path"))) || (name == ben::String("animations"))) || (name == ben::String("glass"))) || (name == ben::String("window-rule"))) || (name == ben::String("layer-rule"))) || (name == ben::String("binds"))) || (name == ben::String("environment"))) || (name == ben::String("cursor"))) || (name == ben::String("gestures"))) || (name == ben::String("recent-windows"))) || (name == ben::String("overview"))) || (name == ben::String("debug"))) || (name == ben::String("switch-events"))) || (name == ben::String("workspace"))) || (name == ben::String("xwayland-satellite"))) || (name == ben::String("camera"))) || (name == ben::String("title-bars"))) || (name == ben::String("include")));
}

int64_t config___push_kdl_node(ben::Array<KdlNode>& nodes, ben::Array<KdlNode>& all_nodes, const ben::Array<int64_t>& node_stack, const ben::Array<ben::String>& cur_tokens, int64_t cur_line) {
  BEN_TRACE_FN("config___push_kdl_node", "src/config.ben", 153);
  BEN_TRACE_LINE(154);
  ben::Array<ben::String> args;
  BEN_TRACE_LINE(155);
  ben::Array<ben::String> props;
  BEN_TRACE_LINE(156);
  int64_t k = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(157);
  while ((k < __ben_field_or_len(cur_tokens))) {
    auto tok = cur_tokens[k];
    if (ben::contains_any(tok, ben::String("="))) {
      props.push_back(tok);
    } else {
      args.push_back(tok);
    }
    k += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(164);
  int64_t pid = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(165);
  if ((__ben_field_or_len(node_stack) > static_cast<int64_t>(0LL))) {
    pid = node_stack[(__ben_field_or_len(node_stack) - static_cast<int64_t>(1LL))];
  }
  BEN_TRACE_LINE(167);
  auto nid = __ben_field_or_len(all_nodes);
  BEN_TRACE_LINE(168);
  auto nd = KdlNode{nid, pid, ben::get_idx<0>(cur_tokens), ben::move(args), ben::move(props), {}, cur_line};
  BEN_TRACE_LINE(169);
  all_nodes.push_back(nd);
  BEN_TRACE_LINE(170);
  if ((pid == (-static_cast<int64_t>(1LL)))) {
    nodes.push_back(ben::move(nd));
  }
  BEN_TRACE_LINE(172);
  return nid;
}

KdlParseResult config__kdl_parse_document(const ben::String& src) {
  BEN_TRACE_FN("config__kdl_parse_document", "src/config.ben", 177);
  BEN_TRACE_LINE(178);
  auto n = __ben_field_or_len(src);
  BEN_TRACE_LINE(179);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(180);
  int64_t line = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(181);
  int64_t col = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(182);
  int64_t depth = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(183);
  ben::Array<int64_t> brace_lines;
  BEN_TRACE_LINE(184);
  ben::Array<KdlNode> nodes;
  BEN_TRACE_LINE(185);
  ben::Array<KdlNode> all_nodes;
  BEN_TRACE_LINE(186);
  ben::Array<int64_t> node_stack;
  BEN_TRACE_LINE(188);
  ben::Array<ben::String> cur_tokens;
  BEN_TRACE_LINE(189);
  int64_t cur_line = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(190);
  auto expect_child_block = false;
  BEN_TRACE_LINE(191);
  auto slashdash_pending = false;
  BEN_TRACE_LINE(192);
  int64_t slashdash_depth = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(194);
  while ((i < n)) {
    auto b = ben::str_byte_at(src, i);
    if ((b == static_cast<int64_t>(10LL))) {
      if (((__ben_field_or_len(cur_tokens) > static_cast<int64_t>(0LL)) && (!expect_child_block))) {
        if ((!slashdash_pending)) {
          (void)(config___push_kdl_node(nodes, all_nodes, node_stack, cur_tokens, cur_line));
        }
        cur_tokens = {};
        if ((slashdash_pending && (slashdash_depth == depth))) {
          slashdash_pending = false;
        }
      }
      line += static_cast<int64_t>(1LL);
      col = static_cast<int64_t>(1LL);
      i += static_cast<int64_t>(1LL);
      continue;
    }
    if ((((b == static_cast<int64_t>(32LL)) || (b == static_cast<int64_t>(9LL))) || (b == static_cast<int64_t>(13LL)))) {
      col += static_cast<int64_t>(1LL);
      i += static_cast<int64_t>(1LL);
      continue;
    }
    if (((b == static_cast<int64_t>(47LL)) && ((i + static_cast<int64_t>(1LL)) < n))) {
      auto nb = ben::str_byte_at(src, (i + static_cast<int64_t>(1LL)));
      if ((nb == static_cast<int64_t>(47LL))) {
        i += static_cast<int64_t>(2LL);
        while (((i < n) && (ben::str_byte_at(src, i) != static_cast<int64_t>(10LL)))) {
          i += static_cast<int64_t>(1LL);
        }
        continue;
      }
      if ((nb == static_cast<int64_t>(42LL))) {
        int64_t cdepth = static_cast<int64_t>(1LL);
        auto c_start_line = line;
        i += static_cast<int64_t>(2LL);
        col += static_cast<int64_t>(2LL);
        while (((i < n) && (cdepth > static_cast<int64_t>(0LL)))) {
          auto cb = ben::str_byte_at(src, i);
          if ((cb == static_cast<int64_t>(10LL))) {
            line += static_cast<int64_t>(1LL);
            col = static_cast<int64_t>(1LL);
            i += static_cast<int64_t>(1LL);
          } else {
            if ((((cb == static_cast<int64_t>(47LL)) && ((i + static_cast<int64_t>(1LL)) < n)) && (ben::str_byte_at(src, (i + static_cast<int64_t>(1LL))) == static_cast<int64_t>(42LL)))) {
              cdepth += static_cast<int64_t>(1LL);
              i += static_cast<int64_t>(2LL);
              col += static_cast<int64_t>(2LL);
            } else {
              if ((((cb == static_cast<int64_t>(42LL)) && ((i + static_cast<int64_t>(1LL)) < n)) && (ben::str_byte_at(src, (i + static_cast<int64_t>(1LL))) == static_cast<int64_t>(47LL)))) {
                cdepth -= static_cast<int64_t>(1LL);
                i += static_cast<int64_t>(2LL);
                col += static_cast<int64_t>(2LL);
              } else {
                i += static_cast<int64_t>(1LL);
                col += static_cast<int64_t>(1LL);
              }
            }
          }
        }
        if ((cdepth > static_cast<int64_t>(0LL))) {
          return KdlParseResult{false, (ben::String("line ") + ben::to_str(c_start_line) + ben::String(": unterminated /* ... */ block comment")), {}, {}};
        }
        continue;
      }
      if ((nb == static_cast<int64_t>(45LL))) {
        slashdash_pending = true;
        slashdash_depth = depth;
        i += static_cast<int64_t>(2LL);
        col += static_cast<int64_t>(2LL);
        continue;
      }
    }
    if ((b == static_cast<int64_t>(92LL))) {
      i += static_cast<int64_t>(1LL);
      col += static_cast<int64_t>(1LL);
      while (((i < n) && (((ben::str_byte_at(src, i) == static_cast<int64_t>(32LL)) || (ben::str_byte_at(src, i) == static_cast<int64_t>(9LL))) || (ben::str_byte_at(src, i) == static_cast<int64_t>(13LL))))) {
        i += static_cast<int64_t>(1LL);
        col += static_cast<int64_t>(1LL);
      }
      if (((i < n) && (ben::str_byte_at(src, i) == static_cast<int64_t>(10LL)))) {
        line += static_cast<int64_t>(1LL);
        col = static_cast<int64_t>(1LL);
        i += static_cast<int64_t>(1LL);
      }
      continue;
    }
    if ((b == static_cast<int64_t>(59LL))) {
      if ((__ben_field_or_len(cur_tokens) > static_cast<int64_t>(0LL))) {
        if ((!slashdash_pending)) {
          (void)(config___push_kdl_node(nodes, all_nodes, node_stack, cur_tokens, cur_line));
        }
        cur_tokens = {};
      }
      if ((slashdash_pending && (slashdash_depth == depth))) {
        slashdash_pending = false;
      }
      expect_child_block = false;
      i += static_cast<int64_t>(1LL);
      col += static_cast<int64_t>(1LL);
      continue;
    }
    if ((b == static_cast<int64_t>(123LL))) {
      if ((__ben_field_or_len(cur_tokens) == static_cast<int64_t>(0LL))) {
        return KdlParseResult{false, (ben::String("line ") + ben::to_str(line) + ben::String(":") + ben::to_str(col) + ben::String(": unexpected '{' without a node name")), {}, {}};
      }
      int64_t pushed_id = (-static_cast<int64_t>(2LL));
      if ((!slashdash_pending)) {
        pushed_id = config___push_kdl_node(nodes, all_nodes, node_stack, cur_tokens, cur_line);
      }
      node_stack.push_back(pushed_id);
      cur_tokens = {};
      expect_child_block = false;
      depth += static_cast<int64_t>(1LL);
      brace_lines.push_back(line);
      i += static_cast<int64_t>(1LL);
      col += static_cast<int64_t>(1LL);
      continue;
    }
    if ((b == static_cast<int64_t>(125LL))) {
      if ((depth <= static_cast<int64_t>(0LL))) {
        return KdlParseResult{false, (ben::String("line ") + ben::to_str(line) + ben::String(":") + ben::to_str(col) + ben::String(": unmatched '}'")), {}, {}};
      }
      if ((__ben_field_or_len(cur_tokens) > static_cast<int64_t>(0LL))) {
        if ((!slashdash_pending)) {
          (void)(config___push_kdl_node(nodes, all_nodes, node_stack, cur_tokens, cur_line));
        }
        cur_tokens = {};
      }
      depth -= static_cast<int64_t>(1LL);
      if ((__ben_field_or_len(node_stack) > static_cast<int64_t>(0LL))) {
        (void)(ben::RsValue::field_or_pop(node_stack));
      }
      if ((__ben_field_or_len(brace_lines) > static_cast<int64_t>(0LL))) {
        (void)(ben::RsValue::field_or_pop(brace_lines));
      }
      if ((slashdash_pending && (slashdash_depth == depth))) {
        slashdash_pending = false;
      }
      i += static_cast<int64_t>(1LL);
      col += static_cast<int64_t>(1LL);
      continue;
    }
    if ((((b == static_cast<int64_t>(114LL)) && ((i + static_cast<int64_t>(1LL)) < n)) && ((ben::str_byte_at(src, (i + static_cast<int64_t>(1LL))) == static_cast<int64_t>(35LL)) || (ben::str_byte_at(src, (i + static_cast<int64_t>(1LL))) == static_cast<int64_t>(34LL))))) {
      int64_t hashes = static_cast<int64_t>(0LL);
      auto p = (i + static_cast<int64_t>(1LL));
      while (((p < n) && (ben::str_byte_at(src, p) == static_cast<int64_t>(35LL)))) {
        hashes += static_cast<int64_t>(1LL);
        p += static_cast<int64_t>(1LL);
      }
      if (((p < n) && (ben::str_byte_at(src, p) == static_cast<int64_t>(34LL)))) {
        p += static_cast<int64_t>(1LL);
        auto start_s = p;
        auto found_end = false;
        while ((p < n)) {
          if ((ben::str_byte_at(src, p) == static_cast<int64_t>(34LL))) {
            auto ok_h = true;
            int64_t h = static_cast<int64_t>(0LL);
            while ((h < hashes)) {
              if (((((p + static_cast<int64_t>(1LL)) + h) >= n) || (ben::str_byte_at(src, ((p + static_cast<int64_t>(1LL)) + h)) != static_cast<int64_t>(35LL)))) {
                ok_h = false;
                break;
              }
              h += static_cast<int64_t>(1LL);
            }
            if (ok_h) {
              auto val = ben::ben_slice(src, start_s, p);
              if ((__ben_field_or_len(cur_tokens) == static_cast<int64_t>(0LL))) {
                cur_line = line;
              }
              cur_tokens.push_back(val);
              p = ((p + static_cast<int64_t>(1LL)) + hashes);
              found_end = true;
              break;
            }
          }
          if ((ben::str_byte_at(src, p) == static_cast<int64_t>(10LL))) {
            line += static_cast<int64_t>(1LL);
            col = static_cast<int64_t>(1LL);
          }
          p += static_cast<int64_t>(1LL);
        }
        if ((!found_end)) {
          return KdlParseResult{false, (ben::String("line ") + ben::to_str(line) + ben::String(": unterminated raw string")), {}, {}};
        }
        i = p;
        continue;
      }
    }
    if ((b == static_cast<int64_t>(34LL))) {
      auto start_l = line;
      i += static_cast<int64_t>(1LL);
      col += static_cast<int64_t>(1LL);
      auto sval = ben::String("");
      auto closed = false;
      while ((i < n)) {
        auto sb = ben::str_byte_at(src, i);
        if (((sb == static_cast<int64_t>(92LL)) && ((i + static_cast<int64_t>(1LL)) < n))) {
          auto nb2 = ben::str_byte_at(src, (i + static_cast<int64_t>(1LL)));
          if ((nb2 == static_cast<int64_t>(110LL))) {
            sval += ben::String("\n");
          } else {
            if ((nb2 == static_cast<int64_t>(116LL))) {
              sval += ben::String("\t");
            } else {
              sval += ben::str_from_byte(nb2);
            }
          }
          i += static_cast<int64_t>(2LL);
          col += static_cast<int64_t>(2LL);
          continue;
        }
        if ((sb == static_cast<int64_t>(34LL))) {
          closed = true;
          i += static_cast<int64_t>(1LL);
          col += static_cast<int64_t>(1LL);
          break;
        }
        if ((sb == static_cast<int64_t>(10LL))) {
          line += static_cast<int64_t>(1LL);
          col = static_cast<int64_t>(1LL);
        } else {
          col += static_cast<int64_t>(1LL);
        }
        sval += ben::str_from_byte(sb);
        i += static_cast<int64_t>(1LL);
      }
      if ((!closed)) {
        return KdlParseResult{false, (ben::String("line ") + ben::to_str(start_l) + ben::String(": unterminated string literal")), {}, {}};
      }
      if ((__ben_field_or_len(cur_tokens) == static_cast<int64_t>(0LL))) {
        cur_line = line;
      }
      cur_tokens.push_back(ben::move(sval));
      continue;
    }
    if ((config___is_ident_char(b) || (b == static_cast<int64_t>(40LL)))) {
      if ((__ben_field_or_len(cur_tokens) == static_cast<int64_t>(0LL))) {
        cur_line = line;
      }
      auto tok = ben::String("");
      while ((i < n)) {
        auto tb = ben::str_byte_at(src, i);
        if (((((config___is_ws(tb) || (tb == static_cast<int64_t>(123LL))) || (tb == static_cast<int64_t>(125LL))) || (tb == static_cast<int64_t>(59LL))) || (tb == static_cast<int64_t>(47LL)))) {
          break;
        }
        if ((tb == static_cast<int64_t>(34LL))) {
          i += static_cast<int64_t>(1LL);
          col += static_cast<int64_t>(1LL);
          auto qv = ben::String("");
          auto qclosed = false;
          while ((i < n)) {
            auto qb = ben::str_byte_at(src, i);
            if (((qb == static_cast<int64_t>(92LL)) && ((i + static_cast<int64_t>(1LL)) < n))) {
              qv += ben::str_from_byte(ben::str_byte_at(src, (i + static_cast<int64_t>(1LL))));
              i += static_cast<int64_t>(2LL);
              col += static_cast<int64_t>(2LL);
              continue;
            }
            if ((qb == static_cast<int64_t>(34LL))) {
              qclosed = true;
              i += static_cast<int64_t>(1LL);
              col += static_cast<int64_t>(1LL);
              break;
            }
            qv += ben::str_from_byte(qb);
            i += static_cast<int64_t>(1LL);
            col += static_cast<int64_t>(1LL);
          }
          if ((!qclosed)) {
            return KdlParseResult{false, (ben::String("line ") + ben::to_str(line) + ben::String(": unterminated property string")), {}, {}};
          }
          tok += qv;
          continue;
        }
        if (((((tb == static_cast<int64_t>(114LL)) && ben::str_ends_with(tok, ben::String("="))) && ((i + static_cast<int64_t>(1LL)) < n)) && ((ben::str_byte_at(src, (i + static_cast<int64_t>(1LL))) == static_cast<int64_t>(35LL)) || (ben::str_byte_at(src, (i + static_cast<int64_t>(1LL))) == static_cast<int64_t>(34LL))))) {
          int64_t hashes = static_cast<int64_t>(0LL);
          auto p = (i + static_cast<int64_t>(1LL));
          while (((p < n) && (ben::str_byte_at(src, p) == static_cast<int64_t>(35LL)))) {
            hashes += static_cast<int64_t>(1LL);
            p += static_cast<int64_t>(1LL);
          }
          if (((p < n) && (ben::str_byte_at(src, p) == static_cast<int64_t>(34LL)))) {
            p += static_cast<int64_t>(1LL);
            auto rs = p;
            auto rfound = false;
            while ((p < n)) {
              if ((ben::str_byte_at(src, p) == static_cast<int64_t>(34LL))) {
                auto ok_h = true;
                int64_t h = static_cast<int64_t>(0LL);
                while ((h < hashes)) {
                  if (((((p + static_cast<int64_t>(1LL)) + h) >= n) || (ben::str_byte_at(src, ((p + static_cast<int64_t>(1LL)) + h)) != static_cast<int64_t>(35LL)))) {
                    ok_h = false;
                    break;
                  }
                  h += static_cast<int64_t>(1LL);
                }
                if (ok_h) {
                  tok += ben::ben_slice(src, rs, p);
                  p = ((p + static_cast<int64_t>(1LL)) + hashes);
                  rfound = true;
                  break;
                }
              }
              p += static_cast<int64_t>(1LL);
            }
            if ((!rfound)) {
              return KdlParseResult{false, (ben::String("line ") + ben::to_str(line) + ben::String(": unterminated raw property string")), {}, {}};
            }
            i = p;
            continue;
          }
        }
        tok += ben::str_from_byte(tb);
        i += static_cast<int64_t>(1LL);
        col += static_cast<int64_t>(1LL);
      }
      cur_tokens.push_back(ben::move(tok));
      continue;
    }
    return KdlParseResult{false, (ben::String("line ") + ben::to_str(line) + ben::String(":") + ben::to_str(col) + ben::String(": unexpected token '") + ben::to_str(ben::str_from_byte(b)) + ben::String("'")), {}, {}};
  }
  BEN_TRACE_LINE(467);
  if ((depth > static_cast<int64_t>(0LL))) {
    int64_t open_line = static_cast<int64_t>(1LL);
    if ((__ben_field_or_len(brace_lines) > static_cast<int64_t>(0LL))) {
      open_line = brace_lines[(__ben_field_or_len(brace_lines) - static_cast<int64_t>(1LL))];
    }
    return KdlParseResult{false, (ben::String("line ") + ben::to_str(open_line) + ben::String(": unclosed '{' (expected '}')")), {}, {}};
  }
  BEN_TRACE_LINE(473);
  if (((__ben_field_or_len(cur_tokens) > static_cast<int64_t>(0LL)) && (!slashdash_pending))) {
    (void)(config___push_kdl_node(nodes, all_nodes, node_stack, cur_tokens, cur_line));
  }
  BEN_TRACE_LINE(477);
  { auto __ben_iter = nodes;
  for (const auto& nd : __ben_iter) {
    if (((nd.name == ben::String("invalid")) && (__ben_field_or_len(nd.args) == static_cast<int64_t>(0LL)))) {
      return KdlParseResult{false, (ben::String("line ") + ben::to_str(nd.line) + ben::String(": unknown config node '") + ben::to_str(nd.name) + ben::String("'")), {}, {}};
    }
  } }
  BEN_TRACE_LINE(481);
  return KdlParseResult{true, ben::String(""), ben::move(nodes), ben::move(all_nodes)};
}

ben::String config___expand_include_path(const ben::String& base_file, const ben::String& inc_raw) {
  BEN_TRACE_FN("config___expand_include_path", "src/config.ben", 483);
  BEN_TRACE_LINE(484);
  if (ben::str_starts_with(inc_raw, ben::String("~/"))) {
    auto home = env__get_env_or(ben::String("HOME"), ben::String("/tmp"));
    return (ben::to_str(home) + ben::String("/") + ben::to_str(ben::ben_slice(inc_raw, static_cast<int64_t>(2LL), static_cast<int64_t>(inc_raw.size()))));
  }
  BEN_TRACE_LINE(487);
  if (ben::str_starts_with(inc_raw, ben::String("/"))) {
    return inc_raw;
  }
  BEN_TRACE_LINE(490);
  int64_t last_slash = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(491);
  int64_t k = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(492);
  while ((k < __ben_field_or_len(base_file))) {
    if ((ben::str_byte_at(base_file, k) == static_cast<int64_t>(47LL))) {
      last_slash = k;
    }
    k += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(496);
  if ((last_slash >= static_cast<int64_t>(0LL))) {
    return (ben::to_str(ben::ben_slice(base_file, static_cast<int64_t>(0LL), last_slash)) + ben::String("/") + ben::to_str(inc_raw));
  }
  BEN_TRACE_LINE(498);
  return inc_raw;
}

ben::String config___prop_val(const ben::Array<ben::String>& props, const ben::String& key) {
  BEN_TRACE_FN("config___prop_val", "src/config.ben", 500);
  BEN_TRACE_LINE(501);
  auto prefix = (ben::to_str(key) + ben::String("="));
  BEN_TRACE_LINE(502);
  { auto __ben_iter = props;
  for (const auto& p : __ben_iter) {
    if (ben::str_starts_with(p, prefix)) {
      return ben::ben_slice(p, __ben_field_or_len(prefix), static_cast<int64_t>(p.size()));
    }
  } }
  BEN_TRACE_LINE(505);
  return ben::String("");
}

ConfigLoadResult config___apply_kdl_file(const ben::String& path, ArborConfig& cfg, ben::Array<ArborBind>& parsed_binds, ben::Array<ArborOutputCfg>& parsed_outputs, ben::Array<ben::String>& top_seen, int64_t depth) {
  BEN_TRACE_FN("config___apply_kdl_file", "src/config.ben", 507);
  BEN_TRACE_LINE(508);
  if ((depth > static_cast<int64_t>(8LL))) {
    return ConfigLoadResult{true, ben::String(""), cfg};
  }
  BEN_TRACE_LINE(510);
  if ((!fs__path_exists(path))) {
    return ConfigLoadResult{false, (ben::String("config file not found: ") + ben::to_str(path)), cfg};
  }
  BEN_TRACE_LINE(513);
  auto raw_res = fs__read_text(path);
  BEN_TRACE_LINE(514);
  if (raw_res.is_none()) {
    return ConfigLoadResult{false, (ben::String("failed to read config file: ") + ben::to_str(path)), cfg};
  }
  BEN_TRACE_LINE(517);
  auto src = ben::or_else(raw_res, ben::String(""));
  BEN_TRACE_LINE(518);
  auto parsed = config__kdl_parse_document(src);
  BEN_TRACE_LINE(519);
  if ((!parsed.ok)) {
    return ConfigLoadResult{false, (ben::to_str(path) + ben::String(": ") + ben::to_str(ben::RsValue::field_or_error(parsed))), cfg};
  }
  BEN_TRACE_LINE(522);
  auto all = parsed.all_nodes;
  BEN_TRACE_LINE(523);
  int64_t ni = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(524);
  while ((ni < __ben_field_or_len(all))) {
    auto nd = all[ni];
    if ((nd.parent_idx == (-static_cast<int64_t>(1LL)))) {
      top_seen.push_back(nd.name);
      if ((nd.name == ben::String("prefer-no-csd"))) {
        cfg.prefer_no_csd = true;
      } else {
        if (((nd.name == ben::String("screenshot-path")) && (__ben_field_or_len(nd.args) > static_cast<int64_t>(0LL)))) {
          cfg.screenshot_path = ben::get_idx<0>(nd.args);
        } else {
          if ((((nd.name == ben::String("spawn-at-startup")) || (nd.name == ben::String("spawn-sh-at-startup"))) && (__ben_field_or_len(nd.args) > static_cast<int64_t>(0LL)))) {
            cfg.spawn_at_startup.push_back(ben::get_idx<0>(nd.args));
          } else {
            if (((nd.name == ben::String("include")) && (__ben_field_or_len(nd.args) > static_cast<int64_t>(0LL)))) {
              auto opt_flag = (config___prop_val(nd.props, ben::String("optional")) == ben::String("true"));
              auto inc_p = config___expand_include_path(path, ben::get_idx<0>(nd.args));
              if (fs__path_exists(inc_p)) {
                auto inc_r = config___apply_kdl_file(inc_p, cfg, parsed_binds, parsed_outputs, top_seen, (depth + static_cast<int64_t>(1LL)));
                if ((!inc_r.ok)) {
                  return inc_r;
                }
              } else {
                if ((!opt_flag)) {
                  return ConfigLoadResult{false, (ben::to_str(path) + ben::String(":") + ben::to_str(nd.line) + ben::String(": included file not found: ") + ben::to_str(inc_p)), cfg};
                }
              }
            } else {
              if (((nd.name == ben::String("output")) && (__ben_field_or_len(nd.args) > static_cast<int64_t>(0LL)))) {
                auto oname = ben::get_idx<0>(nd.args);
                auto ocfg = ArborOutputCfg{oname, ben::String("1920x1080@60"), ben::String("1.0"), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), true};
                { auto __ben_iter = all;
                for (const auto& ch : __ben_iter) {
                  if ((ch.parent_idx == nd.id)) {
                    if ((ch.name == ben::String("off"))) {
                      ocfg.enabled = false;
                    } else {
                      if (((ch.name == ben::String("mode")) && (__ben_field_or_len(ch.args) > static_cast<int64_t>(0LL)))) {
                        ocfg.mode = ben::get_idx<0>(ch.args);
                      } else {
                        if (((ch.name == ben::String("scale")) && (__ben_field_or_len(ch.args) > static_cast<int64_t>(0LL)))) {
                          ocfg.scale = ben::get_idx<0>(ch.args);
                        } else {
                          if ((ch.name == ben::String("position"))) {
                            auto px = config___prop_val(ch.props, ben::String("x"));
                            auto py = config___prop_val(ch.props, ben::String("y"));
                            if ((!px.empty())) {
                              ocfg.pos_x = string__parse_i64(px, static_cast<int64_t>(0LL));
                            }
                            if ((!py.empty())) {
                              ocfg.pos_y = string__parse_i64(py, static_cast<int64_t>(0LL));
                            }
                          }
                        }
                      }
                    }
                  }
                } }
                parsed_outputs.push_back(ocfg);
              } else {
                if ((nd.name == ben::String("binds"))) {
                  { auto __ben_iter = all;
                  for (const auto& ch : __ben_iter) {
                    if ((ch.parent_idx == nd.id)) {
                      auto btitle = config___prop_val(ch.props, ben::String("hotkey-overlay-title"));
                      auto bact = ben::String("");
                      { auto __ben_iter = all;
                      for (const auto& act_nd : __ben_iter) {
                        if ((act_nd.parent_idx == ch.id)) {
                          bact = act_nd.name;
                          { auto __ben_iter = act_nd.args;
                          for (const auto& a : __ben_iter) {
                            bact = (ben::to_str(bact) + ben::String(" ") + ben::to_str(a));
                          } }
                          break;
                        }
                      } }
                      if (btitle.empty()) {
                        btitle = bact;
                      }
                      if (((!ch.name.empty()) && (!bact.empty()))) {
                        parsed_binds.push_back(ArborBind{ch.name, bact, btitle, false});
                      }
                    }
                  } }
                } else {
                  if ((nd.name == ben::String("layout"))) {
                    { auto __ben_iter = all;
                    for (const auto& ch : __ben_iter) {
                      if ((ch.parent_idx == nd.id)) {
                        if (((ch.name == ben::String("gaps")) && (__ben_field_or_len(ch.args) > static_cast<int64_t>(0LL)))) {
                          auto g = string__parse_i64(ben::get_idx<0>(ch.args), static_cast<int64_t>(16LL));
                          if (((g >= static_cast<int64_t>(0LL)) && (g <= static_cast<int64_t>(128LL)))) {
                            cfg.gaps = g;
                          }
                        } else {
                          if ((ch.name == ben::String("docking"))) {
                            { auto __ben_iter = all;
                            for (const auto& dch : __ben_iter) {
                              if ((((dch.parent_idx == ch.id) && (dch.name == ben::String("enable"))) && (__ben_field_or_len(dch.args) > static_cast<int64_t>(0LL)))) {
                                cfg.docking_enabled = (ben::get_idx<0>(dch.args) == ben::String("true"));
                              }
                            } }
                          } else {
                            if ((ch.name == ben::String("focus-ring"))) {
                              { auto __ben_iter = all;
                              for (const auto& fch : __ben_iter) {
                                if ((fch.parent_idx == ch.id)) {
                                  if ((fch.name == ben::String("off"))) {
                                    cfg.focus_ring_enabled = false;
                                  } else {
                                    if (((fch.name == ben::String("width")) && (__ben_field_or_len(fch.args) > static_cast<int64_t>(0LL)))) {
                                      cfg.focus_ring_width = string__parse_i64(ben::get_idx<0>(fch.args), static_cast<int64_t>(4LL));
                                    } else {
                                      if (((fch.name == ben::String("active-color")) && (__ben_field_or_len(fch.args) > static_cast<int64_t>(0LL)))) {
                                        cfg.focus_ring_color = ben::get_idx<0>(fch.args);
                                      }
                                    }
                                  }
                                }
                              } }
                            } else {
                              if ((ch.name == ben::String("border"))) {
                                cfg.border_enabled = true;
                                { auto __ben_iter = all;
                                for (const auto& bch : __ben_iter) {
                                  if (((bch.parent_idx == ch.id) && (bch.name == ben::String("off")))) {
                                    cfg.border_enabled = false;
                                  }
                                } }
                              }
                            }
                          }
                        }
                      }
                    } }
                  } else {
                    if ((nd.name == ben::String("glass"))) {
                      { auto __ben_iter = all;
                      for (const auto& ch : __ben_iter) {
                        if ((ch.parent_idx == nd.id)) {
                          if ((ch.name == ben::String("off"))) {
                            cfg.glass.enabled = false;
                          } else {
                            if ((ch.name == ben::String("on"))) {
                              cfg.glass.enabled = true;
                            } else {
                              if (((ch.name == ben::String("blur-radius")) && (__ben_field_or_len(ch.args) > static_cast<int64_t>(0LL)))) {
                                cfg.glass.blur_radius = string__parse_i64(ben::get_idx<0>(ch.args), static_cast<int64_t>(8LL));
                              } else {
                                if (((ch.name == ben::String("clear-blur-radius")) && (__ben_field_or_len(ch.args) > static_cast<int64_t>(0LL)))) {
                                  cfg.glass.clear_blur_radius = string__parse_i64(ben::get_idx<0>(ch.args), static_cast<int64_t>(1LL));
                                }
                              }
                            }
                          }
                        }
                      } }
                    } else {
                      if ((nd.name == ben::String("blur"))) {
                        { auto __ben_iter = all;
                        for (const auto& ch : __ben_iter) {
                          if ((ch.parent_idx == nd.id)) {
                            if (((ch.name == ben::String("passes")) && (__ben_field_or_len(ch.args) > static_cast<int64_t>(0LL)))) {
                              auto p = string__parse_i64(ben::get_idx<0>(ch.args), static_cast<int64_t>(1LL));
                              cfg.glass.blur_radius = (p * static_cast<int64_t>(4LL));
                            } else {
                              if (((ch.name == ben::String("offset")) && (__ben_field_or_len(ch.args) > static_cast<int64_t>(0LL)))) {
                                auto offv = string__parse_i64(ben::get_idx<0>(ch.args), static_cast<int64_t>(2LL));
                                if ((offv > static_cast<int64_t>(0LL))) {
                                  cfg.glass.blur_radius = (offv * static_cast<int64_t>(3LL));
                                }
                              }
                            }
                          }
                        } }
                      } else {
                        if ((nd.name == ben::String("animations"))) {
                          { auto __ben_iter = all;
                          for (const auto& ch : __ben_iter) {
                            if (((ch.parent_idx == nd.id) && (ch.name == ben::String("off")))) {
                              cfg.animations_enabled = false;
                            }
                          } }
                        } else {
                          if ((nd.name == ben::String("hotkey-overlay"))) {
                            { auto __ben_iter = all;
                            for (const auto& ch : __ben_iter) {
                              if (((ch.parent_idx == nd.id) && (ch.name == ben::String("skip-at-startup")))) {
                                cfg.skip_hotkey_overlay = true;
                              }
                            } }
                          } else {
                            if ((nd.name == ben::String("camera"))) {
                              { auto __ben_iter = all;
                              for (const auto& ch : __ben_iter) {
                                if ((((ch.parent_idx == nd.id) && (ch.name == ben::String("mode"))) && (__ben_field_or_len(ch.args) > static_cast<int64_t>(0LL)))) {
                                  cfg.camera_mode = ben::get_idx<0>(ch.args);
                                }
                              } }
                            } else {
                              if ((nd.name == ben::String("title-bars"))) {
                                { auto __ben_iter = all;
                                for (const auto& ch : __ben_iter) {
                                  if ((ch.parent_idx == nd.id)) {
                                    if ((ch.name == ben::String("off"))) {
                                      cfg.title_bars_enabled = false;
                                    } else {
                                      if ((ch.name == ben::String("on"))) {
                                        cfg.title_bars_enabled = true;
                                      }
                                    }
                                  }
                                } }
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
    ni += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(644);
  return ConfigLoadResult{true, ben::String(""), cfg};
}

ConfigLoadResult config__Config_load(const ben::String& path) {
  BEN_TRACE_FN("config__Config_load", "src/config.ben", 646);
  BEN_TRACE_LINE(647);
  auto cfg = config__arbor_default_config();
  BEN_TRACE_LINE(648);
  cfg.spawn_at_startup = {};
  BEN_TRACE_LINE(649);
  ben::Array<ArborBind> parsed_binds;
  BEN_TRACE_LINE(650);
  ben::Array<ArborOutputCfg> parsed_outputs;
  BEN_TRACE_LINE(651);
  ben::Array<ben::String> top_seen;
  BEN_TRACE_LINE(653);
  auto res = config___apply_kdl_file(path, cfg, parsed_binds, parsed_outputs, top_seen, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(654);
  if ((!res.ok)) {
    return res;
  }
  BEN_TRACE_LINE(657);
  cfg = res.config;
  BEN_TRACE_LINE(658);
  cfg.source_path = path;
  BEN_TRACE_LINE(659);
  if ((__ben_field_or_len(top_seen) > static_cast<int64_t>(0LL))) {
    cfg.top_nodes = ben::move(top_seen);
  }
  BEN_TRACE_LINE(661);
  if ((__ben_field_or_len(parsed_binds) > static_cast<int64_t>(0LL))) {
    cfg.binds = ben::move(parsed_binds);
  }
  BEN_TRACE_LINE(663);
  if ((__ben_field_or_len(parsed_outputs) > static_cast<int64_t>(0LL))) {
    cfg.outputs = ben::move(parsed_outputs);
  }
  BEN_TRACE_LINE(665);
  if ((__ben_field_or_len(cfg.spawn_at_startup) == static_cast<int64_t>(0LL))) {
    cfg.spawn_at_startup = [&]() { auto _v0 = ben::String("waybar"); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  }
  BEN_TRACE_LINE(668);
  return ConfigLoadResult{true, ben::String(""), ben::move(cfg)};
}

ConfigLoadResult config__arbor_load_active_config(const ben::String& cli_opt) {
  BEN_TRACE_FN("config__arbor_load_active_config", "src/config.ben", 670);
  BEN_TRACE_LINE(671);
  auto p = config__arbor_resolve_config_path(cli_opt);
  BEN_TRACE_LINE(672);
  if (fs__path_exists(p)) {
    return config__Config_load(p);
  }
  BEN_TRACE_LINE(674);
  auto fallback = ben::String("/home/ben/src/arbor/resources/default-config.kdl");
  BEN_TRACE_LINE(675);
  if ((cli_opt.empty() && fs__path_exists(fallback))) {
    return config__Config_load(fallback);
  }
  BEN_TRACE_LINE(677);
  auto cfg = config__arbor_default_config();
  BEN_TRACE_LINE(678);
  cfg.source_path = p;
  BEN_TRACE_LINE(679);
  return ConfigLoadResult{false, (ben::String("config file does not exist: ") + ben::to_str(p)), ben::move(cfg)};
}

