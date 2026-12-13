#include "ben_common.hpp"

ArborAppState ui_compositor__arbor_init_state(const ConfigLoadResult& cfg_res) {
  BEN_TRACE_FN("ui_compositor__arbor_init_state", "src/ui_compositor.ben", 12);
  BEN_TRACE_LINE(13);
  auto wss = layout__dock_default_workspaces();
  BEN_TRACE_LINE(14);
  auto tiles = layout__dock_default_tiles();
  BEN_TRACE_LINE(15);
  auto notif_open = false;
  BEN_TRACE_LINE(16);
  auto notif_is_error = false;
  BEN_TRACE_LINE(17);
  auto notif_text = ben::String("");
  BEN_TRACE_LINE(18);
  if ((!cfg_res.ok)) {
    notif_open = true;
    notif_is_error = true;
    notif_text = (ben::String("Config error: ") + ben::to_str(ben::RsValue::field_or_error(cfg_res)) + ben::String(" (using defaults)"));
  } else {
    if ((!cfg_res.config.source_path.empty())) {
      notif_open = true;
      notif_is_error = false;
      notif_text = (ben::String("Loaded config from ") + ben::to_str(cfg_res.config.source_path));
    }
  }
  BEN_TRACE_LINE(27);
  return ArborAppState{cfg_res.config, ben::move(wss), ben::move(tiles), static_cast<int64_t>(0LL), static_cast<int64_t>(8LL), true, false, false, false, ben::String("all"), static_cast<int64_t>(0LL), false, false, false, true, false, false, static_cast<int64_t>(0LL), notif_open, notif_is_error, ben::move(notif_text), ben::String("HeadlessBackend · wayland-1 · ARBOR_SOCKET ready"), false};
}

