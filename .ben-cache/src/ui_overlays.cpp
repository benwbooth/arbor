#include "ben_common.hpp"

El ui_overlays___center_modal(const El& card, int64_t card_h) {
  BEN_TRACE_FN("ui_overlays___center_modal", "src/ui_overlays.ben", 32);
  BEN_TRACE_LINE(33);
  auto mid = ui__Row(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), card_h, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), card, ui__Spacer(static_cast<int64_t>(1LL))));
  BEN_TRACE_LINE(38);
  auto col = ui__Column(static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ben::move(mid), ui__Spacer(static_cast<int64_t>(1LL))));
  BEN_TRACE_LINE(43);
  return ui__Sheet([&]() { auto _v0 = ben::move(col); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
}

El ui_overlays__overlay_hotkey_dialog(const ArborAppState& st) {
  BEN_TRACE_FN("ui_overlays__overlay_hotkey_dialog", "src/ui_overlays.ben", 45);
  BEN_TRACE_LINE(47);
  auto sky_border = Color{static_cast<int64_t>(128LL), static_cast<int64_t>(204LL), static_cast<int64_t>(255LL), static_cast<int64_t>(235LL)};
  BEN_TRACE_LINE(48);
  auto glass_bg = Color{static_cast<int64_t>(24LL), static_cast<int64_t>(26LL), static_cast<int64_t>(32LL), static_cast<int64_t>(244LL)};
  BEN_TRACE_LINE(49);
  auto key_bg = Color{static_cast<int64_t>(44LL), static_cast<int64_t>(48LL), static_cast<int64_t>(58LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(50);
  auto key_bd = Color{static_cast<int64_t>(86LL), static_cast<int64_t>(92LL), static_cast<int64_t>(108LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(51);
  auto fg = Color{static_cast<int64_t>(245LL), static_cast<int64_t>(247LL), static_cast<int64_t>(252LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(52);
  auto muted = Color{static_cast<int64_t>(175LL), static_cast<int64_t>(182LL), static_cast<int64_t>(196LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(54);
  ben::Array<El> rows;
  BEN_TRACE_LINE(55);
  int64_t count = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(56);
  { auto __ben_iter = st.cfg.binds;
  for (const auto& b : __ben_iter) {
    if ((count >= static_cast<int64_t>(10LL))) {
      break;
    }
    auto desc = b.overlay_title;
    if (desc.empty()) {
      desc = b.action;
    }
    auto k_pill = ui__Button(b.key, static_cast<int64_t>(184LL), static_cast<int64_t>(26LL), static_cast<int64_t>(8LL), static_cast<int64_t>(6LL), static_cast<int64_t>(11LL), true, false, true, true, key_bg, true, Color{static_cast<int64_t>(140LL), static_cast<int64_t>(212LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)}, ben::String("overlay:close"));
    auto d_lbl = ui__Label(desc, static_cast<int64_t>(13LL), false, false, static_cast<int64_t>(326LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), fg, ben::String(""));
    rows.push_back(ui__Row(static_cast<int64_t>(14LL), static_cast<int64_t>(2LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(k_pill, d_lbl)));
    count += static_cast<int64_t>(1LL);
  } }
  BEN_TRACE_LINE(67);
  auto hdr = ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(32LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(ben::String("Important Hotkeys"), static_cast<int64_t>(17LL), true, false, static_cast<int64_t>(340LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), fg, ben::String("")), ui__Spacer(static_cast<int64_t>(1LL)), ui__Button(ben::String("Close (Esc)"), static_cast<int64_t>(96LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(12LL), true, false, true, true, Color{static_cast<int64_t>(52LL), static_cast<int64_t>(56LL), static_cast<int64_t>(64LL), static_cast<int64_t>(255LL)}, true, fg, ben::String("overlay:close"))));
  BEN_TRACE_LINE(73);
  ben::Array<El> children = ben::make_arr_or_tup(ben::move(hdr), ui__Divider());
  BEN_TRACE_LINE(74);
  { auto __ben_iter = rows;
  for (const auto& r : __ben_iter) {
    children.push_back(r);
  } }
  BEN_TRACE_LINE(76);
  children.push_back(ui__Label((ben::String("Loaded from ") + ben::to_str(st.cfg.source_path)), static_cast<int64_t>(11LL), false, false, static_cast<int64_t>(520LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), muted, ben::String("")));
  BEN_TRACE_LINE(78);
  auto card_h = (static_cast<int64_t>(112LL) + (count * static_cast<int64_t>(34LL)));
  BEN_TRACE_LINE(79);
  auto card = ui__Card(static_cast<int64_t>(18LL), static_cast<int64_t>(6LL), static_cast<int64_t>(580LL), card_h, static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), glass_bg, sky_border, ben::String(""), children);
  BEN_TRACE_LINE(80);
  return ui_overlays___center_modal(card, card_h);
}

El ui_overlays__overlay_exit_confirm(const ArborAppState& st) {
  BEN_TRACE_FN("ui_overlays__overlay_exit_confirm", "src/ui_overlays.ben", 82);
  BEN_TRACE_LINE(84);
  auto red_border = Color{static_cast<int64_t>(255LL), static_cast<int64_t>(76LL), static_cast<int64_t>(76LL), static_cast<int64_t>(245LL)};
  BEN_TRACE_LINE(85);
  auto glass_bg = Color{static_cast<int64_t>(26LL), static_cast<int64_t>(26LL), static_cast<int64_t>(30LL), static_cast<int64_t>(245LL)};
  BEN_TRACE_LINE(86);
  auto fg = Color{static_cast<int64_t>(248LL), static_cast<int64_t>(248LL), static_cast<int64_t>(250LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(87);
  auto muted = Color{static_cast<int64_t>(185LL), static_cast<int64_t>(188LL), static_cast<int64_t>(196LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(89);
  auto title = ui__Label(ben::String("Are you sure you want to exit arbor?"), static_cast<int64_t>(17LL), true, false, static_cast<int64_t>(380LL), static_cast<int64_t>(26LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), fg, ben::String(""));
  BEN_TRACE_LINE(90);
  auto sub = ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(4LL), static_cast<int64_t>(30LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ui__Label(ben::String("Press"), static_cast<int64_t>(13LL), false, false, static_cast<int64_t>(42LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), muted, ben::String("")), ui__Button(ben::String("Enter"), static_cast<int64_t>(62LL), static_cast<int64_t>(24LL), static_cast<int64_t>(6LL), static_cast<int64_t>(6LL), static_cast<int64_t>(12LL), true, false, true, true, Color{static_cast<int64_t>(44LL), static_cast<int64_t>(46LL), static_cast<int64_t>(52LL), static_cast<int64_t>(255LL)}, true, fg, ben::String("exit:confirm")), ui__Label(ben::String("to confirm."), static_cast<int64_t>(13LL), false, false, static_cast<int64_t>(84LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), muted, ben::String("")), ui__Spacer(static_cast<int64_t>(1LL))));
  BEN_TRACE_LINE(97);
  auto btns = ui__Row(static_cast<int64_t>(12LL), static_cast<int64_t>(4LL), static_cast<int64_t>(36LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ui__Button(ben::String("Cancel"), static_cast<int64_t>(106LL), static_cast<int64_t>(32LL), static_cast<int64_t>(12LL), static_cast<int64_t>(16LL), static_cast<int64_t>(13LL), true, false, true, true, Color{static_cast<int64_t>(56LL), static_cast<int64_t>(58LL), static_cast<int64_t>(64LL), static_cast<int64_t>(255LL)}, true, fg, ben::String("overlay:close")), ui__Button(ben::String("Exit Arbor"), static_cast<int64_t>(116LL), static_cast<int64_t>(32LL), static_cast<int64_t>(12LL), static_cast<int64_t>(16LL), static_cast<int64_t>(13LL), true, true, true, true, Color{static_cast<int64_t>(218LL), static_cast<int64_t>(68LL), static_cast<int64_t>(83LL), static_cast<int64_t>(255LL)}, true, fg, ben::String("exit:confirm")), ui__Spacer(static_cast<int64_t>(1LL))));
  BEN_TRACE_LINE(104);
  auto card = ui__Card(static_cast<int64_t>(22LL), static_cast<int64_t>(12LL), static_cast<int64_t>(440LL), static_cast<int64_t>(168LL), static_cast<int64_t>(0LL), static_cast<int64_t>(14LL), glass_bg, red_border, ben::String(""), ben::make_arr_or_tup(ben::move(title), ben::move(sub), ben::move(btns)));
  BEN_TRACE_LINE(105);
  return ui_overlays___center_modal(card, static_cast<int64_t>(168LL));
}

El ui_overlays__overlay_mru_switcher(const ArborAppState& st) {
  BEN_TRACE_FN("ui_overlays__overlay_mru_switcher", "src/ui_overlays.ben", 107);
  BEN_TRACE_LINE(109);
  auto glass_bg = Color{static_cast<int64_t>(26LL), static_cast<int64_t>(28LL), static_cast<int64_t>(34LL), static_cast<int64_t>(232LL)};
  BEN_TRACE_LINE(110);
  auto glass_rim = Color{static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(48LL)};
  BEN_TRACE_LINE(111);
  auto fg = Color{static_cast<int64_t>(244LL), static_cast<int64_t>(246LL), static_cast<int64_t>(250LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(112);
  auto muted = Color{static_cast<int64_t>(162LL), static_cast<int64_t>(168LL), static_cast<int64_t>(180LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(113);
  auto accent = Color{static_cast<int64_t>(10LL), static_cast<int64_t>(132LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(115);
  auto ws_cur = st.workspaces[st.active_ws_idx];
  BEN_TRACE_LINE(116);
  ben::Array<WindowTile> filtered;
  BEN_TRACE_LINE(117);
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
  BEN_TRACE_LINE(124);
  ben::Array<El> thumbs;
  BEN_TRACE_LINE(125);
  int64_t ti = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(126);
  while (((ti < __ben_field_or_len(filtered)) && (ti < static_cast<int64_t>(4LL)))) {
    auto wt = filtered[ti];
    auto is_sel = (ti == (st.mru_idx % __ben_field_or_len(filtered)));
    auto bd = Color{static_cast<int64_t>(70LL), static_cast<int64_t>(74LL), static_cast<int64_t>(84LL), static_cast<int64_t>(220LL)};
    auto bg = Color{static_cast<int64_t>(36LL), static_cast<int64_t>(39LL), static_cast<int64_t>(46LL), static_cast<int64_t>(240LL)};
    if (is_sel) {
      bd = Color{static_cast<int64_t>(127LL), static_cast<int64_t>(200LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)};
      bg = Color{static_cast<int64_t>(44LL), static_cast<int64_t>(52LL), static_cast<int64_t>(68LL), static_cast<int64_t>(250LL)};
    }
    auto dot = ui__Button(ben::String(""), static_cast<int64_t>(10LL), static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(5LL), static_cast<int64_t>(0LL), true, false, true, true, Color{wt.accent_r, wt.accent_g, wt.accent_b, static_cast<int64_t>(255LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, (ben::String("mru:pick:") + ben::to_str(wt.id)));
    auto t_hdr = ui__Row(static_cast<int64_t>(6LL), static_cast<int64_t>(0LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(dot, ui__Label((ben::String("WS ") + ben::to_str(wt.workspace_id)), static_cast<int64_t>(11LL), true, false, static_cast<int64_t>(60LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), muted, ben::String(""))));
    auto t_title = ui__Label(ui__ui_elide_text(wt.title, static_cast<int64_t>(12LL), is_sel, static_cast<int64_t>(144LL), false), static_cast<int64_t>(12LL), is_sel, false, static_cast<int64_t>(146LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), fg, (ben::String("mru:pick:") + ben::to_str(wt.id)));
    auto t_app = ui__Label(ui__ui_elide_text(wt.app_id, static_cast<int64_t>(10LL), false, static_cast<int64_t>(144LL), false), static_cast<int64_t>(10LL), false, false, static_cast<int64_t>(146LL), static_cast<int64_t>(16LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), muted, (ben::String("mru:pick:") + ben::to_str(wt.id)));
    auto t_card = ui__Card(static_cast<int64_t>(10LL), static_cast<int64_t>(6LL), static_cast<int64_t>(168LL), static_cast<int64_t>(108LL), static_cast<int64_t>(0LL), static_cast<int64_t>(10LL), bg, bd, (ben::String("mru:pick:") + ben::to_str(wt.id)), ben::make_arr_or_tup(t_hdr, t_title, t_app));
    thumbs.push_back(t_card);
    ti += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(145);
  auto scope_row = ui__Row(static_cast<int64_t>(8LL), static_cast<int64_t>(0LL), static_cast<int64_t>(30LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(ben::String("Window Switcher (Alt+Tab)"), static_cast<int64_t>(15LL), true, false, static_cast<int64_t>(220LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), fg, ben::String("")), ui__Spacer(static_cast<int64_t>(1LL)), ui__Button(ben::String("All"), static_cast<int64_t>(58LL), static_cast<int64_t>(26LL), static_cast<int64_t>(8LL), static_cast<int64_t>(13LL), static_cast<int64_t>(12LL), true, (st.mru_scope == ben::String("all")), true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("mru:scope:all")), ui__Button(ben::String("Workspace"), static_cast<int64_t>(90LL), static_cast<int64_t>(26LL), static_cast<int64_t>(8LL), static_cast<int64_t>(13LL), static_cast<int64_t>(12LL), true, (st.mru_scope == ben::String("workspace")), true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("mru:scope:workspace")), ui__Button(ben::String("Output"), static_cast<int64_t>(72LL), static_cast<int64_t>(26LL), static_cast<int64_t>(8LL), static_cast<int64_t>(13LL), static_cast<int64_t>(12LL), true, (st.mru_scope == ben::String("output")), true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("mru:scope:output"))));
  BEN_TRACE_LINE(153);
  auto strip = ui__Row(static_cast<int64_t>(12LL), static_cast<int64_t>(6LL), static_cast<int64_t>(120LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), thumbs);
  BEN_TRACE_LINE(155);
  auto foot = ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(0LL), static_cast<int64_t>(32LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Button(ben::String("Prev"), static_cast<int64_t>(76LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(12LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("mru:prev")), ui__Button(ben::String("Next"), static_cast<int64_t>(76LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(12LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("mru:next")), ui__Spacer(static_cast<int64_t>(1LL)), ui__Button(ben::String("Cancel"), static_cast<int64_t>(84LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(12LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("overlay:close")), ui__Button(ben::String("Focus Selected"), static_cast<int64_t>(124LL), static_cast<int64_t>(28LL), static_cast<int64_t>(10LL), static_cast<int64_t>(14LL), static_cast<int64_t>(12LL), true, true, true, true, accent, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("mru:confirm"))));
  BEN_TRACE_LINE(163);
  auto card = ui__Card(static_cast<int64_t>(18LL), static_cast<int64_t>(12LL), static_cast<int64_t>(768LL), static_cast<int64_t>(250LL), static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), glass_bg, glass_rim, ben::String(""), ben::make_arr_or_tup(ben::move(scope_row), ben::move(strip), ben::move(foot)));
  BEN_TRACE_LINE(164);
  return ui_overlays___center_modal(card, static_cast<int64_t>(250LL));
}

El ui_overlays__overlay_screenshot_ui(const ArborAppState& st) {
  BEN_TRACE_FN("ui_overlays__overlay_screenshot_ui", "src/ui_overlays.ben", 166);
  BEN_TRACE_LINE(168);
  auto glass_bg = Color{static_cast<int64_t>(24LL), static_cast<int64_t>(27LL), static_cast<int64_t>(34LL), static_cast<int64_t>(230LL)};
  BEN_TRACE_LINE(169);
  auto sel_bd = Color{static_cast<int64_t>(127LL), static_cast<int64_t>(200LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(170);
  auto fg = Color{static_cast<int64_t>(244LL), static_cast<int64_t>(246LL), static_cast<int64_t>(250LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(171);
  auto muted = Color{static_cast<int64_t>(170LL), static_cast<int64_t>(178LL), static_cast<int64_t>(192LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(173);
  auto ptr_lbl = ben::String("Pointer: Hidden (P)");
  BEN_TRACE_LINE(174);
  if (st.screenshot_show_pointer) {
    ptr_lbl = ben::String("Pointer: Visible (P)");
  }
  BEN_TRACE_LINE(177);
  auto out_name = ben::String("headless-1");
  BEN_TRACE_LINE(178);
  if ((__ben_field_or_len(st.cfg.outputs) > static_cast<int64_t>(0LL))) {
    out_name = ben::get_idx<0>(st.cfg.outputs).name;
  }
  BEN_TRACE_LINE(180);
  auto region_box = ui__Card(static_cast<int64_t>(16LL), static_cast<int64_t>(8LL), static_cast<int64_t>(460LL), static_cast<int64_t>(130LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), Color{static_cast<int64_t>(36LL), static_cast<int64_t>(46LL), static_cast<int64_t>(62LL), static_cast<int64_t>(140LL)}, sel_bd, ben::String(""), ben::make_arr_or_tup(ui__Label((ben::String("Selected Capture Region · 1280 x 720 · ") + ben::to_str(out_name)), static_cast<int64_t>(13LL), true, false, static_cast<int64_t>(420LL), static_cast<int64_t>(20LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), sel_bd, ben::String("")), ui__Label((ben::String("Press Space to save screenshot to ") + ben::to_str(st.cfg.screenshot_path)), static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(420LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), fg, ben::String("")), ui__Label(ptr_lbl, static_cast<int64_t>(12LL), false, false, static_cast<int64_t>(420LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), muted, ben::String(""))));
  BEN_TRACE_LINE(186);
  auto btns = ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(4LL), static_cast<int64_t>(34LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Button(ben::String("Toggle Pointer (P)"), static_cast<int64_t>(142LL), static_cast<int64_t>(30LL), static_cast<int64_t>(10LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("screenshot:toggle_ptr")), ui__Spacer(static_cast<int64_t>(1LL)), ui__Button(ben::String("Cancel (Esc)"), static_cast<int64_t>(102LL), static_cast<int64_t>(30LL), static_cast<int64_t>(10LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("overlay:close")), ui__Button(ben::String("Save Screenshot"), static_cast<int64_t>(136LL), static_cast<int64_t>(30LL), static_cast<int64_t>(10LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("screenshot:save"))));
  BEN_TRACE_LINE(193);
  auto card = ui__Card(static_cast<int64_t>(18LL), static_cast<int64_t>(12LL), static_cast<int64_t>(520LL), static_cast<int64_t>(248LL), static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), glass_bg, Color{static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(48LL)}, ben::String(""), ben::make_arr_or_tup(ui__Label(ben::String("Screenshot Capture (ScreenshotUi)"), static_cast<int64_t>(16LL), true, false, static_cast<int64_t>(460LL), static_cast<int64_t>(22LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), fg, ben::String("")), ben::move(region_box), ben::move(btns)));
  BEN_TRACE_LINE(198);
  return ui_overlays___center_modal(card, static_cast<int64_t>(248LL));
}

El ui_overlays__overlay_portal_dialog(const ArborAppState& st) {
  BEN_TRACE_FN("ui_overlays__overlay_portal_dialog", "src/ui_overlays.ben", 200);
  BEN_TRACE_LINE(202);
  auto glass_bg = Color{static_cast<int64_t>(28LL), static_cast<int64_t>(30LL), static_cast<int64_t>(36LL), static_cast<int64_t>(238LL)};
  BEN_TRACE_LINE(203);
  auto glass_rim = Color{static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(50LL)};
  BEN_TRACE_LINE(204);
  auto fg = Color{static_cast<int64_t>(245LL), static_cast<int64_t>(247LL), static_cast<int64_t>(252LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(205);
  auto muted = Color{static_cast<int64_t>(168LL), static_cast<int64_t>(174LL), static_cast<int64_t>(186LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(207);
  auto out_desc = ben::String("headless-1 · 1920x1080");
  BEN_TRACE_LINE(208);
  if ((__ben_field_or_len(st.cfg.outputs) > static_cast<int64_t>(0LL))) {
    out_desc = (ben::to_str(ben::get_idx<0>(st.cfg.outputs).name) + ben::String(" · ") + ben::to_str(ben::get_idx<0>(st.cfg.outputs).mode));
  }
  BEN_TRACE_LINE(210);
  auto choices = ben::make_arr_or_tup((ben::String("1 · Entire Output (") + ben::to_str(out_desc) + ben::String(")")), ben::String("2 · Focused Window (WezTerm)"), ben::String("3 · Workspace 1 · Engineering"));
  BEN_TRACE_LINE(216);
  ben::Array<El> c_els;
  BEN_TRACE_LINE(217);
  int64_t ci = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(218);
  while ((ci < __ben_field_or_len(choices))) {
    auto sel = (ci == st.portal_choice);
    c_els.push_back(ui__Button(choices[ci], static_cast<int64_t>(420LL), static_cast<int64_t>(34LL), static_cast<int64_t>(12LL), static_cast<int64_t>(10LL), static_cast<int64_t>(13LL), true, sel, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, (ben::String("portal:choice:") + ben::to_str(ci))));
    ci += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(223);
  auto rem_cb = ui__Checkbox(ben::String("Remember this choice for ScreenCast"), st.portal_remember, static_cast<int64_t>(360LL), ben::String("portal:remember"));
  BEN_TRACE_LINE(225);
  auto foot = ui__Row(static_cast<int64_t>(10LL), static_cast<int64_t>(2LL), static_cast<int64_t>(34LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, ben::String(""), ben::make_arr_or_tup(ui__Spacer(static_cast<int64_t>(1LL)), ui__Button(ben::String("Cancel"), static_cast<int64_t>(94LL), static_cast<int64_t>(30LL), static_cast<int64_t>(10LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, false, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("overlay:close")), ui__Button(ben::String("Allow Share"), static_cast<int64_t>(116LL), static_cast<int64_t>(30LL), static_cast<int64_t>(10LL), static_cast<int64_t>(15LL), static_cast<int64_t>(12LL), true, true, true, false, Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, false, Color{static_cast<int64_t>(235LL), static_cast<int64_t>(235LL), static_cast<int64_t>(240LL), static_cast<int64_t>(255LL)}, ben::String("portal:allow"))));
  BEN_TRACE_LINE(231);
  ben::Array<El> kids = ben::make_arr_or_tup(ui__Label(ben::String("Share a screen (PortalDialog)"), static_cast<int64_t>(17LL), true, false, static_cast<int64_t>(420LL), static_cast<int64_t>(24LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), fg, ben::String("")), ui__WrapLabel(ben::String("OBS Studio requests permission to record a screen, workspace, or window via org.freedesktop.portal.ScreenCast."), static_cast<int64_t>(12LL), false, muted));
  BEN_TRACE_LINE(235);
  { auto __ben_iter = c_els;
  for (const auto& ce : __ben_iter) {
    kids.push_back(ce);
  } }
  BEN_TRACE_LINE(237);
  kids.push_back(ben::move(rem_cb));
  BEN_TRACE_LINE(238);
  kids.push_back(ben::move(foot));
  BEN_TRACE_LINE(240);
  auto card = ui__Card(static_cast<int64_t>(20LL), static_cast<int64_t>(10LL), static_cast<int64_t>(480LL), static_cast<int64_t>(336LL), static_cast<int64_t>(0LL), static_cast<int64_t>(16LL), glass_bg, glass_rim, ben::String(""), kids);
  BEN_TRACE_LINE(241);
  return ui_overlays___center_modal(card, static_cast<int64_t>(336LL));
}

El ui_overlays___glass_menu_row(const ben::String& text, const ben::String& action, bool checked) {
  BEN_TRACE_FN("ui_overlays___glass_menu_row", "src/ui_overlays.ben", 243);
  BEN_TRACE_LINE(244);
  auto fg = Color{static_cast<int64_t>(244LL), static_cast<int64_t>(246LL), static_cast<int64_t>(252LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(245);
  auto accent = Color{static_cast<int64_t>(127LL), static_cast<int64_t>(200LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL)};
  BEN_TRACE_LINE(246);
  auto chk = ben::String("");
  BEN_TRACE_LINE(247);
  if (checked) {
    chk = ben::String("✓");
  }
  BEN_TRACE_LINE(249);
  auto row_bg = Color{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)};
  BEN_TRACE_LINE(250);
  auto has_bg = false;
  BEN_TRACE_LINE(251);
  if (checked) {
    row_bg = Color{static_cast<int64_t>(10LL), static_cast<int64_t>(132LL), static_cast<int64_t>(255LL), static_cast<int64_t>(44LL)};
    has_bg = true;
  }
  BEN_TRACE_LINE(254);
  return ui__Row(static_cast<int64_t>(6LL), static_cast<int64_t>(6LL), static_cast<int64_t>(28LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(7LL), has_bg, row_bg, action, ben::make_arr_or_tup(ui__Label(chk, static_cast<int64_t>(12LL), true, false, static_cast<int64_t>(16LL), static_cast<int64_t>(18LL), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL), accent, action), ui__Label(text, static_cast<int64_t>(12LL), checked, false, static_cast<int64_t>(0LL), static_cast<int64_t>(18LL), static_cast<int64_t>(1LL), static_cast<int64_t>(0LL), fg, action)));
}

El ui_overlays__overlay_liquid_glass_menu(int64_t win_w, const ArborAppState& st) {
  BEN_TRACE_FN("ui_overlays__overlay_liquid_glass_menu", "src/ui_overlays.ben", 259);
  BEN_TRACE_LINE(261);
  auto mx = (win_w - static_cast<int64_t>(306LL));
  BEN_TRACE_LINE(262);
  auto glass_bg = Color{static_cast<int64_t>(22LL), static_cast<int64_t>(24LL), static_cast<int64_t>(30LL), static_cast<int64_t>(249LL)};
  BEN_TRACE_LINE(263);
  auto glass_rim = Color{static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(255LL), static_cast<int64_t>(62LL)};
  BEN_TRACE_LINE(264);
  auto panel = ui__Card(static_cast<int64_t>(6LL), static_cast<int64_t>(2LL), static_cast<int64_t>(236LL), static_cast<int64_t>(258LL), static_cast<int64_t>(0LL), static_cast<int64_t>(12LL), glass_bg, glass_rim, ben::String(""), ben::make_arr_or_tup(ui_overlays___glass_menu_row(ben::String("Reload config.kdl"), ben::String("menu:reload_cfg"), false), ui_overlays___glass_menu_row(ben::String("Save session.json"), ben::String("menu:save_session"), false), ui__Divider(), ui_overlays___glass_menu_row(ben::String("Mission Control Overview"), ben::String("view:overview"), st.overview_open), ui_overlays___glass_menu_row(ben::String("Toggle Docking Layout"), ben::String("dock:toggle_enable"), st.cfg.docking_enabled), ui_overlays___glass_menu_row(ben::String("Liquid Glass Shaders"), ben::String("glass:toggle_global"), st.cfg.glass.enabled), ui__Divider(), ui_overlays___glass_menu_row(ben::String("Hotkey Cheat Sheet"), ben::String("overlay:hotkey"), st.hotkey_open), ui_overlays___glass_menu_row(ben::String("Portal Permission Dialog"), ben::String("overlay:portal"), st.portal_open), ui_overlays___glass_menu_row(ben::String("Exit Arbor..."), ben::String("overlay:exit"), false)));
  BEN_TRACE_LINE(276);
  return ui__Popup(mx, static_cast<int64_t>(50LL), static_cast<int64_t>(236LL), ben::String("menu:close"), [&]() { auto _v0 = ben::move(panel); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }());
}