int64_t ui_compositor___find_tile_idx(const ben::Array<WindowTile>& tiles, int64_t tile_id) {
  BEN_TRACE_FN("ui_compositor___find_tile_idx", "src/ui_compositor.ben", 53);
  BEN_TRACE_LINE(54);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(55);
  while ((i < __ben_field_or_len(tiles))) {
    if ((tiles[i].id == tile_id)) {
      return i;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(59);
  return (-static_cast<int64_t>(1LL));
}

ben::String ui_compositor___elide_utf8(const ben::String& txt, int64_t px, bool bold, int64_t max_w, bool mono) {
  BEN_TRACE_FN("ui_compositor___elide_utf8", "src/ui_compositor.ben", 61);
  BEN_TRACE_LINE(62);
  if (((max_w <= static_cast<int64_t>(0LL)) || txt.empty())) {
    return txt;
  }
  BEN_TRACE_LINE(64);
  int64_t tw = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(65);
  if (mono) {
    if (bold) {
      tw = ui__ui_measure_text_mono_bold(txt, px);
    } else {
      tw = ui__ui_measure_text_mono(txt, px);
    }
  } else {
    if (bold) {
      tw = ui__ui_measure_text_bold(txt, px);
    } else {
      tw = ui__ui_measure_text(txt, px);
    }
  }
  BEN_TRACE_LINE(75);
  if ((tw <= max_w)) {
    return txt;
  }
  BEN_TRACE_LINE(77);
  auto n = __ben_field_or_len(txt);
  BEN_TRACE_LINE(78);
  int64_t lo = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(79);
  int64_t hi = n;
  BEN_TRACE_LINE(80);
  int64_t best = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(81);
  while ((lo <= hi)) {
    auto raw_mid = ((lo + hi) / static_cast<int64_t>(2LL));
    auto mid = raw_mid;
    while ((((mid > static_cast<int64_t>(0LL)) && (mid < n)) && ((ben::str_byte_at(txt, mid) & static_cast<int64_t>(192LL)) == static_cast<int64_t>(128LL)))) {
      mid -= static_cast<int64_t>(1LL);
    }
    if ((mid <= static_cast<int64_t>(0LL))) {
      mid = static_cast<int64_t>(1LL);
    }
    auto cand = (ben::to_str(ben::ben_slice(txt, static_cast<int64_t>(0LL), mid)) + ben::String("..."));
    int64_t cw = static_cast<int64_t>(0LL);
    if (mono) {
      if (bold) {
        cw = ui__ui_measure_text_mono_bold(cand, px);
      } else {
        cw = ui__ui_measure_text_mono(cand, px);
      }
    } else {
      if (bold) {
        cw = ui__ui_measure_text_bold(cand, px);
      } else {
        cw = ui__ui_measure_text(cand, px);
      }
    }
    if ((cw <= max_w)) {
      if ((mid > best)) {
        best = mid;
      }
      lo = (raw_mid + static_cast<int64_t>(1LL));
    } else {
      hi = (mid - static_cast<int64_t>(1LL));
    }
  }
  BEN_TRACE_LINE(106);
  while ((((best > static_cast<int64_t>(0LL)) && (best < n)) && ((ben::str_byte_at(txt, best) & static_cast<int64_t>(192LL)) == static_cast<int64_t>(128LL)))) {
    best -= static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(108);
  return (ben::to_str(ben::ben_slice(txt, static_cast<int64_t>(0LL), best)) + ben::String("..."));
}

ben::Array<El> ui_compositor___tile_preview_lines(const WindowTile& wt, const ArborConfig& cfg, int64_t max_w) {
  BEN_TRACE_FN("ui_compositor___tile_preview_lines", "src/ui_compositor.ben", 110);
  BEN_TRACE_LINE(111);
  auto fg = Color{static_cast<int64_t>(212LL), static_cast<int64_t>(216LL), static_cast<int64_t>(226LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(112);
  auto dim = Color{static_cast<int64_t>(138LL), static_cast<int64_t>(144LL), static_cast<int64_t>(158LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(113);
  auto green = Color{static_cast<int64_t>(72LL), static_cast<int64_t>(218LL), static_cast<int64_t>(112LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(114);
  auto blue = Color{static_cast<int64_t>(112LL), static_cast<int64_t>(186LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(115);
  auto amber = Color{static_cast<int64_t>(255LL), static_cast<int64_t>(178LL), static_cast<int64_t>(64LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(116);
  auto purple = Color{static_cast<int64_t>(206LL), static_cast<int64_t>(132LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(118);
  auto l1 = (ben::String("app-id: ") + ben::to_str(wt.app_id));
  BEN_TRACE_LINE(119);
  auto l2 = (ben::String("xdg_toplevel · surface #") + ben::to_str(wt.id));
  BEN_TRACE_LINE(120);
  auto l3 = (ben::String("glass: ") + ben::to_str(wt.glass_variant) + ben::String(" · floating: ") + ben::to_str(wt.floating));
  BEN_TRACE_LINE(121);
  auto l4 = (ben::String("output: ") + ben::to_str(wt.output_name) + ben::String(" · workspace #") + ben::to_str(wt.workspace_id));
  BEN_TRACE_LINE(122);
  auto l5 = (ben::String("geometry: ") + ben::to_str(wt.w) + ben::String("x") + ben::to_str(wt.h) + ben::String(" logical px"));
  BEN_TRACE_LINE(123);
  auto c1 = blue;
  BEN_TRACE_LINE(124);
  auto c2 = fg;
  BEN_TRACE_LINE(125);
  auto c3 = dim;
  BEN_TRACE_LINE(126);
  auto c4 = dim;
  BEN_TRACE_LINE(127);
  auto c5 = dim;
  BEN_TRACE_LINE(129);
  if (ben::contains_any(wt.app_id, ben::String("wezterm"))) {
    l1 = ben::String("ben@benos:~/src/arbor-ben $ ben lang check src/main.ben");
    l2 = ben::String("ok: /home/ben/src/arbor-ben/src/main.ben (0 errors)");
    l3 = ben::String("ben@benos:~/src/arbor-ben $ arbor msg --json docking");
    l4 = ben::String("{\"enabled\":true,\"camera\":\"follow\",\"zoom\":100,\"focused\":1}");
    l5 = ben::String("ben@benos:~/src/arbor-ben $ _");
    c1 = green;
    c2 = ben::move(fg);
    c3 = ben::move(green);
    c4 = ben::move(blue);
    c5 = ben::move(amber);
  } else {
    if (ben::contains_any(wt.app_id, ben::String("Zed"))) {
      l1 = ben::String("def dock_layout_node inout tree:DockTree node_id:i64");
      l2 = ben::String("  if nd.kind == \"split_h\"");
      l3 = ben::String("    lw = ((w - gap) * nd.ratio_pct) / 100");
      l4 = ben::String("    dock_layout_node tree tiles nd.left_id x y lw h gap");
      l5 = ben::String("    dock_layout_node tree tiles nd.right_id (x+lw+gap) y rw h gap");
      c1 = ben::move(blue);
      c2 = ben::move(purple);
      c3 = ben::move(fg);
      c4 = amber;
      c5 = ben::move(amber);
    } else {
      if (ben::contains_any(wt.app_id, ben::String("firefox"))) {
        l1 = ben::String("https://wayland.app/protocols/xdg-shell");
        l2 = ben::String("xdg_toplevel.configure(width, height, states=[tiled])");
        l3 = ben::String("Server-side Breeze titlebar + Liquid Glass active");
        l4 = ben::String("wl_surface.commit -> damage + frame callback");
        l5 = ben::String("csd=false (prefer-no-csd enabled)");
        c1 = ben::move(amber);
        c2 = ben::move(fg);
        c3 = ben::move(blue);
        c4 = ben::move(dim);
        c5 = ben::move(green);
      } else {
        if (ben::contains_any(wt.app_id, ben::String("Hearth"))) {
          l1 = (ben::String("Liquid Glass Shader Pipeline · blur=") + ben::to_str(cfg.glass.blur_radius) + ben::String("px"));
          l2 = (ben::String("refraction=0.") + ben::to_str(cfg.glass.refraction_pct) + ben::String(" · rim=0.") + ben::to_str(cfg.glass.rim_pct));
          l3 = ben::String("ipc: SetGlass(regular) -> active compositor layer");
          l4 = ben::String("tint: rgba(255,255,255,0.05) · saturation=1.6");
          l5 = ben::String("frame time: 1.4ms (60.0 Hz · damage tracked)");
          c1 = ben::move(purple);
          c2 = ben::move(fg);
          c3 = ben::move(green);
          c4 = ben::move(blue);
          c5 = ben::move(dim);
        } else {
          if (ben::contains_any(wt.app_id, ben::String("okular"))) {
            l1 = ben::String("# Arbor Compositor Specification (ARBOR.md)");
            l2 = ben::String("Nested Dock Tree + Zoomable Camera + Mission Control");
            l3 = ben::String("Niri-compatible IPC · Session Restore · Portals");
            l4 = ben::String("Section 4.2: Per-workspace camera modes (follow/framed)");
            l5 = ben::String("Section 6.1: Liquid glass refraction & backdrop blur");
            c1 = ben::move(blue);
            c2 = ben::move(fg);
            c3 = ben::move(amber);
            c4 = dim;
            c5 = ben::move(dim);
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(185);
  auto m1 = true;
  BEN_TRACE_LINE(186);
  auto m2 = false;
  BEN_TRACE_LINE(187);
  auto m3 = true;
  BEN_TRACE_LINE(188);
  auto m4 = false;
  BEN_TRACE_LINE(189);
  auto m5 = true;
  BEN_TRACE_LINE(190);
  if ((ben::contains_any(wt.app_id, ben::String("Zed")) || ben::contains_any(wt.app_id, ben::String("wezterm")))) {
    m2 = true;
    m4 = true;
  }
  BEN_TRACE_LINE(194);
  auto mw = (max_w - static_cast<int64_t>(24LL));
  BEN_TRACE_LINE(195);
  return ben::make_arr_or_tup(ui__Label(ui_compositor___elide_utf8(l1, static_cast<int64_t>(12LL), false, mw, m1), static_cast<int64_t>(12LL), false, m1, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), c1, ben::String("")), ui__Label(ui_compositor___elide_utf8(l2, static_cast<int64_t>(12LL), false, mw, m2), static_cast<int64_t>(12LL), false, m2, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), c2, ben::String("")), ui__Label(ui_compositor___elide_utf8(l3, static_cast<int64_t>(11LL), false, mw, m3), static_cast<int64_t>(11LL), false, m3, static_cast<int64_t>(0LL), static_cast<int64_t>(17LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), c3, ben::String("")), ui__Label(ui_compositor___elide_utf8(l4, static_cast<int64_t>(11LL), false, mw, m4), static_cast<int64_t>(11LL), false, m4, static_cast<int64_t>(0LL), static_cast<int64_t>(17LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), c4, ben::String("")), ui__Label(ui_compositor___elide_utf8(l5, static_cast<int64_t>(11LL), false, mw, m5), static_cast<int64_t>(11LL), false, m5, static_cast<int64_t>(0LL), static_cast<int64_t>(17LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), c5, ben::String("")));
}

El ui_compositor___render_tile_card(const WindowTile& wt, const ben::Array<WindowTile>& tab_tiles, int64_t focused_id, const ArborConfig& cfg) {
  BEN_TRACE_FN("ui_compositor___render_tile_card", "src/ui_compositor.ben", 203);
  BEN_TRACE_LINE(204);
  auto is_focused = (wt.id == focused_id);
  BEN_TRACE_LINE(205);
  auto bd = Color{static_cast<int64_t>(62LL), static_cast<int64_t>(66LL), static_cast<int64_t>(76LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(206);
  auto bg = Color{static_cast<int64_t>(34LL), static_cast<int64_t>(37LL), static_cast<int64_t>(43LL), static_cast<int64_t>(248LL)};
  BEN_TRACE_LINE(207);
  if ((wt.has_glass && cfg.glass.enabled)) {
    bg = Color{static_cast<int64_t>(34LL), static_cast<int64_t>(38LL), static_cast<int64_t>(46LL), static_cast<int64_t>(228LL)};
  }
  BEN_TRACE_LINE(209);
  if (is_focused) {
    bd = Color{static_cast<int64_t>(127LL), static_cast<int64_t>(200LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)};
    if ((wt.has_glass && cfg.glass.enabled)) {
      bg = Color{static_cast<int64_t>(38LL), static_cast<int64_t>(43LL), static_cast<int64_t>(54LL), static_cast<int64_t>(232LL)};
    }
  }
  BEN_TRACE_LINE(214);
  auto fg = Color{static_cast<int64_t>(240LL), static_cast<int64_t>(242LL), static_cast<int64_t>(248LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(215);
  auto muted = Color{static_cast<int64_t>(152LL), static_cast<int64_t>(158LL), static_cast<int64_t>(170LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(217);
  auto title_max = (wt.w - static_cast<int64_t>(130LL));
  BEN_TRACE_LINE(218);
  if ((title_max < static_cast<int64_t>(60LL))) {
    title_max = static_cast<int64_t>(60LL);
  }
  BEN_TRACE_LINE(220);
  auto title_txt = ui_compositor___elide_utf8(wt.title, static_cast<int64_t>(13LL), true, title_max, false);
  BEN_TRACE_LINE(222);
  auto dot = ui__Button(ben::String(""), static_cast<int64_t>(10LL), static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(5LL), static_cast<int64_t>(0LL), true, false, true, true, Color{wt.accent_r, wt.accent_g, wt.accent_b, static_cast<int64_t>(255LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, (ben::String("tile:focus:") + ben::to_str(wt.id)));
  BEN_TRACE_LINE(224);
  auto min_b = ui__Button(ben::String("–"), static_cast<int64_t>(20LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(10LL), static_cast<int64_t>(12LL), true, false, true, true, Color{static_cast<int64_t>(58LL), static_cast<int64_t>(62LL), static_cast<int64_t>(72LL), static_cast<int64_t>(220LL)}, true, fg, (ben::String("tile:min:") + ben::to_str(wt.id)));
  BEN_TRACE_LINE(225);
  auto max_b = ui__Button(ben::String("□"), static_cast<int64_t>(20LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(10LL), static_cast<int64_t>(11LL), true, false, true, true, Color{static_cast<int64_t>(58LL), static_cast<int64_t>(62LL), static_cast<int64_t>(72LL), static_cast<int64_t>(220LL)}, true, fg, (ben::String("tile:max:") + ben::to_str(wt.id)));
  BEN_TRACE_LINE(226);
  auto cls_b = ui__Button(ben::String("×"), static_cast<int64_t>(20LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(10LL), static_cast<int64_t>(12LL), true, false, true, true, Color{static_cast<int64_t>(196LL), static_cast<int64_t>(64LL), static_cast<int64_t>(78LL), static_cast<int64_t>(220LL)}, true, fg, (ben::String("tile:close:") + ben::to_str(wt.id)));
  BEN_TRACE_LINE(228);
  auto titlebar = ui__Row(static_cast<int64_t>(6LL), static_cast<int64_t>(4LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(8LL), true, Color{static_cast<int64_t>(44LL), static_cast<int64_t>(47LL), static_cast<int64_t>(56LL), static_cast<int64_t>(210LL)}, (ben::String("tile:focus:") + ben::to_str(wt.id)), ben::make_arr_or_tup(ben::move(dot), ui__Label(title_txt, static_cast<int64_t>(12LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), fg, (ben::String("tile:focus:") + ben::to_str(wt.id))), ben::move(min_b), ben::move(max_b), ben::move(cls_b)));
  BEN_TRACE_LINE(236);
  ben::Array<El> kids = [&]() { auto _v0 = ben::move(titlebar); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(239);
  if ((__ben_field_or_len(tab_tiles) > static_cast<int64_t>(1LL))) {
    ben::Array<El> t_btns;
    { auto __ben_iter = tab_tiles;
    for (const auto& tt : __ben_iter) {
      auto active_tab = (tt.id == wt.id);
      auto tname = tt.app_id;
      auto parts = ben::str_split(tt.app_id, ben::String("."));
      if ((__ben_field_or_len(parts) > static_cast<int64_t>(0LL))) {
        tname = parts[(__ben_field_or_len(parts) - static_cast<int64_t>(1LL))];
      }
      t_btns.push_back(ui__Button(tname, static_cast<int64_t>(84LL), static_cast<int64_t>(22LL), static_cast<int64_t>(8LL), static_cast<int64_t>(11LL), static_cast<int64_t>(11LL), true, active_tab, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, (ben::String("tile:tab:") + ben::to_str(tt.id))));
    } }
    kids.push_back(ui__Row(static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), t_btns));
  }
  BEN_TRACE_LINE(250);
  auto prev_lines = ui_compositor___tile_preview_lines(wt, cfg, wt.w);
  BEN_TRACE_LINE(251);
  { auto __ben_iter = prev_lines;
  for (const auto& pl : __ben_iter) {
    kids.push_back(pl);
  } }
  BEN_TRACE_LINE(254);
  kids.push_back(ui__Spacer(static_cast<int64_t>(1LL)));
  BEN_TRACE_LINE(256);
  auto badge_txt = (ben::String("TILED · ") + ben::to_str(wt.w) + ben::String("×") + ben::to_str(wt.h));
  BEN_TRACE_LINE(257);
  if (wt.floating) {
    badge_txt = (ben::String("FLOATING · ") + ben::to_str(wt.w) + ben::String("×") + ben::to_str(wt.h));
  } else {
    if (wt.maximized) {
      badge_txt = (ben::String("MAXIMIZED · ") + ben::to_str(wt.w) + ben::String("×") + ben::to_str(wt.h));
    }
  }
  BEN_TRACE_LINE(261);
  if ((wt.has_glass && cfg.glass.enabled)) {
    badge_txt = (ben::to_str(badge_txt) + ben::String(" · GLASS"));
  }
  BEN_TRACE_LINE(264);
  auto foot = ui__Row(static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(badge_txt, static_cast<int64_t>(10LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), muted, (ben::String("tile:focus:") + ben::to_str(wt.id))), ui__Button(ben::String("Glass"), static_cast<int64_t>(48LL), static_cast<int64_t>(18LL), static_cast<int64_t>(6LL), static_cast<int64_t>(9LL), static_cast<int64_t>(10LL), true, wt.has_glass, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, (ben::String("tile:glass:") + ben::to_str(wt.id)))));
  BEN_TRACE_LINE(268);
  kids.push_back(ben::move(foot));
  BEN_TRACE_LINE(270);
  return ui__Card(static_cast<int64_t>(10LL), static_cast<int64_t>(6LL), wt.w, wt.h, static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), bg, bd, (ben::String("tile:focus:") + ben::to_str(wt.id)), kids);
}

El ui_compositor___render_dock_node(const WorkspaceState& ws, const ben::Array<WindowTile>& tiles, int64_t node_id, const ArborConfig& cfg, int64_t gap) {
  BEN_TRACE_FN("ui_compositor___render_dock_node", "src/ui_compositor.ben", 272);
  BEN_TRACE_LINE(273);
  if (((node_id < static_cast<int64_t>(0LL)) || (node_id >= __ben_field_or_len(ws.dock_tree.nodes)))) {
    return ui__Spacer(static_cast<int64_t>(1LL));
  }
  BEN_TRACE_LINE(275);
  auto nd = ws.dock_tree.nodes[node_id];
  BEN_TRACE_LINE(276);
  if ((nd.kind == ben::String("leaf"))) {
    auto idx = ui_compositor___find_tile_idx(tiles, nd.tile_id);
    if ((((idx < static_cast<int64_t>(0LL)) || tiles[idx].minimized) || tiles[idx].floating)) {
      return ui__Card(static_cast<int64_t>(12LL), static_cast<int64_t>(6LL), nd.w, nd.h, static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), Color{static_cast<int64_t>(28LL), static_cast<int64_t>(30LL), static_cast<int64_t>(36LL), static_cast<int64_t>(180LL)}, Color{static_cast<int64_t>(54LL), static_cast<int64_t>(58LL), static_cast<int64_t>(68LL), static_cast<int64_t>(180LL)}, ben::String(""), [&]() { auto _v0 = ui__Label(ben::String("Empty / Minimized Slot"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(180LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), Color{static_cast<int64_t>(132LL), static_cast<int64_t>(138LL), static_cast<int64_t>(150LL), static_cast<int64_t>(255LL)}, ben::String("")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
    }
    return ui_compositor___render_tile_card(tiles[idx], {}, ws.dock_tree.focused_tile_id, cfg);
  } else {
    if ((nd.kind == ben::String("tab_group"))) {
      ben::Array<WindowTile> tlist;
      { auto __ben_iter = nd.tab_tile_ids;
      for (const auto& tid : __ben_iter) {
        auto ti = ui_compositor___find_tile_idx(tiles, tid);
        if ((((ti >= static_cast<int64_t>(0LL)) && (!tiles[ti].minimized)) && (!tiles[ti].floating))) {
          tlist.push_back(tiles[ti]);
        }
      } }
      if ((__ben_field_or_len(tlist) == static_cast<int64_t>(0LL))) {
        return ui__Card(static_cast<int64_t>(12LL), static_cast<int64_t>(6LL), nd.w, nd.h, static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), Color{static_cast<int64_t>(28LL), static_cast<int64_t>(30LL), static_cast<int64_t>(36LL), static_cast<int64_t>(180LL)}, Color{static_cast<int64_t>(54LL), static_cast<int64_t>(58LL), static_cast<int64_t>(68LL), static_cast<int64_t>(180LL)}, ben::String(""), [&]() { auto _v0 = ui__Label(ben::String("Empty Tab Group"), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(160LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), Color{static_cast<int64_t>(132LL), static_cast<int64_t>(138LL), static_cast<int64_t>(150LL), static_cast<int64_t>(255LL)}, ben::String("")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
      }
      auto aidx = nd.active_tab;
      if (((aidx < static_cast<int64_t>(0LL)) || (aidx >= __ben_field_or_len(tlist)))) {
        aidx = static_cast<int64_t>(0LL);
      }
      return ui_compositor___render_tile_card(tlist[aidx], tlist, ws.dock_tree.focused_tile_id, cfg);
    } else {
      if ((nd.kind == ben::String("split_h"))) {
        auto l_el = ui_compositor___render_dock_node(ws, tiles, nd.left_id, cfg, gap);
        auto r_el = ui_compositor___render_dock_node(ws, tiles, nd.right_id, cfg, gap);
        return ui__Row(gap, static_cast<int64_t>(0LL), nd.h, nd.w, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ben::move(l_el), ben::move(r_el)));
      } else {
        if ((nd.kind == ben::String("split_v"))) {
          auto t_el = ui_compositor___render_dock_node(ws, tiles, nd.left_id, cfg, gap);
          auto b_el = ui_compositor___render_dock_node(ws, tiles, nd.right_id, cfg, gap);
          return ui__Column(gap, static_cast<int64_t>(0LL), nd.w, nd.h, static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ben::move(t_el), ben::move(b_el)));
        }
      }
    }
  }
  BEN_TRACE_LINE(305);
  return ui__Spacer(static_cast<int64_t>(1LL));
}

El ui_compositor___render_overview_view(const ArborAppState& st, int64_t vp_w, int64_t vp_h) {
  BEN_TRACE_FN("ui_compositor___render_overview_view", "src/ui_compositor.ben", 307);
  BEN_TRACE_LINE(308);
  auto fg = Color{static_cast<int64_t>(242LL), static_cast<int64_t>(244LL), static_cast<int64_t>(250LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(309);
  auto muted = Color{static_cast<int64_t>(156LL), static_cast<int64_t>(162LL), static_cast<int64_t>(176LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(312);
  ben::Array<El> ws_thumbs;
  BEN_TRACE_LINE(313);
  int64_t wi = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(314);
  while ((wi < __ben_field_or_len(st.workspaces))) {
    auto witem = st.workspaces[wi];
    auto is_cur = (wi == st.active_ws_idx);
    auto bd = Color{static_cast<int64_t>(66LL), static_cast<int64_t>(70LL), static_cast<int64_t>(80LL), static_cast<int64_t>(255LL)};
    auto bg = Color{static_cast<int64_t>(36LL), static_cast<int64_t>(39LL), static_cast<int64_t>(46LL), static_cast<int64_t>(240LL)};
    if (is_cur) {
      bd = Color{static_cast<int64_t>(127LL), static_cast<int64_t>(200LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)};
      bg = Color{static_cast<int64_t>(42LL), static_cast<int64_t>(52LL), static_cast<int64_t>(70LL), static_cast<int64_t>(250LL)};
    }
    int64_t cnt = static_cast<int64_t>(0LL);
    { auto __ben_iter = st.tiles;
    for (const auto& wt : __ben_iter) {
      if ((wt.workspace_id == witem.id)) {
        cnt += static_cast<int64_t>(1LL);
      }
    } }
    auto tc = ui__Card(static_cast<int64_t>(10LL), static_cast<int64_t>(4LL), static_cast<int64_t>(210LL), static_cast<int64_t>(66LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), bg, bd, (ben::String("ws:select:") + ben::to_str(wi)), ben::make_arr_or_tup(ui__Label(witem.name, static_cast<int64_t>(13LL), true, false, static_cast<int64_t>(186LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), fg, (ben::String("ws:select:") + ben::to_str(wi))), ui__Label((ben::to_str(cnt) + ben::String(" windows · ") + ben::to_str(witem.camera.zoom_pct) + ben::String("% (") + ben::to_str(witem.output_name) + ben::String(")")), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(186LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), muted, (ben::String("ws:select:") + ben::to_str(wi)))));
    ws_thumbs.push_back(tc);
    wi += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(333);
  auto ws_strip = ui__Row(static_cast<int64_t>(12LL), static_cast<int64_t>(0LL), static_cast<int64_t>(70LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ws_thumbs);
  BEN_TRACE_LINE(336);
  auto ws_cur = st.workspaces[st.active_ws_idx];
  BEN_TRACE_LINE(337);
  ben::Array<El> cards;
  BEN_TRACE_LINE(338);
  { auto __ben_iter = st.tiles;
  for (const auto& wt : __ben_iter) {
    if ((wt.workspace_id == ws_cur.id)) {
      auto is_f = (wt.id == ws_cur.dock_tree.focused_tile_id);
      auto bd = Color{static_cast<int64_t>(64LL), static_cast<int64_t>(68LL), static_cast<int64_t>(78LL), static_cast<int64_t>(255LL)};
      if (is_f) {
        bd = Color{static_cast<int64_t>(127LL), static_cast<int64_t>(200LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)};
      }
      auto geo_txt = (ben::to_str(wt.w) + ben::String("×") + ben::to_str(wt.h));
      if (wt.minimized) {
        geo_txt = ben::String("Minimized");
      } else {
        if (((wt.w <= static_cast<int64_t>(0LL)) || (wt.h <= static_cast<int64_t>(0LL)))) {
          geo_txt = ben::String("Tabbed");
        }
      }
      auto wcard = ui__Card(static_cast<int64_t>(12LL), static_cast<int64_t>(6LL), static_cast<int64_t>(278LL), static_cast<int64_t>(144LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), Color{static_cast<int64_t>(36LL), static_cast<int64_t>(39LL), static_cast<int64_t>(46LL), static_cast<int64_t>(236LL)}, bd, (ben::String("overview:pick:") + ben::to_str(wt.id)), ben::make_arr_or_tup(ui__Row(static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Button(ben::String(""), static_cast<int64_t>(10LL), static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(5LL), static_cast<int64_t>(0LL), true, false, true, true, Color{wt.accent_r, wt.accent_g, wt.accent_b, static_cast<int64_t>(255LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, (ben::String("overview:pick:") + ben::to_str(wt.id))), ui__Label(ui__ui_elide_text(wt.title, static_cast<int64_t>(12LL), true, static_cast<int64_t>(200LL), false), static_cast<int64_t>(12LL), true, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), fg, (ben::String("overview:pick:") + ben::to_str(wt.id))), ui__Button(ben::String("×"), static_cast<int64_t>(20LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(10LL), static_cast<int64_t>(11LL), true, false, true, true, Color{static_cast<int64_t>(196LL), static_cast<int64_t>(64LL), static_cast<int64_t>(78LL), static_cast<int64_t>(220LL)}, true, fg, (ben::String("tile:close:") + ben::to_str(wt.id))))), ui__Label(wt.app_id, static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(248LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), muted, ben::String("")), ui__Label((ben::String("Output: ") + ben::to_str(wt.output_name) + ben::String(" · ") + ben::to_str(geo_txt)), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(248LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), muted, ben::String("")), ui__Spacer(static_cast<int64_t>(1LL)), ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(26LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Button(ben::String("Focus & Exit Overview"), static_cast<int64_t>(156LL), static_cast<int64_t>(24LL), static_cast<int64_t>(8LL), static_cast<int64_t>(12LL), static_cast<int64_t>(11LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, (ben::String("overview:pick:") + ben::to_str(wt.id))), ui__Spacer(static_cast<int64_t>(1LL))))));
      cards.push_back(wcard);
    }
  } }
  BEN_TRACE_LINE(365);
  return ui__Column(static_cast<int64_t>(12LL), static_cast<int64_t>(6LL), vp_w, vp_h, static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Label(ben::String("Mission Control Overview (MonitorExpose)"), static_cast<int64_t>(15LL), true, false, static_cast<int64_t>(360LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), fg, ben::String("")), ben::move(ws_strip), ui__Divider(), ui__Flow(static_cast<int64_t>(12LL), static_cast<int64_t>(4LL), cards)));
}

El ui_compositor___render_sidebar(const ArborAppState& st) {
  BEN_TRACE_FN("ui_compositor___render_sidebar", "src/ui_compositor.ben", 372);
  BEN_TRACE_LINE(373);
  auto fg = Color{static_cast<int64_t>(238LL), static_cast<int64_t>(240LL), static_cast<int64_t>(246LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(374);
  auto muted = Color{static_cast<int64_t>(150LL), static_cast<int64_t>(156LL), static_cast<int64_t>(170LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(375);
  auto sb_bg = Color{static_cast<int64_t>(36LL), static_cast<int64_t>(38LL), static_cast<int64_t>(43LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(377);
  ben::Array<El> ws_items;
  BEN_TRACE_LINE(378);
  int64_t wi = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(379);
  while ((wi < __ben_field_or_len(st.workspaces))) {
    auto w = st.workspaces[wi];
    auto act = (wi == st.active_ws_idx);
    ws_items.push_back(ui__Button(w.name, static_cast<int64_t>(208LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(8LL), static_cast<int64_t>(12LL), true, act, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, (ben::String("ws:select:") + ben::to_str(wi))));
    wi += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(385);
  ben::Array<El> out_items;
  BEN_TRACE_LINE(386);
  { auto __ben_iter = st.cfg.outputs;
  for (const auto& o : __ben_iter) {
    out_items.push_back(ui__Row(static_cast<int64_t>(6LL), static_cast<int64_t>(2LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Button(ben::String(""), static_cast<int64_t>(8LL), static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), true, false, true, true, Color{static_cast<int64_t>(48LL), static_cast<int64_t>(209LL), static_cast<int64_t>(88LL), static_cast<int64_t>(255LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("overlay:close")), ui__Label((ben::to_str(o.name) + ben::String(" · ") + ben::to_str(o.mode)), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(190LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), fg, ben::String("")))));
  } }
  BEN_TRACE_LINE(392);
  auto ws_cur = st.workspaces[st.active_ws_idx];
  BEN_TRACE_LINE(393);
  ben::Array<El> tree_items;
  BEN_TRACE_LINE(394);
  { auto __ben_iter = st.tiles;
  for (const auto& wt : __ben_iter) {
    if ((wt.workspace_id == ws_cur.id)) {
      auto is_f = (wt.id == ws_cur.dock_tree.focused_tile_id);
      auto prefix = ben::String("  ");
      if (is_f) {
        prefix = ben::String("▸ ");
      }
      auto tag = ben::String("");
      if (wt.minimized) {
        tag = ben::String(" [min]");
      } else {
        if (wt.floating) {
          tag = ben::String(" [flt]");
        }
      }
      auto lbl = ui_compositor___elide_utf8((ben::to_str(prefix) + ben::String("#") + ben::to_str(wt.id) + ben::String(" ") + ben::to_str(wt.title) + ben::to_str(tag)), static_cast<int64_t>(11LL), is_f, static_cast<int64_t>(192LL), false);
      tree_items.push_back(ui__Button(lbl, static_cast<int64_t>(208LL), static_cast<int64_t>(24LL), static_cast<int64_t>(8LL), static_cast<int64_t>(7LL), static_cast<int64_t>(11LL), true, is_f, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, (ben::String("tile:focus:") + ben::to_str(wt.id))));
    }
  } }
  BEN_TRACE_LINE(408);
  ben::Array<El> sb_children = [&]() { auto _v0 = ui__Label(ben::String("WORKSPACES"), static_cast<int64_t>(10LL), true, false, static_cast<int64_t>(200LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), muted, ben::String("")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(411);
  { auto __ben_iter = ws_items;
  for (const auto& x : __ben_iter) {
    sb_children.push_back(x);
  } }
  BEN_TRACE_LINE(413);
  sb_children.push_back(ui__Divider());
  BEN_TRACE_LINE(414);
  sb_children.push_back(ui__Label((ben::String("OUTPUTS (") + ben::to_str(__ben_field_or_len(st.cfg.outputs)) + ben::String(")")), static_cast<int64_t>(10LL), true, false, static_cast<int64_t>(200LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), muted, ben::String("")));
  BEN_TRACE_LINE(415);
  { auto __ben_iter = out_items;
  for (const auto& x : __ben_iter) {
    sb_children.push_back(x);
  } }
  BEN_TRACE_LINE(417);
  sb_children.push_back(ui__Divider());
  BEN_TRACE_LINE(418);
  sb_children.push_back(ui__Label((ben::String("DOCK TREE (") + ben::to_str(__ben_field_or_len(ws_cur.dock_tree.nodes)) + ben::String(" nodes)")), static_cast<int64_t>(10LL), true, false, static_cast<int64_t>(200LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), muted, ben::String("")));
  BEN_TRACE_LINE(419);
  { auto __ben_iter = tree_items;
  for (const auto& x : __ben_iter) {
    sb_children.push_back(x);
  } }
  BEN_TRACE_LINE(421);
  sb_children.push_back(ui__Spacer(static_cast<int64_t>(1LL)));
  BEN_TRACE_LINE(422);
  sb_children.push_back(ui__Divider());
  BEN_TRACE_LINE(423);
  sb_children.push_back(ui__Label(ben::String("IPC & SESSION"), static_cast<int64_t>(10LL), true, false, static_cast<int64_t>(200LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), muted, ben::String("")));
  BEN_TRACE_LINE(424);
  sb_children.push_back(ui__Label(ben::String("ARBOR_SOCKET · wayland-1"), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(200LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), muted, ben::String("")));
  BEN_TRACE_LINE(425);
  sb_children.push_back(ui__Row(static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Button(ben::String("Save Session"), static_cast<int64_t>(102LL), static_cast<int64_t>(26LL), static_cast<int64_t>(8LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("menu:save_session")), ui__Button(ben::String("Portal UI"), static_cast<int64_t>(98LL), static_cast<int64_t>(26LL), static_cast<int64_t>(8LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("overlay:portal")))));
  BEN_TRACE_LINE(430);
  return ui__Column(static_cast<int64_t>(6LL), static_cast<int64_t>(12LL), static_cast<int64_t>(232LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), true, sb_bg, sb_children);
}

UiTree ui_compositor__arbor_build_ui(ArborAppState& st, int64_t win_w, int64_t win_h) {
  BEN_TRACE_FN("ui_compositor__arbor_build_ui", "src/ui_compositor.ben", 432);
  BEN_TRACE_LINE(433);
  auto bg = Color{static_cast<int64_t>(24LL), static_cast<int64_t>(25LL), static_cast<int64_t>(30LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(434);
  auto hdr_bg = Color{static_cast<int64_t>(34LL), static_cast<int64_t>(35LL), static_cast<int64_t>(40LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(435);
  auto sub_bg = Color{static_cast<int64_t>(30LL), static_cast<int64_t>(32LL), static_cast<int64_t>(37LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(436);
  auto div_c = Color{static_cast<int64_t>(54LL), static_cast<int64_t>(56LL), static_cast<int64_t>(64LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(437);
  auto fg = Color{static_cast<int64_t>(242LL), static_cast<int64_t>(244LL), static_cast<int64_t>(248LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(438);
  auto muted = Color{static_cast<int64_t>(154LL), static_cast<int64_t>(160LL), static_cast<int64_t>(174LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(440);
  auto ws_idx = st.active_ws_idx;
  BEN_TRACE_LINE(441);
  auto ws_cur = st.workspaces[ws_idx];
  BEN_TRACE_LINE(444);
  int64_t side_w = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(445);
  if (st.sidebar_open) {
    side_w = static_cast<int64_t>(233LL);
  }
  BEN_TRACE_LINE(447);
  int64_t notif_h = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(448);
  if (st.notif_open) {
    notif_h = static_cast<int64_t>(42LL);
  }
  BEN_TRACE_LINE(450);
  auto vp_w = ((win_w - side_w) - static_cast<int64_t>(28LL));
  BEN_TRACE_LINE(451);
  auto vp_h = ((((win_h - static_cast<int64_t>(48LL)) - static_cast<int64_t>(38LL)) - notif_h) - static_cast<int64_t>(32LL));
  BEN_TRACE_LINE(452);
  if ((vp_w < static_cast<int64_t>(320LL))) {
    vp_w = static_cast<int64_t>(320LL);
  }
  BEN_TRACE_LINE(454);
  if ((vp_h < static_cast<int64_t>(220LL))) {
    vp_h = static_cast<int64_t>(220LL);
  }
  BEN_TRACE_LINE(458);
  auto has_floating = false;
  BEN_TRACE_LINE(459);
  int64_t minimized_count = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(460);
  { auto __ben_iter = st.tiles;
  for (const auto& wt : __ben_iter) {
    if ((wt.workspace_id == ws_cur.id)) {
      if ((wt.floating && (!wt.minimized))) {
        has_floating = true;
      }
      if (wt.minimized) {
        minimized_count += static_cast<int64_t>(1LL);
      }
    }
  } }
  BEN_TRACE_LINE(466);
  auto main_vp_h = vp_h;
  BEN_TRACE_LINE(467);
  if ((has_floating || (minimized_count > static_cast<int64_t>(0LL)))) {
    main_vp_h = (vp_h - static_cast<int64_t>(42LL));
  }
  BEN_TRACE_LINE(469);
  if ((main_vp_h < static_cast<int64_t>(180LL))) {
    main_vp_h = static_cast<int64_t>(180LL);
  }
  BEN_TRACE_LINE(472);
  layout__dock_compute_layout(ws_cur, st.tiles, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), vp_w, main_vp_h, st.cfg.gaps);
  BEN_TRACE_LINE(473);
  st.workspaces.set(ws_idx, ws_cur);
  BEN_TRACE_LINE(476);
  auto sb_btn = ui__Button(ben::String("@icon:sidebar"), static_cast<int64_t>(32LL), static_cast<int64_t>(28LL), static_cast<int64_t>(4LL), static_cast<int64_t>(8LL), static_cast<int64_t>(12LL), true, st.sidebar_open, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("sidebar:toggle"));
  BEN_TRACE_LINE(477);
  auto title_lbl = ui__Label(ben::String("Arbor"), static_cast<int64_t>(15LL), true, false, static_cast<int64_t>(52LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), fg, ben::String("window:drag"));
  BEN_TRACE_LINE(479);
  ben::Array<El> ws_pills;
  BEN_TRACE_LINE(480);
  int64_t wi = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(481);
  while ((wi < __ben_field_or_len(st.workspaces))) {
    ws_pills.push_back(ui__Button((ben::String("WS ") + ben::to_str((wi + static_cast<int64_t>(1LL)))), static_cast<int64_t>(48LL), static_cast<int64_t>(26LL), static_cast<int64_t>(6LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, (wi == ws_idx), true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, (ben::String("ws:select:") + ben::to_str(wi))));
    wi += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(485);
  auto cam_follow = ui__Button(ben::String("Follow"), static_cast<int64_t>(58LL), static_cast<int64_t>(26LL), static_cast<int64_t>(6LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, ((ws_cur.camera.mode == ben::String("follow")) && (!st.overview_open)), true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("cam:mode:follow"));
  BEN_TRACE_LINE(486);
  auto cam_framed = ui__Button(ben::String("Framed"), static_cast<int64_t>(62LL), static_cast<int64_t>(26LL), static_cast<int64_t>(6LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, ((ws_cur.camera.mode == ben::String("framed")) && (!st.overview_open)), true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("cam:mode:framed"));
  BEN_TRACE_LINE(487);
  auto cam_all = ui__Button(ben::String("All"), static_cast<int64_t>(40LL), static_cast<int64_t>(26LL), static_cast<int64_t>(6LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, ((ws_cur.camera.mode == ben::String("show-all")) && (!st.overview_open)), true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("cam:mode:show-all"));
  BEN_TRACE_LINE(488);
  auto ov_btn = ui__Button(ben::String("Overview"), static_cast<int64_t>(74LL), static_cast<int64_t>(26LL), static_cast<int64_t>(6LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, st.overview_open, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("view:overview"));
  BEN_TRACE_LINE(490);
  auto z_out = ui__Button(ben::String("−"), static_cast<int64_t>(24LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), static_cast<int64_t>(13LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("cam:zoom_out"));
  BEN_TRACE_LINE(491);
  auto z_lbl = ui__Button((ben::to_str(ws_cur.camera.zoom_pct) + ben::String("%")), static_cast<int64_t>(48LL), static_cast<int64_t>(24LL), static_cast<int64_t>(4LL), static_cast<int64_t>(12LL), static_cast<int64_t>(11LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("cam:zoom_reset"));
  BEN_TRACE_LINE(492);
  auto z_in = ui__Button(ben::String("+"), static_cast<int64_t>(24LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), static_cast<int64_t>(13LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("cam:zoom_in"));
  BEN_TRACE_LINE(494);
  auto mru_btn = ui__Button(ben::String("Alt+Tab"), static_cast<int64_t>(66LL), static_cast<int64_t>(26LL), static_cast<int64_t>(6LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, st.mru_open, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("overlay:mru"));
  BEN_TRACE_LINE(495);
  auto key_btn = ui__Button(ben::String("Hotkeys"), static_cast<int64_t>(64LL), static_cast<int64_t>(26LL), static_cast<int64_t>(6LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, st.hotkey_open, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("overlay:hotkey"));
  BEN_TRACE_LINE(496);
  auto shot_btn = ui__Button(ben::String("Capture"), static_cast<int64_t>(62LL), static_cast<int64_t>(26LL), static_cast<int64_t>(6LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, st.screenshot_open, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("overlay:screenshot"));
  BEN_TRACE_LINE(497);
  auto menu_btn = ui__Button(ben::String("Menu ▾"), static_cast<int64_t>(68LL), static_cast<int64_t>(26LL), static_cast<int64_t>(8LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, st.menu_open, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("menu:toggle"));
  BEN_TRACE_LINE(499);
  ben::Array<El> hdr_children = ben::make_arr_or_tup(ben::move(sb_btn), ben::move(title_lbl));
  BEN_TRACE_LINE(500);
  { auto __ben_iter = ws_pills;
  for (const auto& wp : __ben_iter) {
    hdr_children.push_back(wp);
  } }
  BEN_TRACE_LINE(502);
  hdr_children.push_back(ui__Spacer(static_cast<int64_t>(1LL)));
  BEN_TRACE_LINE(503);
  hdr_children.push_back(ben::move(cam_follow));
  BEN_TRACE_LINE(504);
  hdr_children.push_back(ben::move(cam_framed));
  BEN_TRACE_LINE(505);
  hdr_children.push_back(ben::move(cam_all));
  BEN_TRACE_LINE(506);
  hdr_children.push_back(ben::move(ov_btn));
  BEN_TRACE_LINE(507);
  hdr_children.push_back(ben::move(z_out));
  BEN_TRACE_LINE(508);
  hdr_children.push_back(ben::move(z_lbl));
  BEN_TRACE_LINE(509);
  hdr_children.push_back(ben::move(z_in));
  BEN_TRACE_LINE(510);
  hdr_children.push_back(ui__Spacer(static_cast<int64_t>(1LL)));
  BEN_TRACE_LINE(511);
  hdr_children.push_back(ben::move(mru_btn));
  BEN_TRACE_LINE(512);
  hdr_children.push_back(ben::move(key_btn));
  BEN_TRACE_LINE(513);
  hdr_children.push_back(ben::move(shot_btn));
  BEN_TRACE_LINE(514);
  hdr_children.push_back(ben::move(menu_btn));
  BEN_TRACE_LINE(515);
  hdr_children.push_back(ui__ChromeButtons());
  BEN_TRACE_LINE(517);
  auto hdr = ui__Row(static_cast<int64_t>(6LL), static_cast<int64_t>(10LL), static_cast<int64_t>(48LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), true, hdr_bg, ben::String(""), hdr_children);
  BEN_TRACE_LINE(520);
  auto dock_bar = ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(10LL), static_cast<int64_t>(38LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), true, sub_bg, ben::String(""), ben::make_arr_or_tup(ui__Button(ben::String("+ Split H"), static_cast<int64_t>(76LL), static_cast<int64_t>(26LL), static_cast<int64_t>(8LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("dock:split_h")), ui__Button(ben::String("+ Split V"), static_cast<int64_t>(76LL), static_cast<int64_t>(26LL), static_cast<int64_t>(8LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("dock:split_v")), ui__Button(ben::String("+ Tab"), static_cast<int64_t>(60LL), static_cast<int64_t>(26LL), static_cast<int64_t>(8LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("dock:tab")), ui__Button(ben::String("Float"), static_cast<int64_t>(58LL), static_cast<int64_t>(26LL), static_cast<int64_t>(8LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("dock:float")), ui__Button(ben::String("Split −"), static_cast<int64_t>(62LL), static_cast<int64_t>(26LL), static_cast<int64_t>(8LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("dock:resize_dec")), ui__Button(ben::String("Split +"), static_cast<int64_t>(62LL), static_cast<int64_t>(26LL), static_cast<int64_t>(8LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("dock:resize_inc")), ui__Button(ben::String("Liquid Glass"), static_cast<int64_t>(94LL), static_cast<int64_t>(26LL), static_cast<int64_t>(8LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, st.cfg.glass.enabled, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("glass:toggle_global")), ui__Spacer(static_cast<int64_t>(1LL)), ui__Label(st.status_msg, static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), muted, ben::String("")), ui__Button(ben::String("Quit"), static_cast<int64_t>(54LL), static_cast<int64_t>(26LL), static_cast<int64_t>(8LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, false, true, true, Color{static_cast<int64_t>(165LL), static_cast<int64_t>(52LL), static_cast<int64_t>(64LL), static_cast<int64_t>(215LL)}, true, fg, ben::String("overlay:exit"))));
  BEN_TRACE_LINE(534);
  ben::Array<El> vp_children;
  BEN_TRACE_LINE(536);
  if (st.notif_open) {
    auto n_bd = Color{static_cast<int64_t>(100LL), static_cast<int64_t>(235LL), static_cast<int64_t>(120LL), static_cast<int64_t>(230LL)};
    if (st.notif_is_error) {
      n_bd = Color{static_cast<int64_t>(255LL), static_cast<int64_t>(82LL), static_cast<int64_t>(82LL), static_cast<int64_t>(235LL)};
    }
    auto n_banner = ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(8LL), static_cast<int64_t>(34LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(10LL), true, Color{static_cast<int64_t>(28LL), static_cast<int64_t>(31LL), static_cast<int64_t>(38LL), static_cast<int64_t>(240LL)}, ben::String("notif:dismiss"), ben::make_arr_or_tup(ui__Button(ben::String(""), static_cast<int64_t>(8LL), static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(4LL), static_cast<int64_t>(0LL), true, false, true, true, n_bd, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("notif:dismiss")), ui__Label(st.notif_text, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), fg, ben::String("notif:dismiss")), ui__Button(ben::String("Dismiss"), static_cast<int64_t>(68LL), static_cast<int64_t>(22LL), static_cast<int64_t>(8LL), static_cast<int64_t>(11LL), static_cast<int64_t>(11LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("notif:dismiss"))));
    vp_children.push_back(ben::move(n_banner));
  }
  BEN_TRACE_LINE(547);
  if (st.overview_open) {
    vp_children.push_back(ui_compositor___render_overview_view(st, vp_w, vp_h));
  } else {
    auto dock_el = ui_compositor___render_dock_node(ws_cur, st.tiles, ws_cur.dock_tree.root_id, st.cfg, st.cfg.gaps);
    vp_children.push_back(ben::move(dock_el));
    if ((has_floating || (minimized_count > static_cast<int64_t>(0LL)))) {
      ben::Array<El> tray_els = [&]() { auto _v0 = ui__Label(ben::String("Floating / Minimized:"), static_cast<int64_t>(11LL), true, false, static_cast<int64_t>(132LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), muted, ben::String("")); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
      { auto __ben_iter = st.tiles;
      for (const auto& wt : __ben_iter) {
        if (((wt.workspace_id == ws_cur.id) && (wt.floating || wt.minimized))) {
          auto lbl = wt.title;
          if (wt.minimized) {
            lbl = (ben::String("Restore: ") + ben::to_str(ui__ui_elide_text(wt.title, static_cast<int64_t>(11LL), false, static_cast<int64_t>(120LL), false)));
          } else {
            lbl = (ben::String("Float: ") + ben::to_str(ui__ui_elide_text(wt.title, static_cast<int64_t>(11LL), false, static_cast<int64_t>(120LL), false)));
          }
          tray_els.push_back(ui__Button(lbl, static_cast<int64_t>(168LL), static_cast<int64_t>(26LL), static_cast<int64_t>(8LL), static_cast<int64_t>(13LL), static_cast<int64_t>(11LL), true, (wt.id == ws_cur.dock_tree.focused_tile_id), true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, (ben::String("tile:restore:") + ben::to_str(wt.id))));
        }
      } }
      tray_els.push_back(ui__Spacer(static_cast<int64_t>(1LL)));
      vp_children.push_back(ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(6LL), static_cast<int64_t>(34LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(10LL), true, Color{static_cast<int64_t>(34LL), static_cast<int64_t>(37LL), static_cast<int64_t>(44LL), static_cast<int64_t>(225LL)}, ben::String(""), tray_els));
    }
  }
  BEN_TRACE_LINE(569);
  auto viewport = ui__Column(static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), true, bg, vp_children);
  BEN_TRACE_LINE(571);
  ben::Array<El> body_children;
  BEN_TRACE_LINE(572);
  if (st.sidebar_open) {
    body_children.push_back(ui_compositor___render_sidebar(st));
    body_children.push_back(ui__Column(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), true, div_c, {}));
  }
  BEN_TRACE_LINE(575);
  body_children.push_back(ben::move(viewport));
  BEN_TRACE_LINE(577);
  auto body = ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), body_children);
  BEN_TRACE_LINE(579);
  ben::Array<El> root_children = ben::make_arr_or_tup(ben::move(hdr), ui__Divider(), ben::move(dock_bar), ui__Divider(), ben::move(body));
  BEN_TRACE_LINE(588);
  if (st.menu_open) {
    root_children.push_back(ui_overlays__overlay_liquid_glass_menu(win_w, st));
  }
  BEN_TRACE_LINE(590);
  if (st.mru_open) {
    root_children.push_back(ui_overlays__overlay_mru_switcher(st));
  }
  BEN_TRACE_LINE(592);
  if (st.hotkey_open) {
    root_children.push_back(ui_overlays__overlay_hotkey_dialog(st));
  }
  BEN_TRACE_LINE(594);
  if (st.screenshot_open) {
    root_children.push_back(ui_overlays__overlay_screenshot_ui(st));
  }
  BEN_TRACE_LINE(596);
  if (st.portal_open) {
    root_children.push_back(ui_overlays__overlay_portal_dialog(st));
  }
  BEN_TRACE_LINE(598);
  if (st.exit_confirm_open) {
    root_children.push_back(ui_overlays__overlay_exit_confirm(st));
  }
  BEN_TRACE_LINE(601);
  auto root = ui__Column(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), true, bg, root_children);
  BEN_TRACE_LINE(602);
  return ui__ui_build_themed(root, ui__hearth_dark(), win_w, win_h);
}

void ui_compositor___close_all_overlays(ArborAppState& st) {
  BEN_TRACE_FN("ui_compositor___close_all_overlays", "src/ui_compositor.ben", 604);
  BEN_TRACE_LINE(605);
  st.menu_open = false;
  BEN_TRACE_LINE(606);
  st.mru_open = false;
  BEN_TRACE_LINE(607);
  st.hotkey_open = false;
  BEN_TRACE_LINE(608);
  st.exit_confirm_open = false;
  BEN_TRACE_LINE(609);
  st.screenshot_open = false;
  BEN_TRACE_LINE(610);
  st.portal_open = false;
}

void ui_compositor__arbor_dispatch_action(ArborAppState& st, const ben::String& act) {
  BEN_TRACE_FN("ui_compositor__arbor_dispatch_action", "src/ui_compositor.ben", 612);
  BEN_TRACE_LINE(613);
  if (act.empty()) {
    return;
  }
  BEN_TRACE_LINE(615);
  if ((act == ben::String("window:drag"))) {
    ui__ui_window_start_move();
    return;
  }
  BEN_TRACE_LINE(618);
  if ((act == ben::String("window:minimize"))) {
    ui__ui_window_minimize();
    return;
  }
  BEN_TRACE_LINE(621);
  if ((act == ben::String("window:maximize"))) {
    ui__ui_window_toggle_maximize();
    return;
  }
  BEN_TRACE_LINE(624);
  if ((act == ben::String("window:close"))) {
    st.should_quit = true;
    return;
  }
  BEN_TRACE_LINE(628);
  if ((act == ben::String("menu:close"))) {
    st.menu_open = false;
    return;
  }
  BEN_TRACE_LINE(631);
  if ((act == ben::String("menu:toggle"))) {
    st.menu_open = (!st.menu_open);
    return;
  }
  BEN_TRACE_LINE(634);
  if ((act == ben::String("overlay:close"))) {
    ui_compositor___close_all_overlays(st);
    return;
  }
  BEN_TRACE_LINE(637);
  if ((act == ben::String("notif:dismiss"))) {
    st.notif_open = false;
    return;
  }
  BEN_TRACE_LINE(641);
  if ((act == ben::String("sidebar:toggle"))) {
    st.sidebar_open = (!st.sidebar_open);
    return;
  }
  BEN_TRACE_LINE(644);
  if ((act == ben::String("view:overview"))) {
    ui_compositor___close_all_overlays(st);
    st.overview_open = (!st.overview_open);
    st.status_msg = (ben::String("Overview=") + ben::to_str(st.overview_open) + ben::String(" · Workspaces=") + ben::to_str(__ben_field_or_len(st.workspaces)));
    return;
  }
  BEN_TRACE_LINE(650);
  if (ben::str_starts_with(act, ben::String("ws:select:"))) {
    auto idx = string__parse_i64(ben::ben_slice(act, static_cast<int64_t>(10LL), static_cast<int64_t>(act.size())), static_cast<int64_t>(0LL));
    if (((idx >= static_cast<int64_t>(0LL)) && (idx < __ben_field_or_len(st.workspaces)))) {
      st.active_ws_idx = idx;
      st.status_msg = (ben::String("Switched to ") + ben::to_str(st.workspaces[idx].name));
    }
    return;
  }
  BEN_TRACE_LINE(657);
  if (ben::str_starts_with(act, ben::String("cam:mode:"))) {
    auto mode = ben::ben_slice(act, static_cast<int64_t>(9LL), static_cast<int64_t>(act.size()));
    st.overview_open = false;
    auto ws = st.workspaces[st.active_ws_idx];
    layout__camera_set_mode(ws.camera, mode);
    st.workspaces.set(st.active_ws_idx, ws);
    st.status_msg = (ben::String("Camera mode=") + ben::to_str(mode) + ben::String(" zoom=") + ben::to_str(ws.camera.zoom_pct) + ben::String("%"));
    return;
  }
  BEN_TRACE_LINE(665);
  if ((act == ben::String("cam:zoom_in"))) {
    auto ws = st.workspaces[st.active_ws_idx];
    layout__camera_zoom_in(ws.camera);
    st.workspaces.set(st.active_ws_idx, ws);
    st.status_msg = (ben::String("Camera zoom=") + ben::to_str(ws.camera.zoom_pct) + ben::String("%"));
    return;
  }
  BEN_TRACE_LINE(671);
  if ((act == ben::String("cam:zoom_out"))) {
    auto ws = st.workspaces[st.active_ws_idx];
    layout__camera_zoom_out(ws.camera);
    st.workspaces.set(st.active_ws_idx, ws);
    st.status_msg = (ben::String("Camera zoom=") + ben::to_str(ws.camera.zoom_pct) + ben::String("%"));
    return;
  }
  BEN_TRACE_LINE(677);
  if ((act == ben::String("cam:zoom_reset"))) {
    auto ws = st.workspaces[st.active_ws_idx];
    layout__camera_zoom_reset(ws.camera);
    st.workspaces.set(st.active_ws_idx, ws);
    st.status_msg = ben::String("Camera reset to follow 100%");
    return;
  }
  BEN_TRACE_LINE(684);
  if ((((act == ben::String("dock:split_h")) || (act == ben::String("dock:split_v"))) || (act == ben::String("dock:tab")))) {
    auto dir = ben::String("h");
    if ((act == ben::String("dock:split_v"))) {
      dir = ben::String("v");
    } else {
      if ((act == ben::String("dock:tab"))) {
        dir = ben::String("tab");
      }
    }
    auto ws = st.workspaces[st.active_ws_idx];
    auto nid = st.next_tile_id;
    (void)(layout__dock_split_focused(ws, st.tiles, st.next_tile_id, dir, ben::String("org.wezfurlong.wezterm"), (ben::String("Terminal #") + ben::to_str(nid))));
    st.workspaces.set(st.active_ws_idx, ws);
    st.status_msg = (ben::String("Docked new tile #") + ben::to_str(nid) + ben::String(" (") + ben::to_str(dir) + ben::String(")"));
    return;
  }
  BEN_TRACE_LINE(697);
  if ((act == ben::String("dock:resize_inc"))) {
    auto ws = st.workspaces[st.active_ws_idx];
    layout__dock_resize_focused(ws, static_cast<int64_t>(6LL));
    st.workspaces.set(st.active_ws_idx, ws);
    return;
  }
  BEN_TRACE_LINE(702);
  if ((act == ben::String("dock:resize_dec"))) {
    auto ws = st.workspaces[st.active_ws_idx];
    layout__dock_resize_focused(ws, (-static_cast<int64_t>(6LL)));
    st.workspaces.set(st.active_ws_idx, ws);
    return;
  }
  BEN_TRACE_LINE(708);
  if ((act == ben::String("dock:float"))) {
    auto ws = st.workspaces[st.active_ws_idx];
    auto ti = ui_compositor___find_tile_idx(st.tiles, ws.dock_tree.focused_tile_id);
    if ((ti >= static_cast<int64_t>(0LL))) {
      auto wt = st.tiles[ti];
      wt.floating = (!wt.floating);
      st.tiles.set(ti, wt);
      st.status_msg = (ben::String("Tile #") + ben::to_str(wt.id) + ben::String(" floating=") + ben::to_str(wt.floating));
    }
    return;
  }
  BEN_TRACE_LINE(718);
  if ((act == ben::String("dock:toggle_enable"))) {
    st.cfg.docking_enabled = (!st.cfg.docking_enabled);
    st.menu_open = false;
    return;
  }
  BEN_TRACE_LINE(722);
  if ((act == ben::String("glass:toggle_global"))) {
    st.cfg.glass.enabled = (!st.cfg.glass.enabled);
    st.menu_open = false;
    st.status_msg = (ben::String("Liquid Glass shaders=") + ben::to_str(st.cfg.glass.enabled));
    return;
  }
  BEN_TRACE_LINE(728);
  if (ben::str_starts_with(act, ben::String("tile:focus:"))) {
    auto tid = string__parse_i64(ben::ben_slice(act, static_cast<int64_t>(11LL), static_cast<int64_t>(act.size())), (-static_cast<int64_t>(1LL)));
    auto ws = st.workspaces[st.active_ws_idx];
    ws.dock_tree.focused_tile_id = ben::move(tid);
    st.workspaces.set(st.active_ws_idx, ws);
    return;
  }
  BEN_TRACE_LINE(734);
  if (ben::str_starts_with(act, ben::String("tile:tab:"))) {
    auto tid = string__parse_i64(ben::ben_slice(act, static_cast<int64_t>(9LL), static_cast<int64_t>(act.size())), (-static_cast<int64_t>(1LL)));
    auto ws = st.workspaces[st.active_ws_idx];
    layout__dock_select_tab(ws, tid);
    st.workspaces.set(st.active_ws_idx, ws);
    return;
  }
  BEN_TRACE_LINE(740);
  if (ben::str_starts_with(act, ben::String("tile:glass:"))) {
    auto tid = string__parse_i64(ben::ben_slice(act, static_cast<int64_t>(11LL), static_cast<int64_t>(act.size())), (-static_cast<int64_t>(1LL)));
    auto ti = ui_compositor___find_tile_idx(st.tiles, tid);
    if ((ti >= static_cast<int64_t>(0LL))) {
      auto wt = st.tiles[ti];
      wt.has_glass = (!wt.has_glass);
      st.tiles.set(ti, wt);
    }
    return;
  }
  BEN_TRACE_LINE(748);
  if (ben::str_starts_with(act, ben::String("tile:min:"))) {
    auto tid = string__parse_i64(ben::ben_slice(act, static_cast<int64_t>(9LL), static_cast<int64_t>(act.size())), (-static_cast<int64_t>(1LL)));
    auto ti = ui_compositor___find_tile_idx(st.tiles, tid);
    if ((ti >= static_cast<int64_t>(0LL))) {
      auto wt = st.tiles[ti];
      wt.minimized = true;
      wt.maximized = false;
      st.tiles.set(ti, wt);
      st.status_msg = (ben::String("Minimized #") + ben::to_str(tid));
    }
    return;
  }
  BEN_TRACE_LINE(758);
  if (ben::str_starts_with(act, ben::String("tile:max:"))) {
    auto tid = string__parse_i64(ben::ben_slice(act, static_cast<int64_t>(9LL), static_cast<int64_t>(act.size())), (-static_cast<int64_t>(1LL)));
    auto ti = ui_compositor___find_tile_idx(st.tiles, tid);
    if ((ti >= static_cast<int64_t>(0LL))) {
      auto wt = st.tiles[ti];
      wt.maximized = (!wt.maximized);
      st.tiles.set(ti, wt);
    }
    return;
  }
  BEN_TRACE_LINE(766);
  if (ben::str_starts_with(act, ben::String("tile:restore:"))) {
    auto tid = string__parse_i64(ben::ben_slice(act, static_cast<int64_t>(13LL), static_cast<int64_t>(act.size())), (-static_cast<int64_t>(1LL)));
    auto ti = ui_compositor___find_tile_idx(st.tiles, tid);
    if ((ti >= static_cast<int64_t>(0LL))) {
      auto wt = st.tiles[ti];
      wt.minimized = false;
      wt.floating = false;
      st.tiles.set(ti, wt);
      auto ws = st.workspaces[st.active_ws_idx];
      ws.dock_tree.focused_tile_id = ben::move(tid);
      st.workspaces.set(st.active_ws_idx, ws);
    }
    return;
  }
  BEN_TRACE_LINE(778);
  if (ben::str_starts_with(act, ben::String("tile:close:"))) {
    auto tid = string__parse_i64(ben::ben_slice(act, static_cast<int64_t>(11LL), static_cast<int64_t>(act.size())), (-static_cast<int64_t>(1LL)));
    auto ti = ui_compositor___find_tile_idx(st.tiles, tid);
    if (((ti >= static_cast<int64_t>(0LL)) && (__ben_field_or_len(st.tiles) > static_cast<int64_t>(1LL)))) {
      auto wt = st.tiles[ti];
      wt.minimized = true;
      st.tiles.set(ti, wt);
      st.status_msg = (ben::String("Closed tile #") + ben::to_str(tid));
    }
    return;
  }
  BEN_TRACE_LINE(787);
  if (ben::str_starts_with(act, ben::String("overview:pick:"))) {
    auto tid = string__parse_i64(ben::ben_slice(act, static_cast<int64_t>(14LL), static_cast<int64_t>(act.size())), (-static_cast<int64_t>(1LL)));
    auto ws = st.workspaces[st.active_ws_idx];
    layout__dock_select_tab(ws, tid);
    st.workspaces.set(st.active_ws_idx, ws);
    st.overview_open = false;
    return;
  }
  BEN_TRACE_LINE(795);
  if ((act == ben::String("overlay:mru"))) {
    auto was = st.mru_open;
    ui_compositor___close_all_overlays(st);
    st.mru_open = (!was);
    return;
  }
  BEN_TRACE_LINE(800);
  if ((act == ben::String("overlay:hotkey"))) {
    auto was = st.hotkey_open;
    ui_compositor___close_all_overlays(st);
    st.hotkey_open = (!was);
    return;
  }
  BEN_TRACE_LINE(805);
  if ((act == ben::String("overlay:screenshot"))) {
    auto was = st.screenshot_open;
    ui_compositor___close_all_overlays(st);
    st.screenshot_open = (!was);
    return;
  }
  BEN_TRACE_LINE(810);
  if ((act == ben::String("overlay:portal"))) {
    auto was = st.portal_open;
    ui_compositor___close_all_overlays(st);
    st.portal_open = (!was);
    return;
  }
  BEN_TRACE_LINE(815);
  if ((act == ben::String("overlay:exit"))) {
    ui_compositor___close_all_overlays(st);
    st.exit_confirm_open = true;
    return;
  }
  BEN_TRACE_LINE(819);
  if ((act == ben::String("exit:confirm"))) {
    st.should_quit = true;
    return;
  }
  BEN_TRACE_LINE(823);
  if ((act == ben::String("mru:next"))) {
    st.mru_idx += static_cast<int64_t>(1LL);
    return;
  }
  BEN_TRACE_LINE(826);
  if ((act == ben::String("mru:prev"))) {
    if ((st.mru_idx > static_cast<int64_t>(0LL))) {
      st.mru_idx -= static_cast<int64_t>(1LL);
    }
    return;
  }
  BEN_TRACE_LINE(830);
  if (ben::str_starts_with(act, ben::String("mru:scope:"))) {
    st.mru_scope = ben::ben_slice(act, static_cast<int64_t>(10LL), static_cast<int64_t>(act.size()));
    st.mru_idx = static_cast<int64_t>(0LL);
    return;
  }
  BEN_TRACE_LINE(834);
  if (ben::str_starts_with(act, ben::String("mru:pick:"))) {
    auto tid = string__parse_i64(ben::ben_slice(act, static_cast<int64_t>(9LL), static_cast<int64_t>(act.size())), (-static_cast<int64_t>(1LL)));
    auto ti = ui_compositor___find_tile_idx(st.tiles, tid);
    if ((ti >= static_cast<int64_t>(0LL))) {
      auto wid = st.tiles[ti].workspace_id;
      int64_t wi = static_cast<int64_t>(0LL);
      while ((wi < __ben_field_or_len(st.workspaces))) {
        if ((st.workspaces[wi].id == wid)) {
          st.active_ws_idx = wi;
          auto ws = st.workspaces[wi];
          layout__dock_select_tab(ws, tid);
          st.workspaces.set(wi, ws);
          break;
        }
        wi += static_cast<int64_t>(1LL);
      }
    }
    st.mru_open = false;
    return;
  }
  BEN_TRACE_LINE(850);
  if ((act == ben::String("mru:confirm"))) {
    auto ws_cur = st.workspaces[st.active_ws_idx];
    ben::Array<WindowTile> filtered;
    { auto __ben_iter = st.tiles;
    for (const auto& wt : __ben_iter) {
      if (((st.mru_scope == ben::String("workspace")) && (wt.workspace_id != ws_cur.id))) {
        continue;
      }
      if (((st.mru_scope == ben::String("output")) && (wt.output_name != ws_cur.output_name))) {
        continue;
      }
      filtered.push_back(wt);
    } }
    if ((__ben_field_or_len(filtered) > static_cast<int64_t>(0LL))) {
      auto idx = (st.mru_idx % __ben_field_or_len(filtered));
      auto tid = filtered[idx].id;
      ui_compositor__arbor_dispatch_action(st, (ben::String("mru:pick:") + ben::to_str(tid)));
    }
    return;
  }
  BEN_TRACE_LINE(865);
  if ((act == ben::String("screenshot:toggle_ptr"))) {
    st.screenshot_show_pointer = (!st.screenshot_show_pointer);
    return;
  }
  BEN_TRACE_LINE(868);
  if ((act == ben::String("screenshot:save"))) {
    st.screenshot_open = false;
    st.notif_open = true;
    st.notif_is_error = false;
    st.notif_text = (ben::String("Screenshot saved (") + ben::to_str(st.cfg.screenshot_path) + ben::String(")"));
    return;
  }
  BEN_TRACE_LINE(875);
  if (ben::str_starts_with(act, ben::String("portal:choice:"))) {
    st.portal_choice = string__parse_i64(ben::ben_slice(act, static_cast<int64_t>(14LL), static_cast<int64_t>(act.size())), static_cast<int64_t>(0LL));
    return;
  }
  BEN_TRACE_LINE(878);
  if ((act == ben::String("portal:remember"))) {
    st.portal_remember = (!st.portal_remember);
    return;
  }
  BEN_TRACE_LINE(881);
  if ((act == ben::String("portal:allow"))) {
    st.portal_open = false;
    st.notif_open = true;
    st.notif_is_error = false;
    st.notif_text = (ben::String("Portal ScreenCast permission granted (choice #") + ben::to_str((st.portal_choice + static_cast<int64_t>(1LL))) + ben::String(")"));
    return;
  }
  BEN_TRACE_LINE(888);
  if ((act == ben::String("menu:reload_cfg"))) {
    auto res = config__arbor_load_active_config(st.cfg.source_path);
    st.cfg = res.config;
    st.menu_open = false;
    st.notif_open = true;
    st.notif_is_error = (!res.ok);
    if (res.ok) {
      st.notif_text = (ben::String("Reloaded ") + ben::to_str(res.config.source_path));
    } else {
      st.notif_text = (ben::String("Reload failed: ") + ben::to_str(ben::RsValue::field_or_error(res)));
    }
    return;
  }
  BEN_TRACE_LINE(900);
  if ((act == ben::String("menu:save_session"))) {
    auto ok = session__session_save_to_disk(st.workspaces, st.tiles);
    st.menu_open = false;
    st.notif_open = true;
    st.notif_is_error = (!ok);
    if (ok) {
      st.notif_text = (ben::String("Saved session to ") + ben::to_str(session__session_file_path()));
    } else {
      st.notif_text = ben::String("Failed to save session.json");
    }
    return;
  }
}

void ui_compositor__arbor_handle_key(ArborAppState& st, int64_t kc, const ben::String& ch) {
  BEN_TRACE_FN("ui_compositor__arbor_handle_key", "src/ui_compositor.ben", 911);
  BEN_TRACE_LINE(912);
  if ((kc == static_cast<int64_t>(1LL))) {
    if ((((((st.menu_open || st.mru_open) || st.hotkey_open) || st.exit_confirm_open) || st.screenshot_open) || st.portal_open)) {
      ui_compositor___close_all_overlays(st);
    } else {
      if (st.overview_open) {
        st.overview_open = false;
      }
    }
    return;
  }
  BEN_TRACE_LINE(919);
  if (((kc == static_cast<int64_t>(15LL)) && st.mru_open)) {
    ui_compositor__arbor_dispatch_action(st, ben::String("mru:next"));
    return;
  }
  BEN_TRACE_LINE(923);
  if ((kc == static_cast<int64_t>(28LL))) {
    if (st.exit_confirm_open) {
      st.should_quit = true;
    } else {
      if (st.mru_open) {
        ui_compositor__arbor_dispatch_action(st, ben::String("mru:confirm"));
      } else {
        if (st.portal_open) {
          ui_compositor__arbor_dispatch_action(st, ben::String("portal:allow"));
        }
      }
    }
    return;
  }
  BEN_TRACE_LINE(932);
  if (((ch == ben::String("p")) || (ch == ben::String("P")))) {
    if (st.screenshot_open) {
      st.screenshot_show_pointer = (!st.screenshot_show_pointer);
    }
    return;
  }
  BEN_TRACE_LINE(936);
  if ((ch == ben::String(" "))) {
    if (st.screenshot_open) {
      ui_compositor__arbor_dispatch_action(st, ben::String("screenshot:save"));
    }
    return;
  }
  BEN_TRACE_LINE(940);
  if ((ch == ben::String("?"))) {
    ui_compositor__arbor_dispatch_action(st, ben::String("overlay:hotkey"));
    return;
  }
}

