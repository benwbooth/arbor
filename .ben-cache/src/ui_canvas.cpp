#include "ben_common.hpp"

int64_t ui_canvas__r64(int64_t p, int64_t idx) {
  BEN_TRACE_FN("ui_canvas__r64", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 16);
  BEN_TRACE_LINE(17);
  return ben::ffi_read_i64(p, (idx * static_cast<int64_t>(8LL)));
}

void ui_canvas__w64(int64_t p, int64_t idx, int64_t v) {
  BEN_TRACE_FN("ui_canvas__w64", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 20);
  BEN_TRACE_LINE(21);
  {
    ben::ffi_write_i64(p, (idx * static_cast<int64_t>(8LL)), v);
  }
}

int64_t ui_canvas__canvas_table() {
  BEN_TRACE_FN("ui_canvas__canvas_table", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 28);
  BEN_TRACE_LINE(29);
  int64_t p = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(30);
  {
    p = ben::ffi_global_get(static_cast<int64_t>(1LL));
    if ((p == static_cast<int64_t>(0LL))) {
      p = ben::ffi_alloc((static_cast<int64_t>(32LL) * static_cast<int64_t>(80LL)));
      ben::ffi_memset(p, static_cast<int64_t>(0LL), (static_cast<int64_t>(32LL) * static_cast<int64_t>(80LL)));
      ben::ffi_global_set(static_cast<int64_t>(1LL), p);
    }
  }
  BEN_TRACE_LINE(36);
  return p;
}

int64_t ui_canvas__canvas_slot(int64_t id) {
  BEN_TRACE_FN("ui_canvas__canvas_slot", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 38);
  BEN_TRACE_LINE(39);
  if (((id <= static_cast<int64_t>(0LL)) || (id >= static_cast<int64_t>(32LL)))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(41);
  return (ui_canvas__canvas_table() + (id * static_cast<int64_t>(80LL)));
}

void ui_canvas__canvas_clear_clip(int64_t id) {
  BEN_TRACE_FN("ui_canvas__canvas_clear_clip", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 43);
  BEN_TRACE_LINE(44);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(45);
  if ((c == static_cast<int64_t>(0LL))) {
    return;
  }
  BEN_TRACE_LINE(47);
  ui_canvas__w64(c, static_cast<int64_t>(5LL), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(48);
  ui_canvas__w64(c, static_cast<int64_t>(6LL), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(49);
  ui_canvas__w64(c, static_cast<int64_t>(7LL), ui_canvas__r64(c, static_cast<int64_t>(3LL)));
  BEN_TRACE_LINE(50);
  ui_canvas__w64(c, static_cast<int64_t>(8LL), ui_canvas__r64(c, static_cast<int64_t>(4LL)));
}

void ui_canvas__canvas_resize(int64_t id, int64_t w, int64_t h, int64_t sc) {
  BEN_TRACE_FN("ui_canvas__canvas_resize", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 52);
  BEN_TRACE_LINE(53);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(54);
  if ((c == static_cast<int64_t>(0LL))) {
    return;
  }
  BEN_TRACE_LINE(56);
  auto lw = w;
  BEN_TRACE_LINE(57);
  auto lh = h;
  BEN_TRACE_LINE(58);
  if ((lw < static_cast<int64_t>(1LL))) {
    lw = static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(60);
  if ((lh < static_cast<int64_t>(1LL))) {
    lh = static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(62);
  auto cur_sc = ui_canvas__r64(c, static_cast<int64_t>(2LL));
  BEN_TRACE_LINE(63);
  if ((sc >= static_cast<int64_t>(1LL))) {
    cur_sc = sc;
  }
  BEN_TRACE_LINE(65);
  if ((cur_sc < static_cast<int64_t>(1LL))) {
    cur_sc = static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(67);
  ui_canvas__w64(c, static_cast<int64_t>(0LL), lw);
  BEN_TRACE_LINE(68);
  ui_canvas__w64(c, static_cast<int64_t>(1LL), lh);
  BEN_TRACE_LINE(69);
  ui_canvas__w64(c, static_cast<int64_t>(2LL), cur_sc);
  BEN_TRACE_LINE(70);
  auto nw = (lw * cur_sc);
  BEN_TRACE_LINE(71);
  auto nh = (lh * cur_sc);
  BEN_TRACE_LINE(72);
  auto old_px = ui_canvas__r64(c, static_cast<int64_t>(9LL));
  BEN_TRACE_LINE(73);
  if ((((old_px == static_cast<int64_t>(0LL)) || (nw != ui_canvas__r64(c, static_cast<int64_t>(3LL)))) || (nh != ui_canvas__r64(c, static_cast<int64_t>(4LL))))) {
    {
      if ((old_px != static_cast<int64_t>(0LL))) {
        ben::ffi_free(old_px);
      }
      auto px = ben::ffi_alloc(((nw * nh) * static_cast<int64_t>(4LL)));
      ui_canvas__w64(c, static_cast<int64_t>(3LL), nw);
      ui_canvas__w64(c, static_cast<int64_t>(4LL), nh);
      ui_canvas__w64(c, static_cast<int64_t>(9LL), px);
    }
  }
  BEN_TRACE_LINE(81);
  ui_canvas__canvas_clear_clip(id);
  BEN_TRACE_LINE(82);
  auto px = ui_canvas__r64(c, static_cast<int64_t>(9LL));
  BEN_TRACE_LINE(83);
  auto n = (nw * nh);
  BEN_TRACE_LINE(84);
  {
    int64_t i = static_cast<int64_t>(0LL);
    while ((i < n)) {
      ben::ffi_write_i32(px, (i * static_cast<int64_t>(4LL)), (-static_cast<int64_t>(15000803LL)));
      i += static_cast<int64_t>(1LL);
    }
  }
}

void ui_canvas__canvas_clear_transparent(int64_t id) {
  BEN_TRACE_FN("ui_canvas__canvas_clear_transparent", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 90);
  BEN_TRACE_LINE(91);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(92);
  if ((c == static_cast<int64_t>(0LL))) {
    return;
  }
  BEN_TRACE_LINE(94);
  auto px = ui_canvas__r64(c, static_cast<int64_t>(9LL));
  BEN_TRACE_LINE(95);
  auto pw = ui_canvas__r64(c, static_cast<int64_t>(3LL));
  BEN_TRACE_LINE(96);
  auto ph = ui_canvas__r64(c, static_cast<int64_t>(4LL));
  BEN_TRACE_LINE(97);
  if ((((px != static_cast<int64_t>(0LL)) && (pw > static_cast<int64_t>(0LL))) && (ph > static_cast<int64_t>(0LL)))) {
    {
      ben::ffi_memset(px, static_cast<int64_t>(0LL), ((pw * ph) * static_cast<int64_t>(4LL)));
    }
  }
}

int64_t ui_canvas__canvas_new(int64_t w, int64_t h) {
  BEN_TRACE_FN("ui_canvas__canvas_new", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 101);
  BEN_TRACE_LINE(102);
  int64_t sc = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(103);
  auto s1 = ben::or_else(ben::env_get(ben::String("BENUI_SCREENSHOT")), ben::String(""));
  BEN_TRACE_LINE(104);
  auto s2 = ben::or_else(ben::env_get(ben::String("SHEAF_SCREENSHOT")), ben::String(""));
  BEN_TRACE_LINE(105);
  if ((s1.empty() && s2.empty())) {
    {
      auto wl_p = ben::ffi_global_get(static_cast<int64_t>(0LL));
      if ((wl_p != static_cast<int64_t>(0LL))) {
        sc = ben::ffi_read_i64(wl_p, (static_cast<int64_t>(33LL) * static_cast<int64_t>(8LL)));
      }
    }
    if (((sc < static_cast<int64_t>(1LL)) || (sc > static_cast<int64_t>(4LL)))) {
      sc = static_cast<int64_t>(1LL);
    }
  }
  BEN_TRACE_LINE(112);
  int64_t id = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(113);
  while ((id < static_cast<int64_t>(32LL))) {
    auto c = ui_canvas__canvas_slot(id);
    if ((ui_canvas__r64(c, static_cast<int64_t>(9LL)) == static_cast<int64_t>(0LL))) {
      ui_canvas__canvas_resize(id, w, h, sc);
      return id;
    }
    id += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(119);
  return static_cast<int64_t>(0LL);
}

int64_t ui_canvas__canvas_clip_stack() {
  BEN_TRACE_FN("ui_canvas__canvas_clip_stack", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 121);
  BEN_TRACE_LINE(122);
  int64_t p = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(123);
  {
    p = ben::ffi_global_get(static_cast<int64_t>(9LL));
    if ((p == static_cast<int64_t>(0LL))) {
      p = ben::ffi_alloc(static_cast<int64_t>(1032LL));
      ben::ffi_memset(p, static_cast<int64_t>(0LL), static_cast<int64_t>(1032LL));
      ben::ffi_global_set(static_cast<int64_t>(9LL), p);
    }
  }
  BEN_TRACE_LINE(130);
  return p;
}

void ui_canvas__canvas_clip_push(int64_t id, int64_t x, int64_t y, int64_t w, int64_t h) {
  BEN_TRACE_FN("ui_canvas__canvas_clip_push", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 132);
  BEN_TRACE_LINE(133);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(134);
  if ((c == static_cast<int64_t>(0LL))) {
    return;
  }
  BEN_TRACE_LINE(136);
  auto st = ui_canvas__canvas_clip_stack();
  BEN_TRACE_LINE(137);
  auto sc = ui_canvas__r64(c, static_cast<int64_t>(2LL));
  BEN_TRACE_LINE(138);
  auto pw = ui_canvas__r64(c, static_cast<int64_t>(3LL));
  BEN_TRACE_LINE(139);
  auto ph = ui_canvas__r64(c, static_cast<int64_t>(4LL));
  BEN_TRACE_LINE(140);
  auto cur_x0 = ui_canvas__r64(c, static_cast<int64_t>(5LL));
  BEN_TRACE_LINE(141);
  auto cur_y0 = ui_canvas__r64(c, static_cast<int64_t>(6LL));
  BEN_TRACE_LINE(142);
  auto cur_x1 = ui_canvas__r64(c, static_cast<int64_t>(7LL));
  BEN_TRACE_LINE(143);
  auto cur_y1 = ui_canvas__r64(c, static_cast<int64_t>(8LL));
  BEN_TRACE_LINE(144);
  {
    auto depth = ben::ffi_read_i64(st, static_cast<int64_t>(0LL));
    if ((depth < static_cast<int64_t>(32LL))) {
      auto base = (static_cast<int64_t>(8LL) + (depth * static_cast<int64_t>(32LL)));
      ben::ffi_write_i64(st, base, cur_x0);
      ben::ffi_write_i64(st, (base + static_cast<int64_t>(8LL)), cur_y0);
      ben::ffi_write_i64(st, (base + static_cast<int64_t>(16LL)), cur_x1);
      ben::ffi_write_i64(st, (base + static_cast<int64_t>(24LL)), cur_y1);
      ben::ffi_write_i64(st, static_cast<int64_t>(0LL), (depth + static_cast<int64_t>(1LL)));
    }
  }
  BEN_TRACE_LINE(153);
  auto nx0 = (x * sc);
  BEN_TRACE_LINE(154);
  auto ny0 = (y * sc);
  BEN_TRACE_LINE(155);
  auto nx1 = ((x + w) * sc);
  BEN_TRACE_LINE(156);
  auto ny1 = ((y + h) * sc);
  BEN_TRACE_LINE(157);
  if ((nx0 < cur_x0)) {
    nx0 = ben::move(cur_x0);
  }
  BEN_TRACE_LINE(159);
  if ((ny0 < cur_y0)) {
    ny0 = ben::move(cur_y0);
  }
  BEN_TRACE_LINE(161);
  if ((nx1 > cur_x1)) {
    nx1 = ben::move(cur_x1);
  }
  BEN_TRACE_LINE(163);
  if ((ny1 > cur_y1)) {
    ny1 = ben::move(cur_y1);
  }
  BEN_TRACE_LINE(165);
  if ((nx0 < static_cast<int64_t>(0LL))) {
    nx0 = static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(167);
  if ((ny0 < static_cast<int64_t>(0LL))) {
    ny0 = static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(169);
  if ((nx1 > pw)) {
    nx1 = ben::move(pw);
  }
  BEN_TRACE_LINE(171);
  if ((ny1 > ph)) {
    ny1 = ben::move(ph);
  }
  BEN_TRACE_LINE(173);
  if ((nx1 < nx0)) {
    nx1 = nx0;
  }
  BEN_TRACE_LINE(175);
  if ((ny1 < ny0)) {
    ny1 = ny0;
  }
  BEN_TRACE_LINE(177);
  ui_canvas__w64(c, static_cast<int64_t>(5LL), nx0);
  BEN_TRACE_LINE(178);
  ui_canvas__w64(c, static_cast<int64_t>(6LL), ny0);
  BEN_TRACE_LINE(179);
  ui_canvas__w64(c, static_cast<int64_t>(7LL), nx1);
  BEN_TRACE_LINE(180);
  ui_canvas__w64(c, static_cast<int64_t>(8LL), ny1);
}

void ui_canvas__canvas_clip_pop(int64_t id) {
  BEN_TRACE_FN("ui_canvas__canvas_clip_pop", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 182);
  BEN_TRACE_LINE(183);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(184);
  if ((c == static_cast<int64_t>(0LL))) {
    return;
  }
  BEN_TRACE_LINE(186);
  auto st = ui_canvas__canvas_clip_stack();
  BEN_TRACE_LINE(187);
  {
    auto depth = ben::ffi_read_i64(st, static_cast<int64_t>(0LL));
    if ((depth > static_cast<int64_t>(0LL))) {
      auto nd = (depth - static_cast<int64_t>(1LL));
      auto base = (static_cast<int64_t>(8LL) + (nd * static_cast<int64_t>(32LL)));
      ui_canvas__w64(c, static_cast<int64_t>(5LL), ben::ffi_read_i64(st, base));
      ui_canvas__w64(c, static_cast<int64_t>(6LL), ben::ffi_read_i64(st, (base + static_cast<int64_t>(8LL))));
      ui_canvas__w64(c, static_cast<int64_t>(7LL), ben::ffi_read_i64(st, (base + static_cast<int64_t>(16LL))));
      ui_canvas__w64(c, static_cast<int64_t>(8LL), ben::ffi_read_i64(st, (base + static_cast<int64_t>(24LL))));
      ben::ffi_write_i64(st, static_cast<int64_t>(0LL), nd);
      return;
    }
  }
  BEN_TRACE_LINE(198);
  ui_canvas__w64(c, static_cast<int64_t>(5LL), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(199);
  ui_canvas__w64(c, static_cast<int64_t>(6LL), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(200);
  ui_canvas__w64(c, static_cast<int64_t>(7LL), ui_canvas__r64(c, static_cast<int64_t>(3LL)));
  BEN_TRACE_LINE(201);
  ui_canvas__w64(c, static_cast<int64_t>(8LL), ui_canvas__r64(c, static_cast<int64_t>(4LL)));
}

void ui_canvas__canvas_clip_reset(int64_t id) {
  BEN_TRACE_FN("ui_canvas__canvas_clip_reset", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 203);
  BEN_TRACE_LINE(204);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(205);
  if ((c == static_cast<int64_t>(0LL))) {
    return;
  }
  BEN_TRACE_LINE(207);
  auto st = ui_canvas__canvas_clip_stack();
  BEN_TRACE_LINE(208);
  {
    ben::ffi_write_i64(st, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
  }
  BEN_TRACE_LINE(210);
  ui_canvas__w64(c, static_cast<int64_t>(5LL), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(211);
  ui_canvas__w64(c, static_cast<int64_t>(6LL), static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(212);
  ui_canvas__w64(c, static_cast<int64_t>(7LL), ui_canvas__r64(c, static_cast<int64_t>(3LL)));
  BEN_TRACE_LINE(213);
  ui_canvas__w64(c, static_cast<int64_t>(8LL), ui_canvas__r64(c, static_cast<int64_t>(4LL)));
}

void ui_canvas__canvas_clip_set(int64_t id, int64_t x, int64_t y, int64_t w, int64_t h) {
  BEN_TRACE_FN("ui_canvas__canvas_clip_set", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 215);
  BEN_TRACE_LINE(216);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(217);
  if ((c == static_cast<int64_t>(0LL))) {
    return;
  }
  BEN_TRACE_LINE(219);
  auto sc = ui_canvas__r64(c, static_cast<int64_t>(2LL));
  BEN_TRACE_LINE(220);
  auto pw = ui_canvas__r64(c, static_cast<int64_t>(3LL));
  BEN_TRACE_LINE(221);
  auto ph = ui_canvas__r64(c, static_cast<int64_t>(4LL));
  BEN_TRACE_LINE(222);
  auto x0 = (x * sc);
  BEN_TRACE_LINE(223);
  auto y0 = (y * sc);
  BEN_TRACE_LINE(224);
  auto x1 = ((x + w) * sc);
  BEN_TRACE_LINE(225);
  auto y1 = ((y + h) * sc);
  BEN_TRACE_LINE(226);
  if ((x0 < static_cast<int64_t>(0LL))) {
    x0 = static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(228);
  if ((x0 > pw)) {
    x0 = pw;
  }
  BEN_TRACE_LINE(230);
  if ((y0 < static_cast<int64_t>(0LL))) {
    y0 = static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(232);
  if ((y0 > ph)) {
    y0 = ph;
  }
  BEN_TRACE_LINE(234);
  if ((x1 < x0)) {
    x1 = x0;
  }
  BEN_TRACE_LINE(236);
  if ((x1 > pw)) {
    x1 = ben::move(pw);
  }
  BEN_TRACE_LINE(238);
  if ((y1 < y0)) {
    y1 = y0;
  }
  BEN_TRACE_LINE(240);
  if ((y1 > ph)) {
    y1 = ben::move(ph);
  }
  BEN_TRACE_LINE(242);
  ui_canvas__w64(c, static_cast<int64_t>(5LL), x0);
  BEN_TRACE_LINE(243);
  ui_canvas__w64(c, static_cast<int64_t>(6LL), y0);
  BEN_TRACE_LINE(244);
  ui_canvas__w64(c, static_cast<int64_t>(7LL), x1);
  BEN_TRACE_LINE(245);
  ui_canvas__w64(c, static_cast<int64_t>(8LL), y1);
}

int64_t ui_canvas__canvas_pixels_ptr(int64_t id) {
  BEN_TRACE_FN("ui_canvas__canvas_pixels_ptr", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 247);
  BEN_TRACE_LINE(248);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(249);
  if ((c == static_cast<int64_t>(0LL))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(251);
  return ui_canvas__r64(c, static_cast<int64_t>(9LL));
}

int64_t ui_canvas__canvas_pixel_w(int64_t id) {
  BEN_TRACE_FN("ui_canvas__canvas_pixel_w", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 253);
  BEN_TRACE_LINE(254);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(255);
  if ((c == static_cast<int64_t>(0LL))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(257);
  return ui_canvas__r64(c, static_cast<int64_t>(3LL));
}

int64_t ui_canvas__canvas_pixel_h(int64_t id) {
  BEN_TRACE_FN("ui_canvas__canvas_pixel_h", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 259);
  BEN_TRACE_LINE(260);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(261);
  if ((c == static_cast<int64_t>(0LL))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(263);
  return ui_canvas__r64(c, static_cast<int64_t>(4LL));
}

int64_t ui_canvas__canvas_scale(int64_t id) {
  BEN_TRACE_FN("ui_canvas__canvas_scale", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 265);
  BEN_TRACE_LINE(266);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(267);
  if ((c == static_cast<int64_t>(0LL))) {
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(269);
  return ui_canvas__r64(c, static_cast<int64_t>(2LL));
}

int64_t ui_canvas__canvas_logical_w(int64_t id) {
  BEN_TRACE_FN("ui_canvas__canvas_logical_w", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 271);
  BEN_TRACE_LINE(272);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(273);
  if ((c == static_cast<int64_t>(0LL))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(275);
  return ui_canvas__r64(c, static_cast<int64_t>(0LL));
}

int64_t ui_canvas__canvas_logical_h(int64_t id) {
  BEN_TRACE_FN("ui_canvas__canvas_logical_h", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 277);
  BEN_TRACE_LINE(278);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(279);
  if ((c == static_cast<int64_t>(0LL))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(281);
  return ui_canvas__r64(c, static_cast<int64_t>(1LL));
}

int64_t ui_canvas__canvas_clip_x0(int64_t id) {
  BEN_TRACE_FN("ui_canvas__canvas_clip_x0", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 283);
  BEN_TRACE_LINE(284);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(285);
  if ((c == static_cast<int64_t>(0LL))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(287);
  return ui_canvas__r64(c, static_cast<int64_t>(5LL));
}

int64_t ui_canvas__canvas_clip_y0(int64_t id) {
  BEN_TRACE_FN("ui_canvas__canvas_clip_y0", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 289);
  BEN_TRACE_LINE(290);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(291);
  if ((c == static_cast<int64_t>(0LL))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(293);
  return ui_canvas__r64(c, static_cast<int64_t>(6LL));
}

int64_t ui_canvas__canvas_clip_x1(int64_t id) {
  BEN_TRACE_FN("ui_canvas__canvas_clip_x1", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 295);
  BEN_TRACE_LINE(296);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(297);
  if ((c == static_cast<int64_t>(0LL))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(299);
  return ui_canvas__r64(c, static_cast<int64_t>(7LL));
}

int64_t ui_canvas__canvas_clip_y1(int64_t id) {
  BEN_TRACE_FN("ui_canvas__canvas_clip_y1", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 301);
  BEN_TRACE_LINE(302);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(303);
  if ((c == static_cast<int64_t>(0LL))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(305);
  return ui_canvas__r64(c, static_cast<int64_t>(8LL));
}

int64_t ui_canvas__pack_argb(int64_t r, int64_t g, int64_t b, int64_t a) {
  BEN_TRACE_FN("ui_canvas__pack_argb", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 310);
  BEN_TRACE_LINE(311);
  return (((((a % static_cast<int64_t>(256LL)) * static_cast<int64_t>(16777216LL)) + ((r % static_cast<int64_t>(256LL)) * static_cast<int64_t>(65536LL))) + ((g % static_cast<int64_t>(256LL)) * static_cast<int64_t>(256LL))) + (b % static_cast<int64_t>(256LL)));
}

void ui_canvas__blend_pixel(int64_t c, int64_t x, int64_t y, int64_t r, int64_t g, int64_t b, int64_t a) {
  BEN_TRACE_FN("ui_canvas__blend_pixel", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 313);
  BEN_TRACE_LINE(314);
  if ((((((x < ui_canvas__r64(c, static_cast<int64_t>(5LL))) || (y < ui_canvas__r64(c, static_cast<int64_t>(6LL)))) || (x >= ui_canvas__r64(c, static_cast<int64_t>(7LL)))) || (y >= ui_canvas__r64(c, static_cast<int64_t>(8LL)))) || (a <= static_cast<int64_t>(0LL)))) {
    return;
  }
  BEN_TRACE_LINE(316);
  auto px = ui_canvas__r64(c, static_cast<int64_t>(9LL));
  BEN_TRACE_LINE(317);
  auto off = (((y * ui_canvas__r64(c, static_cast<int64_t>(3LL))) + x) * static_cast<int64_t>(4LL));
  BEN_TRACE_LINE(318);
  {
    if ((a >= static_cast<int64_t>(255LL))) {
      ben::ffi_write_i32(px, off, ui_canvas__pack_argb(r, g, b, static_cast<int64_t>(255LL)));
    } else {
      auto dst = ben::ffi_read_u32(px, off);
      auto dr = ((dst / static_cast<int64_t>(65536LL)) % static_cast<int64_t>(256LL));
      auto dg = ((dst / static_cast<int64_t>(256LL)) % static_cast<int64_t>(256LL));
      auto db = (dst % static_cast<int64_t>(256LL));
      auto inv = (static_cast<int64_t>(255LL) - a);
      auto nr = ((((r * a) + (dr * inv)) + static_cast<int64_t>(127LL)) / static_cast<int64_t>(255LL));
      auto ng = ((((g * a) + (dg * inv)) + static_cast<int64_t>(127LL)) / static_cast<int64_t>(255LL));
      auto nb = ((((b * a) + (db * inv)) + static_cast<int64_t>(127LL)) / static_cast<int64_t>(255LL));
      ben::ffi_write_i32(px, off, ui_canvas__pack_argb(nr, ng, nb, static_cast<int64_t>(255LL)));
    }
  }
}

void ui_canvas__fill_rounded_rect(int64_t id, int64_t lrx, int64_t lry, int64_t lrw, int64_t lrh, int64_t lrad, int64_t r, int64_t g, int64_t b, int64_t a) {
  BEN_TRACE_FN("ui_canvas__fill_rounded_rect", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 332);
  BEN_TRACE_LINE(333);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(334);
  if (((((c == static_cast<int64_t>(0LL)) || (lrw <= static_cast<int64_t>(0LL))) || (lrh <= static_cast<int64_t>(0LL))) || (a <= static_cast<int64_t>(0LL)))) {
    return;
  }
  BEN_TRACE_LINE(336);
  auto sc = ui_canvas__r64(c, static_cast<int64_t>(2LL));
  BEN_TRACE_LINE(337);
  auto rx = (lrx * sc);
  BEN_TRACE_LINE(338);
  auto ry = (lry * sc);
  BEN_TRACE_LINE(339);
  auto rw = (lrw * sc);
  BEN_TRACE_LINE(340);
  auto rh = (lrh * sc);
  BEN_TRACE_LINE(341);
  auto x0 = rx;
  BEN_TRACE_LINE(342);
  auto y0 = ry;
  BEN_TRACE_LINE(343);
  auto x1 = (rx + rw);
  BEN_TRACE_LINE(344);
  auto y1 = (ry + rh);
  BEN_TRACE_LINE(345);
  auto cx0 = ui_canvas__r64(c, static_cast<int64_t>(5LL));
  BEN_TRACE_LINE(346);
  auto cy0 = ui_canvas__r64(c, static_cast<int64_t>(6LL));
  BEN_TRACE_LINE(347);
  auto cx1 = ui_canvas__r64(c, static_cast<int64_t>(7LL));
  BEN_TRACE_LINE(348);
  auto cy1 = ui_canvas__r64(c, static_cast<int64_t>(8LL));
  BEN_TRACE_LINE(349);
  if ((x0 < cx0)) {
    x0 = ben::move(cx0);
  }
  BEN_TRACE_LINE(351);
  if ((y0 < cy0)) {
    y0 = ben::move(cy0);
  }
  BEN_TRACE_LINE(353);
  if ((x1 > cx1)) {
    x1 = ben::move(cx1);
  }
  BEN_TRACE_LINE(355);
  if ((y1 > cy1)) {
    y1 = ben::move(cy1);
  }
  BEN_TRACE_LINE(357);
  if (((x0 >= x1) || (y0 >= y1))) {
    return;
  }
  BEN_TRACE_LINE(359);
  auto px = ui_canvas__r64(c, static_cast<int64_t>(9LL));
  BEN_TRACE_LINE(360);
  auto pw = ui_canvas__r64(c, static_cast<int64_t>(3LL));
  BEN_TRACE_LINE(361);
  auto rad = (lrad * sc);
  BEN_TRACE_LINE(362);
  if ((rad > (rw / static_cast<int64_t>(2LL)))) {
    rad = (rw / static_cast<int64_t>(2LL));
  }
  BEN_TRACE_LINE(364);
  if ((rad > (rh / static_cast<int64_t>(2LL)))) {
    rad = (rh / static_cast<int64_t>(2LL));
  }
  BEN_TRACE_LINE(366);
  if ((rad < static_cast<int64_t>(0LL))) {
    rad = static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(368);
  auto packed = ui_canvas__pack_argb(r, g, b, static_cast<int64_t>(255LL));
  BEN_TRACE_LINE(369);
  auto y = ben::move(y0);
  BEN_TRACE_LINE(370);
  while ((y < y1)) {
    auto x = x0;
    while ((x < x1)) {
      int64_t cov = static_cast<int64_t>(255LL);
      if ((rad > static_cast<int64_t>(0LL))) {
        int64_t dx = static_cast<int64_t>(0LL);
        int64_t dy = static_cast<int64_t>(0LL);
        if ((x < (rx + rad))) {
          dx = ((rx + rad) - x);
        } else {
          if ((x >= ((rx + rw) - rad))) {
            dx = ((x - ((rx + rw) - rad)) + static_cast<int64_t>(1LL));
          }
        }
        if ((y < (ry + rad))) {
          dy = ((ry + rad) - y);
        } else {
          if ((y >= ((ry + rh) - rad))) {
            dy = ((y - ((ry + rh) - rad)) + static_cast<int64_t>(1LL));
          }
        }
        if (((dx > static_cast<int64_t>(0LL)) && (dy > static_cast<int64_t>(0LL)))) {
          auto d2 = ((dx * dx) + (dy * dy));
          auto r2 = (rad * rad);
          auto ro = ((rad + static_cast<int64_t>(1LL)) * (rad + static_cast<int64_t>(1LL)));
          if ((d2 >= ro)) {
            cov = static_cast<int64_t>(0LL);
          } else {
            if ((d2 > r2)) {
              cov = (((ro - d2) * static_cast<int64_t>(255LL)) / (ro - r2));
            }
          }
        }
      }
      if ((cov > static_cast<int64_t>(0LL))) {
        auto eff_a = ((a * cov) / static_cast<int64_t>(255LL));
        if ((eff_a >= static_cast<int64_t>(255LL))) {
          {
            ben::ffi_write_i32(px, (((y * pw) + x) * static_cast<int64_t>(4LL)), packed);
          }
        } else {
          if ((eff_a > static_cast<int64_t>(0LL))) {
            ui_canvas__blend_pixel(c, x, y, r, g, b, eff_a);
          }
        }
      }
      x += static_cast<int64_t>(1LL);
    }
    y += static_cast<int64_t>(1LL);
  }
}

void ui_canvas__stroke_rounded_rect_w(int64_t id, int64_t lrx, int64_t lry, int64_t lrw, int64_t lrh, int64_t lrad, int64_t lbw, int64_t r, int64_t g, int64_t b, int64_t a) {
  BEN_TRACE_FN("ui_canvas__stroke_rounded_rect_w", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 403);
  BEN_TRACE_LINE(404);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(405);
  if ((((((c == static_cast<int64_t>(0LL)) || (lrw <= static_cast<int64_t>(0LL))) || (lrh <= static_cast<int64_t>(0LL))) || (a <= static_cast<int64_t>(0LL))) || (lbw <= static_cast<int64_t>(0LL)))) {
    return;
  }
  BEN_TRACE_LINE(407);
  auto sc = ui_canvas__r64(c, static_cast<int64_t>(2LL));
  BEN_TRACE_LINE(408);
  auto rx = (lrx * sc);
  BEN_TRACE_LINE(409);
  auto ry = (lry * sc);
  BEN_TRACE_LINE(410);
  auto rw = (lrw * sc);
  BEN_TRACE_LINE(411);
  auto rh = (lrh * sc);
  BEN_TRACE_LINE(412);
  auto rad = (lrad * sc);
  BEN_TRACE_LINE(413);
  if ((rad > (rw / static_cast<int64_t>(2LL)))) {
    rad = (rw / static_cast<int64_t>(2LL));
  }
  BEN_TRACE_LINE(415);
  if ((rad > (rh / static_cast<int64_t>(2LL)))) {
    rad = (rh / static_cast<int64_t>(2LL));
  }
  BEN_TRACE_LINE(417);
  if ((rad < static_cast<int64_t>(0LL))) {
    rad = static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(419);
  auto x0 = rx;
  BEN_TRACE_LINE(420);
  auto y0 = ry;
  BEN_TRACE_LINE(421);
  auto x1 = (rx + rw);
  BEN_TRACE_LINE(422);
  auto y1 = (ry + rh);
  BEN_TRACE_LINE(423);
  auto cx0 = ui_canvas__r64(c, static_cast<int64_t>(5LL));
  BEN_TRACE_LINE(424);
  auto cy0 = ui_canvas__r64(c, static_cast<int64_t>(6LL));
  BEN_TRACE_LINE(425);
  auto cx1 = ui_canvas__r64(c, static_cast<int64_t>(7LL));
  BEN_TRACE_LINE(426);
  auto cy1 = ui_canvas__r64(c, static_cast<int64_t>(8LL));
  BEN_TRACE_LINE(427);
  if ((x0 < cx0)) {
    x0 = ben::move(cx0);
  }
  BEN_TRACE_LINE(429);
  if ((y0 < cy0)) {
    y0 = ben::move(cy0);
  }
  BEN_TRACE_LINE(431);
  if ((x1 > cx1)) {
    x1 = ben::move(cx1);
  }
  BEN_TRACE_LINE(433);
  if ((y1 > cy1)) {
    y1 = ben::move(cy1);
  }
  BEN_TRACE_LINE(435);
  if (((x0 >= x1) || (y0 >= y1))) {
    return;
  }
  BEN_TRACE_LINE(437);
  auto bw = (lbw * sc);
  BEN_TRACE_LINE(438);
  if ((bw < static_cast<int64_t>(1LL))) {
    bw = static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(440);
  auto y = ben::move(y0);
  BEN_TRACE_LINE(441);
  while ((y < y1)) {
    auto x = x0;
    while ((x < x1)) {
      auto on_edge = false;
      if ((rad == static_cast<int64_t>(0LL))) {
        on_edge = ((((x < (rx + bw)) || (x >= ((rx + rw) - bw))) || (y < (ry + bw))) || (y >= ((ry + rh) - bw)));
      } else {
        int64_t dx = static_cast<int64_t>(0LL);
        int64_t dy = static_cast<int64_t>(0LL);
        if ((x < (rx + rad))) {
          dx = ((rx + rad) - x);
        } else {
          if ((x >= ((rx + rw) - rad))) {
            dx = ((x - ((rx + rw) - rad)) + static_cast<int64_t>(1LL));
          }
        }
        if ((y < (ry + rad))) {
          dy = ((ry + rad) - y);
        } else {
          if ((y >= ((ry + rh) - rad))) {
            dy = ((y - ((ry + rh) - rad)) + static_cast<int64_t>(1LL));
          }
        }
        if (((dx > static_cast<int64_t>(0LL)) && (dy > static_cast<int64_t>(0LL)))) {
          auto d2 = ((dx * dx) + (dy * dy));
          auto ri = (rad - bw);
          if ((ri < static_cast<int64_t>(0LL))) {
            ri = static_cast<int64_t>(0LL);
          }
          on_edge = ((d2 <= (rad * rad)) && (d2 >= (ri * ri)));
        } else {
          on_edge = ((((x < (rx + bw)) || (x >= ((rx + rw) - bw))) || (y < (ry + bw))) || (y >= ((ry + rh) - bw)));
        }
      }
      if (on_edge) {
        ui_canvas__blend_pixel(c, x, y, r, g, b, a);
      }
      x += static_cast<int64_t>(1LL);
    }
    y += static_cast<int64_t>(1LL);
  }
}

void ui_canvas__stroke_rounded_rect(int64_t id, int64_t lrx, int64_t lry, int64_t lrw, int64_t lrh, int64_t lrad, int64_t r, int64_t g, int64_t b, int64_t a) {
  BEN_TRACE_FN("ui_canvas__stroke_rounded_rect", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 471);
  BEN_TRACE_LINE(472);
  ui_canvas__stroke_rounded_rect_w(id, lrx, lry, lrw, lrh, lrad, static_cast<int64_t>(1LL), r, g, b, a);
}

void ui_canvas__fill_shadow(int64_t id, int64_t rx, int64_t ry, int64_t rw, int64_t rh, int64_t radius, int64_t spread, int64_t max_alpha) {
  BEN_TRACE_FN("ui_canvas__fill_shadow", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 474);
  BEN_TRACE_LINE(475);
  auto s = spread;
  BEN_TRACE_LINE(476);
  while ((s >= static_cast<int64_t>(1LL))) {
    auto a = ((max_alpha * ((spread - s) + static_cast<int64_t>(1LL))) / ((spread * spread) + static_cast<int64_t>(1LL)));
    if ((a > static_cast<int64_t>(0LL))) {
      ui_canvas__fill_rounded_rect(id, (rx - s), ((ry - s) + static_cast<int64_t>(1LL)), (rw + (static_cast<int64_t>(2LL) * s)), (rh + (static_cast<int64_t>(2LL) * s)), (radius + s), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), a);
    }
    s -= static_cast<int64_t>(1LL);
  }
}

void ui_canvas__draw_image_ppm(int64_t id, const ben::String& path, int64_t lx, int64_t ly, int64_t lw, int64_t lh) {
  BEN_TRACE_FN("ui_canvas__draw_image_ppm", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 483);
  BEN_TRACE_LINE(484);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(485);
  if (((((c == static_cast<int64_t>(0LL)) || path.empty()) || (lw <= static_cast<int64_t>(0LL))) || (lh <= static_cast<int64_t>(0LL)))) {
    return;
  }
  BEN_TRACE_LINE(488);
  int64_t cp = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(489);
  int64_t n = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(490);
  {
    auto h = ben::ffi_dlopen(ben::String(""));
    auto fn_open = ben::ffi_dlsym(h, ben::String("open"));
    auto fn_lseek = ben::ffi_dlsym(h, ben::String("lseek"));
    auto fn_read = ben::ffi_dlsym(h, ben::String("read"));
    auto fn_close = ben::ffi_dlsym(h, ben::String("close"));
    if (((((fn_open != static_cast<int64_t>(0LL)) && (fn_lseek != static_cast<int64_t>(0LL))) && (fn_read != static_cast<int64_t>(0LL))) && (fn_close != static_cast<int64_t>(0LL)))) {
      auto fd = ben::ffi_call2(fn_open, ben::ffi_cstr(path), static_cast<int64_t>(0LL));
      if ((fd >= static_cast<int64_t>(0LL))) {
        auto fsize = ben::ffi_call3(fn_lseek, fd, static_cast<int64_t>(0LL), static_cast<int64_t>(2LL));
        (void)(ben::ffi_call3(fn_lseek, fd, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)));
        if (((fsize >= static_cast<int64_t>(12LL)) && (fsize <= static_cast<int64_t>(67108864LL)))) {
          auto buf = ben::ffi_alloc(fsize);
          if ((buf != static_cast<int64_t>(0LL))) {
            int64_t off = static_cast<int64_t>(0LL);
            while ((off < fsize)) {
              auto got = ben::ffi_call3(fn_read, fd, (buf + off), (fsize - off));
              if ((got <= static_cast<int64_t>(0LL))) {
                break;
              }
              off += got;
            }
            cp = buf;
            n = off;
          }
        }
        (void)(ben::ffi_call1(fn_close, fd));
      }
    }
  }
  BEN_TRACE_LINE(513);
  if (((cp == static_cast<int64_t>(0LL)) || (n < static_cast<int64_t>(12LL)))) {
    if ((cp != static_cast<int64_t>(0LL))) {
      {
        ben::ffi_free(cp);
      }
    }
    return;
  }
  BEN_TRACE_LINE(518);
  auto is_rgb = false;
  BEN_TRACE_LINE(519);
  auto is_gray = false;
  BEN_TRACE_LINE(520);
  {
    auto b0 = ben::ffi_read_u8(cp, static_cast<int64_t>(0LL));
    auto b1 = ben::ffi_read_u8(cp, static_cast<int64_t>(1LL));
    is_rgb = ((b0 == static_cast<int64_t>(80LL)) && (b1 == static_cast<int64_t>(54LL)));
    is_gray = ((b0 == static_cast<int64_t>(80LL)) && (b1 == static_cast<int64_t>(53LL)));
  }
  BEN_TRACE_LINE(525);
  if (((!is_rgb) && (!is_gray))) {
    {
      ben::ffi_free(cp);
    }
    return;
  }
  BEN_TRACE_LINE(530);
  int64_t pos = static_cast<int64_t>(2LL);
  BEN_TRACE_LINE(531);
  ben::Array<int64_t> nums;
  BEN_TRACE_LINE(532);
  {
    while (((pos < n) && (__ben_field_or_len(nums) < static_cast<int64_t>(3LL)))) {
      auto ch = ben::ffi_read_u8(cp, pos);
      if ((ch == static_cast<int64_t>(35LL))) {
        while (((pos < n) && (ben::ffi_read_u8(cp, pos) != static_cast<int64_t>(10LL)))) {
          pos += static_cast<int64_t>(1LL);
        }
      } else {
        if (((((ch == static_cast<int64_t>(32LL)) || (ch == static_cast<int64_t>(9LL))) || (ch == static_cast<int64_t>(10LL))) || (ch == static_cast<int64_t>(13LL)))) {
          pos += static_cast<int64_t>(1LL);
        } else {
          if (((ch >= static_cast<int64_t>(48LL)) && (ch <= static_cast<int64_t>(57LL)))) {
            int64_t val = static_cast<int64_t>(0LL);
            while ((pos < n)) {
              auto d = ben::ffi_read_u8(cp, pos);
              if (((d >= static_cast<int64_t>(48LL)) && (d <= static_cast<int64_t>(57LL)))) {
                val = ((val * static_cast<int64_t>(10LL)) + (d - static_cast<int64_t>(48LL)));
                pos += static_cast<int64_t>(1LL);
              } else {
                break;
              }
            }
            nums.push_back(val);
          } else {
            pos += static_cast<int64_t>(1LL);
          }
        }
      }
    }
    if ((__ben_field_or_len(nums) >= static_cast<int64_t>(3LL))) {
      pos += static_cast<int64_t>(1LL);
      auto iw = ben::get_idx<0>(nums);
      auto ih = ben::get_idx<1>(nums);
      int64_t bpp = static_cast<int64_t>(1LL);
      if (is_rgb) {
        bpp = static_cast<int64_t>(3LL);
      }
      if ((((iw > static_cast<int64_t>(0LL)) && (ih > static_cast<int64_t>(0LL))) && ((pos + ((iw * ih) * bpp)) <= n))) {
        auto sc = ui_canvas__r64(c, static_cast<int64_t>(2LL));
        auto dx0 = (lx * sc);
        auto dy0 = (ly * sc);
        auto dw = (lw * sc);
        auto dh = (lh * sc);
        auto x0 = dx0;
        auto y0 = dy0;
        auto x1 = (dx0 + dw);
        auto y1 = (dy0 + dh);
        if ((x0 < ui_canvas__r64(c, static_cast<int64_t>(5LL)))) {
          x0 = ui_canvas__r64(c, static_cast<int64_t>(5LL));
        }
        if ((y0 < ui_canvas__r64(c, static_cast<int64_t>(6LL)))) {
          y0 = ui_canvas__r64(c, static_cast<int64_t>(6LL));
        }
        if ((x1 > ui_canvas__r64(c, static_cast<int64_t>(7LL)))) {
          x1 = ui_canvas__r64(c, static_cast<int64_t>(7LL));
        }
        if ((y1 > ui_canvas__r64(c, static_cast<int64_t>(8LL)))) {
          y1 = ui_canvas__r64(c, static_cast<int64_t>(8LL));
        }
        auto px = ui_canvas__r64(c, static_cast<int64_t>(9LL));
        auto pw = ui_canvas__r64(c, static_cast<int64_t>(3LL));
        auto y = y0;
        while ((y < y1)) {
          auto sy = (((y - dy0) * ih) / dh);
          if ((sy < static_cast<int64_t>(0LL))) {
            sy = static_cast<int64_t>(0LL);
          }
          if ((sy >= ih)) {
            sy = (ih - static_cast<int64_t>(1LL));
          }
          auto x = x0;
          while ((x < x1)) {
            auto sx = (((x - dx0) * iw) / dw);
            if ((sx < static_cast<int64_t>(0LL))) {
              sx = static_cast<int64_t>(0LL);
            }
            if ((sx >= iw)) {
              sx = (iw - static_cast<int64_t>(1LL));
            }
            auto soff = (pos + (((sy * iw) + sx) * bpp));
            auto r = ben::ffi_read_u8(cp, soff);
            auto g = r;
            auto b = r;
            if (is_rgb) {
              g = ben::ffi_read_u8(cp, (soff + static_cast<int64_t>(1LL)));
              b = ben::ffi_read_u8(cp, (soff + static_cast<int64_t>(2LL)));
            }
            ben::ffi_write_i32(px, (((y * pw) + x) * static_cast<int64_t>(4LL)), ui_canvas__pack_argb(r, g, b, static_cast<int64_t>(255LL)));
            x += static_cast<int64_t>(1LL);
          }
          y += static_cast<int64_t>(1LL);
        }
      }
    }
    ben::ffi_free(cp);
  }
}

void ui_canvas__draw_line(int64_t id, int64_t lx0, int64_t ly0, int64_t lx1, int64_t ly1, int64_t r, int64_t g, int64_t b, int64_t a) {
  BEN_TRACE_FN("ui_canvas__draw_line", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 605);
  BEN_TRACE_LINE(606);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(607);
  if (((c == static_cast<int64_t>(0LL)) || (a <= static_cast<int64_t>(0LL)))) {
    return;
  }
  BEN_TRACE_LINE(609);
  auto sc = ui_canvas__r64(c, static_cast<int64_t>(2LL));
  BEN_TRACE_LINE(610);
  auto x0 = (lx0 * sc);
  BEN_TRACE_LINE(611);
  auto y0 = (ly0 * sc);
  BEN_TRACE_LINE(612);
  auto x1 = (lx1 * sc);
  BEN_TRACE_LINE(613);
  auto y1 = (ly1 * sc);
  BEN_TRACE_LINE(614);
  auto dx = (x1 - x0);
  BEN_TRACE_LINE(615);
  if ((dx < static_cast<int64_t>(0LL))) {
    dx = (-dx);
  }
  BEN_TRACE_LINE(617);
  auto dy = (y1 - y0);
  BEN_TRACE_LINE(618);
  if ((dy < static_cast<int64_t>(0LL))) {
    dy = (-dy);
  }
  BEN_TRACE_LINE(620);
  int64_t sx = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(621);
  if ((x0 > x1)) {
    sx = (-static_cast<int64_t>(1LL));
  }
  BEN_TRACE_LINE(623);
  int64_t sy = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(624);
  if ((y0 > y1)) {
    sy = (-static_cast<int64_t>(1LL));
  }
  BEN_TRACE_LINE(626);
  auto err = (dx - dy);
  BEN_TRACE_LINE(627);
  int64_t steps = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(628);
  while ((steps < static_cast<int64_t>(8192LL))) {
    ui_canvas__blend_pixel(c, x0, y0, r, g, b, a);
    if (((x0 == x1) && (y0 == y1))) {
      break;
    }
    auto e2 = (err * static_cast<int64_t>(2LL));
    if ((e2 > (-dy))) {
      err -= dy;
      x0 += sx;
    }
    if ((e2 < dx)) {
      err += dx;
      y0 += sy;
    }
    steps += static_cast<int64_t>(1LL);
  }
}

bool ui_canvas__save_ppm(int64_t id, const ben::String& path) {
  BEN_TRACE_FN("ui_canvas__save_ppm", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 641);
  BEN_TRACE_LINE(642);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(643);
  if (((c == static_cast<int64_t>(0LL)) || path.empty())) {
    return false;
  }
  BEN_TRACE_LINE(645);
  auto w = ui_canvas__r64(c, static_cast<int64_t>(3LL));
  BEN_TRACE_LINE(646);
  auto h = ui_canvas__r64(c, static_cast<int64_t>(4LL));
  BEN_TRACE_LINE(647);
  auto px = ui_canvas__r64(c, static_cast<int64_t>(9LL));
  BEN_TRACE_LINE(648);
  if ((((w <= static_cast<int64_t>(0LL)) || (h <= static_cast<int64_t>(0LL))) || (px == static_cast<int64_t>(0LL)))) {
    return false;
  }
  BEN_TRACE_LINE(650);
  auto ok = false;
  BEN_TRACE_LINE(651);
  {
    auto rgb = ben::ffi_alloc(((w * h) * static_cast<int64_t>(3LL)));
    int64_t i = static_cast<int64_t>(0LL);
    auto total = (w * h);
    while ((i < total)) {
      auto v = ben::ffi_read_u32(px, (i * static_cast<int64_t>(4LL)));
      ben::ffi_write_u8(rgb, (i * static_cast<int64_t>(3LL)), ((v / static_cast<int64_t>(65536LL)) % static_cast<int64_t>(256LL)));
      ben::ffi_write_u8(rgb, ((i * static_cast<int64_t>(3LL)) + static_cast<int64_t>(1LL)), ((v / static_cast<int64_t>(256LL)) % static_cast<int64_t>(256LL)));
      ben::ffi_write_u8(rgb, ((i * static_cast<int64_t>(3LL)) + static_cast<int64_t>(2LL)), (v % static_cast<int64_t>(256LL)));
      i += static_cast<int64_t>(1LL);
    }
    ok = ffi__write_ppm(path, w, h, rgb, ((w * h) * static_cast<int64_t>(3LL)), static_cast<int64_t>(1LL), (w * static_cast<int64_t>(3LL)));
    ben::ffi_free(rgb);
  }
  BEN_TRACE_LINE(663);
  return ok;
}

ben::String ui_canvas__fc_resolve(const ben::String& pattern_str) {
  BEN_TRACE_FN("ui_canvas__fc_resolve", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 672);
  BEN_TRACE_LINE(673);
  auto out = ben::String("");
  BEN_TRACE_LINE(674);
  {
    auto fc = ben::ffi_dlopen(ben::String("libfontconfig.so.1"));
    if ((fc != static_cast<int64_t>(0LL))) {
      auto fn_init = ben::ffi_dlsym(fc, ben::String("FcInit"));
      auto fn_parse = ben::ffi_dlsym(fc, ben::String("FcNameParse"));
      auto fn_csub = ben::ffi_dlsym(fc, ben::String("FcConfigSubstitute"));
      auto fn_dsub = ben::ffi_dlsym(fc, ben::String("FcDefaultSubstitute"));
      auto fn_match = ben::ffi_dlsym(fc, ben::String("FcFontMatch"));
      auto fn_getstr = ben::ffi_dlsym(fc, ben::String("FcPatternGetString"));
      auto fn_destroy = ben::ffi_dlsym(fc, ben::String("FcPatternDestroy"));
      if (((((fn_init != static_cast<int64_t>(0LL)) && (fn_parse != static_cast<int64_t>(0LL))) && (fn_match != static_cast<int64_t>(0LL))) && (fn_getstr != static_cast<int64_t>(0LL)))) {
        (void)(ben::ffi_call0(fn_init));
        auto pat = ben::ffi_call1(fn_parse, ben::ffi_cstr(pattern_str));
        if ((pat != static_cast<int64_t>(0LL))) {
          (void)(ben::ffi_call3(fn_csub, static_cast<int64_t>(0LL), pat, static_cast<int64_t>(0LL)));
          (void)(ben::ffi_call1(fn_dsub, pat));
          auto res_box = ben::ffi_alloc(static_cast<int64_t>(8LL));
          auto matched = ben::ffi_call3(fn_match, static_cast<int64_t>(0LL), pat, res_box);
          ben::ffi_free(res_box);
          (void)(ben::ffi_call1(fn_destroy, pat));
          if ((matched != static_cast<int64_t>(0LL))) {
            auto fbox = ben::ffi_alloc(static_cast<int64_t>(8LL));
            ben::ffi_write_i64(fbox, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
            if ((ben::ffi_call4(fn_getstr, matched, ben::ffi_cstr(ben::String("file")), static_cast<int64_t>(0LL), fbox) == static_cast<int64_t>(0LL))) {
              auto fptr = ben::ffi_read_ptr(fbox, static_cast<int64_t>(0LL));
              if ((fptr != static_cast<int64_t>(0LL))) {
                out = ben::ffi_read_cstr(fptr);
              }
            }
            ben::ffi_free(fbox);
            (void)(ben::ffi_call1(fn_destroy, matched));
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(703);
  return out;
}

int64_t ui_canvas__ft_new_face_path(int64_t st, const ben::String& path, int64_t idx) {
  BEN_TRACE_FN("ui_canvas__ft_new_face_path", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 705);
  BEN_TRACE_LINE(706);
  if (path.empty()) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(708);
  int64_t face = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(709);
  {
    auto fbox = ben::ffi_alloc(static_cast<int64_t>(8LL));
    ben::ffi_write_i64(fbox, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
    auto rc = ben::ffi_call4(ui_canvas__r64(st, static_cast<int64_t>(8LL)), ui_canvas__r64(st, static_cast<int64_t>(2LL)), ben::ffi_cstr(path), idx, fbox);
    if ((rc == static_cast<int64_t>(0LL))) {
      face = ben::ffi_read_ptr(fbox, static_cast<int64_t>(0LL));
    }
    ben::ffi_free(fbox);
  }
  BEN_TRACE_LINE(716);
  return face;
}

ben::String ui_canvas__kde_font_family(const ben::String& key, const ben::String& fallback) {
  BEN_TRACE_FN("ui_canvas__kde_font_family", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 718);
  BEN_TRACE_LINE(719);
  auto home = env__get_env_or(ben::String("HOME"), ben::String(""));
  BEN_TRACE_LINE(720);
  if (home.empty()) {
    return fallback;
  }
  BEN_TRACE_LINE(722);
  auto raw = ben::or_else(fs__read_text((ben::to_str(home) + ben::String("/.config/kdeglobals"))), ben::String(""));
  BEN_TRACE_LINE(723);
  if (raw.empty()) {
    return fallback;
  }
  BEN_TRACE_LINE(725);
  auto in_gen = false;
  BEN_TRACE_LINE(726);
  { auto __ben_iter = ben::RsValue::field_or_lines(raw);
  for (const auto& line : __ben_iter) {
    auto t = line.trim();
    if (ben::str_starts_with(t, ben::String("["))) {
      in_gen = (t == ben::String("[General]"));
    } else {
      if ((in_gen && ben::str_starts_with(t, (ben::to_str(key) + ben::String("="))))) {
        auto val = ben::ben_slice(t, (__ben_field_or_len(key) + static_cast<int64_t>(1LL)), static_cast<int64_t>(t.size())).trim();
        auto parts = ben::str_split(val, ben::String(","));
        if (((!parts.empty()) && (!ben::get_idx<0>(parts).trim().empty()))) {
          return ben::get_idx<0>(parts).trim();
        }
      }
    }
  } }
  BEN_TRACE_LINE(735);
  return fallback;
}

int64_t ui_canvas__ft_state() {
  BEN_TRACE_FN("ui_canvas__ft_state", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 737);
  BEN_TRACE_LINE(738);
  int64_t st = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(739);
  {
    st = ben::ffi_global_get(static_cast<int64_t>(2LL));
    if ((st == static_cast<int64_t>(0LL))) {
      st = ben::ffi_alloc(static_cast<int64_t>(128LL));
      ben::ffi_memset(st, static_cast<int64_t>(0LL), static_cast<int64_t>(128LL));
      auto cache = ben::ffi_alloc((static_cast<int64_t>(8192LL) * static_cast<int64_t>(64LL)));
      ben::ffi_memset(cache, static_cast<int64_t>(0LL), (static_cast<int64_t>(8192LL) * static_cast<int64_t>(64LL)));
      ui_canvas__w64(st, static_cast<int64_t>(12LL), cache);
      ben::ffi_global_set(static_cast<int64_t>(2LL), st);
    }
  }
  BEN_TRACE_LINE(748);
  if ((ui_canvas__r64(st, static_cast<int64_t>(0LL)) != static_cast<int64_t>(0LL))) {
    return st;
  }
  BEN_TRACE_LINE(750);
  ui_canvas__w64(st, static_cast<int64_t>(0LL), static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(751);
  {
    auto ft = ben::ffi_dlopen(ben::String("libfreetype.so.6"));
    if ((ft != static_cast<int64_t>(0LL))) {
      auto fn_init = ben::ffi_dlsym(ft, ben::String("FT_Init_FreeType"));
      auto fn_nf = ben::ffi_dlsym(ft, ben::String("FT_New_Face"));
      auto fn_sp = ben::ffi_dlsym(ft, ben::String("FT_Set_Pixel_Sizes"));
      auto fn_lc = ben::ffi_dlsym(ft, ben::String("FT_Load_Char"));
      auto fn_ci = ben::ffi_dlsym(ft, ben::String("FT_Get_Char_Index"));
      ui_canvas__w64(st, static_cast<int64_t>(7LL), fn_init);
      ui_canvas__w64(st, static_cast<int64_t>(8LL), fn_nf);
      ui_canvas__w64(st, static_cast<int64_t>(9LL), fn_sp);
      ui_canvas__w64(st, static_cast<int64_t>(10LL), fn_lc);
      ui_canvas__w64(st, static_cast<int64_t>(11LL), fn_ci);
      if (((((fn_init != static_cast<int64_t>(0LL)) && (fn_nf != static_cast<int64_t>(0LL))) && (fn_sp != static_cast<int64_t>(0LL))) && (fn_lc != static_cast<int64_t>(0LL)))) {
        auto lbox = ben::ffi_alloc(static_cast<int64_t>(8LL));
        ben::ffi_write_i64(lbox, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
        if ((ben::ffi_call1(fn_init, lbox) == static_cast<int64_t>(0LL))) {
          ui_canvas__w64(st, static_cast<int64_t>(2LL), ben::ffi_read_ptr(lbox, static_cast<int64_t>(0LL)));
        }
        ben::ffi_free(lbox);
      }
    }
  }
  BEN_TRACE_LINE(770);
  if ((ui_canvas__r64(st, static_cast<int64_t>(2LL)) == static_cast<int64_t>(0LL))) {
    return st;
  }
  BEN_TRACE_LINE(773);
  auto mp = ui_canvas__fc_resolve(ben::String("monospace"));
  BEN_TRACE_LINE(774);
  auto f_mono = ui_canvas__ft_new_face_path(st, mp, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(775);
  auto mbp = ui_canvas__fc_resolve(ben::String("monospace:bold"));
  BEN_TRACE_LINE(776);
  auto f_mbold = ui_canvas__ft_new_face_path(st, mbp, static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(777);
  if ((f_mbold == static_cast<int64_t>(0LL))) {
    f_mbold = f_mono;
  }
  BEN_TRACE_LINE(779);
  ui_canvas__w64(st, static_cast<int64_t>(5LL), f_mono);
  BEN_TRACE_LINE(780);
  ui_canvas__w64(st, static_cast<int64_t>(6LL), f_mbold);
  BEN_TRACE_LINE(782);
  int64_t f_reg = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(783);
  int64_t f_bold = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(784);
  auto kde_fam = ui_canvas__kde_font_family(ben::String("font"), ben::String("Inter"));
  BEN_TRACE_LINE(785);
  auto kfp = ui_canvas__fc_resolve(kde_fam);
  BEN_TRACE_LINE(786);
  if ((!kfp.empty())) {
    f_reg = ui_canvas__ft_new_face_path(st, kfp, static_cast<int64_t>(0LL));
    if ((f_reg != static_cast<int64_t>(0LL))) {
      if (ben::str_ends_with(kfp, ben::String("Inter.ttc"))) {
        f_bold = ui_canvas__ft_new_face_path(st, kfp, static_cast<int64_t>(12LL));
      }
      if ((f_bold == static_cast<int64_t>(0LL))) {
        auto kbp = ui_canvas__fc_resolve((ben::to_str(kde_fam) + ben::String(":bold")));
        if ((!kbp.empty())) {
          f_bold = ui_canvas__ft_new_face_path(st, kbp, static_cast<int64_t>(0LL));
        }
      }
    }
  }
  BEN_TRACE_LINE(796);
  if ((f_reg == static_cast<int64_t>(0LL))) {
    f_reg = ui_canvas__ft_new_face_path(st, ben::String("/run/current-system/sw/share/X11/fonts/Inter.ttc"), static_cast<int64_t>(0LL));
    if ((f_reg != static_cast<int64_t>(0LL))) {
      f_bold = ui_canvas__ft_new_face_path(st, ben::String("/run/current-system/sw/share/X11/fonts/Inter.ttc"), static_cast<int64_t>(12LL));
    }
  }
  BEN_TRACE_LINE(800);
  if ((f_reg == static_cast<int64_t>(0LL))) {
    auto sp = ui_canvas__fc_resolve(ben::String("sans-serif"));
    f_reg = ui_canvas__ft_new_face_path(st, sp, static_cast<int64_t>(0LL));
    auto sbp = ui_canvas__fc_resolve(ben::String("sans-serif:bold"));
    f_bold = ui_canvas__ft_new_face_path(st, sbp, static_cast<int64_t>(0LL));
  }
  BEN_TRACE_LINE(805);
  if ((f_reg == static_cast<int64_t>(0LL))) {
    f_reg = ben::move(f_mono);
  }
  BEN_TRACE_LINE(807);
  if ((f_bold == static_cast<int64_t>(0LL))) {
    f_bold = f_reg;
  }
  BEN_TRACE_LINE(809);
  ui_canvas__w64(st, static_cast<int64_t>(3LL), f_reg);
  BEN_TRACE_LINE(810);
  ui_canvas__w64(st, static_cast<int64_t>(4LL), f_bold);
  BEN_TRACE_LINE(811);
  if ((f_reg != static_cast<int64_t>(0LL))) {
    ui_canvas__w64(st, static_cast<int64_t>(1LL), static_cast<int64_t>(1LL));
  }
  BEN_TRACE_LINE(813);
  return st;
}

int64_t ui_canvas__next_utf8_packed(int64_t cp, int64_t n, int64_t idx) {
  BEN_TRACE_FN("ui_canvas__next_utf8_packed", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 816);
  BEN_TRACE_LINE(817);
  int64_t res = ((static_cast<int64_t>(63LL) * static_cast<int64_t>(16LL)) + static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(818);
  {
    auto b0 = ben::ffi_read_u8(cp, idx);
    if ((b0 < static_cast<int64_t>(128LL))) {
      res = ((b0 * static_cast<int64_t>(16LL)) + static_cast<int64_t>(1LL));
    } else {
      if ((((b0 / static_cast<int64_t>(32LL)) == static_cast<int64_t>(6LL)) && ((idx + static_cast<int64_t>(1LL)) < n))) {
        auto b1 = ben::ffi_read_u8(cp, (idx + static_cast<int64_t>(1LL)));
        auto code = (((b0 % static_cast<int64_t>(32LL)) * static_cast<int64_t>(64LL)) + (b1 % static_cast<int64_t>(64LL)));
        res = ((code * static_cast<int64_t>(16LL)) + static_cast<int64_t>(2LL));
      } else {
        if ((((b0 / static_cast<int64_t>(16LL)) == static_cast<int64_t>(14LL)) && ((idx + static_cast<int64_t>(2LL)) < n))) {
          auto b1 = ben::ffi_read_u8(cp, (idx + static_cast<int64_t>(1LL)));
          auto b2 = ben::ffi_read_u8(cp, (idx + static_cast<int64_t>(2LL)));
          auto code = ((((b0 % static_cast<int64_t>(16LL)) * static_cast<int64_t>(4096LL)) + ((b1 % static_cast<int64_t>(64LL)) * static_cast<int64_t>(64LL))) + (b2 % static_cast<int64_t>(64LL)));
          res = ((code * static_cast<int64_t>(16LL)) + static_cast<int64_t>(3LL));
        } else {
          if ((((b0 / static_cast<int64_t>(8LL)) == static_cast<int64_t>(30LL)) && ((idx + static_cast<int64_t>(3LL)) < n))) {
            auto b1 = ben::ffi_read_u8(cp, (idx + static_cast<int64_t>(1LL)));
            auto b2 = ben::ffi_read_u8(cp, (idx + static_cast<int64_t>(2LL)));
            auto b3 = ben::ffi_read_u8(cp, (idx + static_cast<int64_t>(3LL)));
            auto code = (((((b0 % static_cast<int64_t>(8LL)) * static_cast<int64_t>(262144LL)) + ((b1 % static_cast<int64_t>(64LL)) * static_cast<int64_t>(4096LL))) + ((b2 % static_cast<int64_t>(64LL)) * static_cast<int64_t>(64LL))) + (b3 % static_cast<int64_t>(64LL)));
            res = ((code * static_cast<int64_t>(16LL)) + static_cast<int64_t>(4LL));
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(837);
  return res;
}

int64_t ui_canvas__ft_get_glyph(int64_t st, int64_t cp, int64_t px_size, bool bold, bool mono) {
  BEN_TRACE_FN("ui_canvas__ft_get_glyph", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 839);
  BEN_TRACE_LINE(840);
  if ((ui_canvas__r64(st, static_cast<int64_t>(1LL)) == static_cast<int64_t>(0LL))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(842);
  int64_t flags = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(843);
  if (mono) {
    flags += static_cast<int64_t>(2LL);
  }
  BEN_TRACE_LINE(845);
  if (bold) {
    flags += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(847);
  auto key = (((cp * static_cast<int64_t>(131072LL)) + ((px_size % static_cast<int64_t>(32768LL)) * static_cast<int64_t>(4LL))) + flags);
  BEN_TRACE_LINE(848);
  if ((key == static_cast<int64_t>(0LL))) {
    key = static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(850);
  auto base_idx = (((key * static_cast<int64_t>(2654435761LL)) / static_cast<int64_t>(65536LL)) % static_cast<int64_t>(8192LL));
  BEN_TRACE_LINE(851);
  if ((base_idx < static_cast<int64_t>(0LL))) {
    base_idx = (-base_idx);
  }
  BEN_TRACE_LINE(853);
  auto cg = (ui_canvas__r64(st, static_cast<int64_t>(12LL)) + (base_idx * static_cast<int64_t>(64LL)));
  BEN_TRACE_LINE(854);
  int64_t probe = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(855);
  while ((probe < static_cast<int64_t>(8LL))) {
    auto cand = (ui_canvas__r64(st, static_cast<int64_t>(12LL)) + (((base_idx + probe) % static_cast<int64_t>(8192LL)) * static_cast<int64_t>(64LL)));
    auto ck = ui_canvas__r64(cand, static_cast<int64_t>(0LL));
    if ((ck == key)) {
      return cand;
    }
    if ((ck == static_cast<int64_t>(0LL))) {
      cg = cand;
      break;
    }
    probe += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(864);
  auto face = ui_canvas__r64(st, static_cast<int64_t>(3LL));
  BEN_TRACE_LINE(865);
  if (mono) {
    if ((bold && (ui_canvas__r64(st, static_cast<int64_t>(6LL)) != static_cast<int64_t>(0LL)))) {
      face = ui_canvas__r64(st, static_cast<int64_t>(6LL));
    } else {
      if ((ui_canvas__r64(st, static_cast<int64_t>(5LL)) != static_cast<int64_t>(0LL))) {
        face = ui_canvas__r64(st, static_cast<int64_t>(5LL));
      }
    }
  } else {
    if ((bold && (ui_canvas__r64(st, static_cast<int64_t>(4LL)) != static_cast<int64_t>(0LL)))) {
      face = ui_canvas__r64(st, static_cast<int64_t>(4LL));
    }
  }
  BEN_TRACE_LINE(872);
  auto fn_ci = ui_canvas__r64(st, static_cast<int64_t>(11LL));
  BEN_TRACE_LINE(873);
  if ((fn_ci != static_cast<int64_t>(0LL))) {
    {
      if ((ben::ffi_call2(fn_ci, face, cp) == static_cast<int64_t>(0LL))) {
        if ((((!mono) && (ui_canvas__r64(st, static_cast<int64_t>(5LL)) != static_cast<int64_t>(0LL))) && (ben::ffi_call2(fn_ci, ui_canvas__r64(st, static_cast<int64_t>(5LL)), cp) != static_cast<int64_t>(0LL)))) {
          if ((bold && (ui_canvas__r64(st, static_cast<int64_t>(6LL)) != static_cast<int64_t>(0LL)))) {
            face = ui_canvas__r64(st, static_cast<int64_t>(6LL));
          } else {
            face = ui_canvas__r64(st, static_cast<int64_t>(5LL));
          }
        } else {
          if (((mono && (ui_canvas__r64(st, static_cast<int64_t>(3LL)) != static_cast<int64_t>(0LL))) && (ben::ffi_call2(fn_ci, ui_canvas__r64(st, static_cast<int64_t>(3LL)), cp) != static_cast<int64_t>(0LL)))) {
            if ((bold && (ui_canvas__r64(st, static_cast<int64_t>(4LL)) != static_cast<int64_t>(0LL)))) {
              face = ui_canvas__r64(st, static_cast<int64_t>(4LL));
            } else {
              face = ui_canvas__r64(st, static_cast<int64_t>(3LL));
            }
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(886);
  auto ok = false;
  BEN_TRACE_LINE(887);
  {
    (void)(ben::ffi_call3(ui_canvas__r64(st, static_cast<int64_t>(9LL)), face, static_cast<int64_t>(0LL), px_size));
    if ((ben::ffi_call3(ui_canvas__r64(st, static_cast<int64_t>(10LL)), face, cp, static_cast<int64_t>(65540LL)) == static_cast<int64_t>(0LL))) {
      auto slot = ben::ffi_read_ptr(face, static_cast<int64_t>(152LL));
      auto adv_x = ben::ffi_read_i64(slot, static_cast<int64_t>(128LL));
      auto rows = ben::ffi_read_u32(slot, static_cast<int64_t>(152LL));
      auto bw = ben::ffi_read_u32(slot, static_cast<int64_t>(156LL));
      auto pitch = ben::ffi_read_i32(slot, static_cast<int64_t>(160LL));
      auto buf = ben::ffi_read_ptr(slot, static_cast<int64_t>(168LL));
      auto bleft = ben::ffi_read_i32(slot, static_cast<int64_t>(192LL));
      auto btop = ben::ffi_read_i32(slot, static_cast<int64_t>(196LL));
      auto old_a = ui_canvas__r64(cg, static_cast<int64_t>(6LL));
      if ((old_a != static_cast<int64_t>(0LL))) {
        ben::ffi_free(old_a);
      }
      int64_t alpha_ptr = static_cast<int64_t>(0LL);
      if ((((bw > static_cast<int64_t>(0LL)) && (rows > static_cast<int64_t>(0LL))) && (buf != static_cast<int64_t>(0LL)))) {
        alpha_ptr = ben::ffi_alloc((bw * rows));
        int64_t row = static_cast<int64_t>(0LL);
        while ((row < rows)) {
          int64_t col = static_cast<int64_t>(0LL);
          while ((col < bw)) {
            auto v = ben::ffi_read_u8(buf, ((row * pitch) + col));
            if (((v > static_cast<int64_t>(0LL)) && (v < static_cast<int64_t>(255LL)))) {
              v = (v + ((v * (static_cast<int64_t>(255LL) - v)) / static_cast<int64_t>(480LL)));
              if ((v > static_cast<int64_t>(255LL))) {
                v = static_cast<int64_t>(255LL);
              }
            }
            ben::ffi_write_u8(alpha_ptr, ((row * bw) + col), v);
            col += static_cast<int64_t>(1LL);
          }
          row += static_cast<int64_t>(1LL);
        }
      }
      ui_canvas__w64(cg, static_cast<int64_t>(0LL), key);
      ui_canvas__w64(cg, static_cast<int64_t>(1LL), adv_x);
      ui_canvas__w64(cg, static_cast<int64_t>(2LL), bw);
      ui_canvas__w64(cg, static_cast<int64_t>(3LL), rows);
      ui_canvas__w64(cg, static_cast<int64_t>(4LL), bleft);
      ui_canvas__w64(cg, static_cast<int64_t>(5LL), btop);
      ui_canvas__w64(cg, static_cast<int64_t>(6LL), alpha_ptr);
      ui_canvas__w64(cg, static_cast<int64_t>(7LL), (-static_cast<int64_t>(1LL)));
      ok = true;
    }
  }
  BEN_TRACE_LINE(927);
  if ((!ok)) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(929);
  return cg;
}

int64_t ui_canvas__default_scale() {
  BEN_TRACE_FN("ui_canvas__default_scale", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 931);
  BEN_TRACE_LINE(932);
  int64_t sc = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(933);
  auto c = ui_canvas__canvas_slot(static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(934);
  if (((c != static_cast<int64_t>(0LL)) && (ui_canvas__r64(c, static_cast<int64_t>(9LL)) != static_cast<int64_t>(0LL)))) {
    sc = ui_canvas__r64(c, static_cast<int64_t>(2LL));
  } else {
    auto s1 = ben::or_else(ben::env_get(ben::String("BENUI_SCREENSHOT")), ben::String(""));
    auto s2 = ben::or_else(ben::env_get(ben::String("SHEAF_SCREENSHOT")), ben::String(""));
    if ((s1.empty() && s2.empty())) {
      {
        auto wl_p = ben::ffi_global_get(static_cast<int64_t>(0LL));
        if ((wl_p != static_cast<int64_t>(0LL))) {
          sc = ben::ffi_read_i64(wl_p, (static_cast<int64_t>(33LL) * static_cast<int64_t>(8LL)));
        }
      }
    }
  }
  BEN_TRACE_LINE(944);
  if (((sc < static_cast<int64_t>(1LL)) || (sc > static_cast<int64_t>(4LL)))) {
    sc = static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(946);
  return sc;
}

int64_t ui_canvas__measure_text_px_scaled(const ben::String& text, int64_t px_size, int64_t sc, bool bold, bool mono) {
  BEN_TRACE_FN("ui_canvas__measure_text_px_scaled", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 948);
  BEN_TRACE_LINE(949);
  auto ps = px_size;
  BEN_TRACE_LINE(950);
  if ((ps < static_cast<int64_t>(6LL))) {
    ps = static_cast<int64_t>(13LL);
  }
  BEN_TRACE_LINE(952);
  auto scale = sc;
  BEN_TRACE_LINE(953);
  if ((scale < static_cast<int64_t>(1LL))) {
    scale = static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(955);
  auto st = ui_canvas__ft_state();
  BEN_TRACE_LINE(956);
  if ((ui_canvas__r64(st, static_cast<int64_t>(1LL)) == static_cast<int64_t>(0LL))) {
    return (__ben_field_or_len(text) * ((ps * static_cast<int64_t>(6LL)) / static_cast<int64_t>(10LL)));
  }
  BEN_TRACE_LINE(958);
  auto px = (ps * scale);
  BEN_TRACE_LINE(959);
  int64_t pen = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(960);
  auto n = __ben_field_or_len(text);
  BEN_TRACE_LINE(961);
  {
    auto cp_str = ben::ffi_cstr(text);
    int64_t i = static_cast<int64_t>(0LL);
    while ((i < n)) {
      auto pk = ui_canvas__next_utf8_packed(cp_str, n, i);
      auto code = (pk / static_cast<int64_t>(16LL));
      auto step = (pk % static_cast<int64_t>(16LL));
      i += step;
      auto cg = ui_canvas__ft_get_glyph(st, code, px, bold, mono);
      if ((cg != static_cast<int64_t>(0LL))) {
        pen += ui_canvas__r64(cg, static_cast<int64_t>(1LL));
      }
    }
  }
  BEN_TRACE_LINE(972);
  return ((pen + (static_cast<int64_t>(32LL) * scale)) / (static_cast<int64_t>(64LL) * scale));
}

int64_t ui_canvas__measure_text_px(const ben::String& text, int64_t px_size, bool bold, bool mono) {
  BEN_TRACE_FN("ui_canvas__measure_text_px", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 974);
  BEN_TRACE_LINE(975);
  return ui_canvas__measure_text_px_scaled(text, px_size, ui_canvas__default_scale(), bold, mono);
}

int64_t ui_canvas__measure_text_ink_packed(const ben::String& text, int64_t px_size, int64_t sc, bool bold, bool mono) {
  BEN_TRACE_FN("ui_canvas__measure_text_ink_packed", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 978);
  BEN_TRACE_LINE(979);
  auto ps = px_size;
  BEN_TRACE_LINE(980);
  if ((ps < static_cast<int64_t>(6LL))) {
    ps = static_cast<int64_t>(13LL);
  }
  BEN_TRACE_LINE(982);
  auto scale = sc;
  BEN_TRACE_LINE(983);
  if ((scale < static_cast<int64_t>(1LL))) {
    scale = static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(985);
  auto st = ui_canvas__ft_state();
  BEN_TRACE_LINE(986);
  if (((ui_canvas__r64(st, static_cast<int64_t>(1LL)) == static_cast<int64_t>(0LL)) || text.empty())) {
    auto w = ui_canvas__measure_text_px_scaled(text, ps, scale, bold, mono);
    return ((w * static_cast<int64_t>(65536LL)) + static_cast<int64_t>(32768LL));
  }
  BEN_TRACE_LINE(989);
  auto px = (ps * scale);
  BEN_TRACE_LINE(990);
  int64_t pen = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(991);
  int64_t min_x = static_cast<int64_t>(1000000LL);
  BEN_TRACE_LINE(992);
  int64_t max_x = (-static_cast<int64_t>(1000000LL));
  BEN_TRACE_LINE(993);
  auto n = __ben_field_or_len(text);
  BEN_TRACE_LINE(994);
  {
    auto cp_str = ben::ffi_cstr(text);
    int64_t i = static_cast<int64_t>(0LL);
    while ((i < n)) {
      auto pk = ui_canvas__next_utf8_packed(cp_str, n, i);
      auto code = (pk / static_cast<int64_t>(16LL));
      auto step = (pk % static_cast<int64_t>(16LL));
      i += step;
      auto cg = ui_canvas__ft_get_glyph(st, code, px, bold, mono);
      if ((cg != static_cast<int64_t>(0LL))) {
        auto bw = ui_canvas__r64(cg, static_cast<int64_t>(2LL));
        auto bleft = ui_canvas__r64(cg, static_cast<int64_t>(4LL));
        if ((bw > static_cast<int64_t>(0LL))) {
          auto gx0 = (((pen + static_cast<int64_t>(32LL)) / static_cast<int64_t>(64LL)) + bleft);
          auto gx1 = (gx0 + bw);
          if ((gx0 < min_x)) {
            min_x = gx0;
          }
          if ((gx1 > max_x)) {
            max_x = gx1;
          }
        }
        pen += ui_canvas__r64(cg, static_cast<int64_t>(1LL));
      }
    }
  }
  BEN_TRACE_LINE(1014);
  if ((min_x >= max_x)) {
    auto w = ((pen + (static_cast<int64_t>(32LL) * scale)) / (static_cast<int64_t>(64LL) * scale));
    return ((w * static_cast<int64_t>(65536LL)) + static_cast<int64_t>(32768LL));
  }
  BEN_TRACE_LINE(1017);
  auto ink_min_l = ((min_x + (scale / static_cast<int64_t>(2LL))) / scale);
  BEN_TRACE_LINE(1018);
  auto ink_w_l = (((max_x - min_x) + (scale / static_cast<int64_t>(2LL))) / scale);
  BEN_TRACE_LINE(1019);
  return ((ink_w_l * static_cast<int64_t>(65536LL)) + (ink_min_l + static_cast<int64_t>(32768LL)));
}

void ui_canvas__draw_text_ttf(int64_t id, int64_t lx, int64_t ly, const ben::String& text, int64_t lpx, bool bold, int64_t r, int64_t g, int64_t b, int64_t a, bool mono) {
  BEN_TRACE_FN("ui_canvas__draw_text_ttf", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 1021);
  BEN_TRACE_LINE(1022);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(1023);
  if (((c == static_cast<int64_t>(0LL)) || text.empty())) {
    return;
  }
  BEN_TRACE_LINE(1025);
  auto ps = lpx;
  BEN_TRACE_LINE(1026);
  if ((ps < static_cast<int64_t>(6LL))) {
    ps = static_cast<int64_t>(13LL);
  }
  BEN_TRACE_LINE(1028);
  auto st = ui_canvas__ft_state();
  BEN_TRACE_LINE(1029);
  if ((ui_canvas__r64(st, static_cast<int64_t>(1LL)) == static_cast<int64_t>(0LL))) {
    return;
  }
  BEN_TRACE_LINE(1031);
  auto sc = ui_canvas__r64(c, static_cast<int64_t>(2LL));
  BEN_TRACE_LINE(1032);
  auto px_size = (ps * sc);
  BEN_TRACE_LINE(1033);
  auto baseline = ((ly * sc) + ((px_size * static_cast<int64_t>(84LL)) / static_cast<int64_t>(100LL)));
  BEN_TRACE_LINE(1034);
  auto pen = ((lx * sc) * static_cast<int64_t>(64LL));
  BEN_TRACE_LINE(1035);
  auto n = __ben_field_or_len(text);
  BEN_TRACE_LINE(1036);
  {
    auto cp_str = ben::ffi_cstr(text);
    int64_t i = static_cast<int64_t>(0LL);
    while ((i < n)) {
      auto pk = ui_canvas__next_utf8_packed(cp_str, n, i);
      auto code = (pk / static_cast<int64_t>(16LL));
      auto step = (pk % static_cast<int64_t>(16LL));
      i += step;
      auto cg = ui_canvas__ft_get_glyph(st, code, px_size, bold, mono);
      if ((cg != static_cast<int64_t>(0LL))) {
        auto bw = ui_canvas__r64(cg, static_cast<int64_t>(2LL));
        auto rows = ui_canvas__r64(cg, static_cast<int64_t>(3LL));
        auto bleft = ui_canvas__r64(cg, static_cast<int64_t>(4LL));
        auto btop = ui_canvas__r64(cg, static_cast<int64_t>(5LL));
        auto ap = ui_canvas__r64(cg, static_cast<int64_t>(6LL));
        if ((((bw > static_cast<int64_t>(0LL)) && (rows > static_cast<int64_t>(0LL))) && (ap != static_cast<int64_t>(0LL)))) {
          auto gx0 = (((pen + static_cast<int64_t>(32LL)) / static_cast<int64_t>(64LL)) + bleft);
          auto gy0 = (baseline - btop);
          int64_t ry = static_cast<int64_t>(0LL);
          while ((ry < rows)) {
            int64_t rx = static_cast<int64_t>(0LL);
            while ((rx < bw)) {
              auto ga = ben::ffi_read_u8(ap, ((ry * bw) + rx));
              if ((ga > static_cast<int64_t>(0LL))) {
                ui_canvas__blend_pixel(c, (gx0 + rx), (gy0 + ry), r, g, b, ((ga * a) / static_cast<int64_t>(255LL)));
              }
              rx += static_cast<int64_t>(1LL);
            }
            ry += static_cast<int64_t>(1LL);
          }
        }
        pen += ui_canvas__r64(cg, static_cast<int64_t>(1LL));
      }
    }
  }
}

SvgLoader ui_canvas__load_svg() {
  BEN_TRACE_FN("ui_canvas__load_svg", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 1080);
  BEN_TRACE_LINE(1081);
  auto rsvg = ffi__open(ben::String("librsvg-2.so.2"));
  auto cairo = ffi__open(ben::String("libcairo.so.2"));
  return SvgLoader{rsvg, cairo, Lib__sym(rsvg, ben::String("rsvg_handle_new_from_file")), Lib__sym(rsvg, ben::String("rsvg_handle_render_document")), Lib__sym(rsvg, ben::String("g_object_unref")), Lib__sym(cairo, ben::String("cairo_image_surface_create_for_data")), Lib__sym(cairo, ben::String("cairo_surface_flush")), Lib__sym(cairo, ben::String("cairo_surface_destroy")), Lib__sym(cairo, ben::String("cairo_create")), Lib__sym(cairo, ben::String("cairo_destroy"))};
}

FontLoader ui_canvas__load_fonts() {
  BEN_TRACE_FN("ui_canvas__load_fonts", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 1135);
  BEN_TRACE_LINE(1136);
  auto ft = ffi__open(ben::String("libfreetype.so.6"));
  auto fc = ffi__open(ben::String("libfontconfig.so.1"));
  return FontLoader{ft, fc, Lib__sym(ft, ben::String("FT_Init_FreeType")), Lib__sym(ft, ben::String("FT_Done_FreeType")), Lib__sym(ft, ben::String("FT_New_Face")), Lib__sym(fc, ben::String("FcInitLoadConfigAndFonts"))};
}

ben::String ui_canvas__resolve_icon_svg(const ben::String& names_spec, int64_t px) {
  BEN_TRACE_FN("ui_canvas__resolve_icon_svg", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 1151);
  BEN_TRACE_LINE(1152);
  auto themes = ben::make_arr_or_tup(ben::String("/run/current-system/sw/share/icons/breeze-dark"), ben::String("/run/current-system/sw/share/icons/Adwaita"), ben::String("/run/current-system/sw/share/icons/breeze"), ben::String("/usr/share/icons/breeze-dark"));
  BEN_TRACE_LINE(1158);
  auto dirs = ben::make_arr_or_tup(ben::String("actions/16"), ben::String("actions/22"), ben::String("actions/24"), ben::String("actions/32"), ben::String("devices/22"), ben::String("devices/24"), ben::String("devices/32"), ben::String("devices/64"), ben::String("status/16"), ben::String("status/22"), ben::String("status/24"), ben::String("places/16"), ben::String("places/22"), ben::String("places/24"), ben::String("scalable/actions"), ben::String("scalable/devices"), ben::String("scalable/status"), ben::String("scalable/places"));
  BEN_TRACE_LINE(1165);
  if ((px >= static_cast<int64_t>(36LL))) {
    dirs = ben::make_arr_or_tup(ben::String("devices/64"), ben::String("devices/48"), ben::String("devices/32"), ben::String("devices/24"), ben::String("actions/32"), ben::String("actions/24"), ben::String("actions/22"), ben::String("actions/16"), ben::String("status/24"), ben::String("status/22"), ben::String("places/32"), ben::String("places/24"), ben::String("scalable/devices"), ben::String("scalable/actions"), ben::String("scalable/status"), ben::String("scalable/places"));
  }
  BEN_TRACE_LINE(1172);
  { auto __ben_iter = ben::str_split(names_spec, ben::String("|"));
  for (const auto& raw_nm : __ben_iter) {
    auto nm = raw_nm.trim();
    if (nm.empty()) {
      continue;
    }
    { auto __ben_iter = themes;
    for (const auto& th : __ben_iter) {
      { auto __ben_iter = dirs;
      for (const auto& d : __ben_iter) {
        auto cand = (ben::to_str(th) + ben::String("/") + ben::to_str(d) + ben::String("/") + ben::to_str(nm) + ben::String(".svg"));
        if (fs__path_exists(cand)) {
          return cand;
        }
      } }
    } }
  } }
  BEN_TRACE_LINE(1181);
  return ben::String("");
}

int64_t ui_canvas__svg_cache() {
  BEN_TRACE_FN("ui_canvas__svg_cache", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 1184);
  BEN_TRACE_LINE(1185);
  int64_t p = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1186);
  {
    p = ben::ffi_global_get(static_cast<int64_t>(3LL));
    if ((p == static_cast<int64_t>(0LL))) {
      p = ben::ffi_alloc((static_cast<int64_t>(512LL) * static_cast<int64_t>(40LL)));
      ben::ffi_memset(p, static_cast<int64_t>(0LL), (static_cast<int64_t>(512LL) * static_cast<int64_t>(40LL)));
      ben::ffi_global_set(static_cast<int64_t>(3LL), p);
    }
  }
  BEN_TRACE_LINE(1192);
  return p;
}

int64_t ui_canvas__str_hash64(const ben::String& s, int64_t salt) {
  BEN_TRACE_FN("ui_canvas__str_hash64", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 1194);
  BEN_TRACE_LINE(1195);
  int64_t h = (static_cast<int64_t>(1469598103934665603LL) + salt);
  BEN_TRACE_LINE(1196);
  auto n = __ben_field_or_len(s);
  BEN_TRACE_LINE(1197);
  {
    auto cp = ben::ffi_cstr(s);
    int64_t i = static_cast<int64_t>(0LL);
    while ((i < n)) {
      auto b = ben::ffi_read_u8(cp, i);
      h = ((h * static_cast<int64_t>(1099511628211LL)) + b);
      i += static_cast<int64_t>(1LL);
    }
  }
  BEN_TRACE_LINE(1204);
  if ((h == static_cast<int64_t>(0LL))) {
    h = static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(1206);
  return h;
}

int64_t ui_canvas__svg_get_slot(const ben::String& names_spec, int64_t px) {
  BEN_TRACE_FN("ui_canvas__svg_get_slot", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 1208);
  BEN_TRACE_LINE(1209);
  if ((names_spec.empty() || (px <= static_cast<int64_t>(0LL)))) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(1211);
  auto key = ui_canvas__str_hash64(names_spec, (px * static_cast<int64_t>(131LL)));
  BEN_TRACE_LINE(1212);
  auto base_idx = (key % static_cast<int64_t>(512LL));
  BEN_TRACE_LINE(1213);
  if ((base_idx < static_cast<int64_t>(0LL))) {
    base_idx = (-base_idx);
  }
  BEN_TRACE_LINE(1215);
  auto slot = (ui_canvas__svg_cache() + (base_idx * static_cast<int64_t>(40LL)));
  BEN_TRACE_LINE(1216);
  int64_t buf = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1217);
  auto hit = false;
  BEN_TRACE_LINE(1218);
  int64_t probe = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1219);
  while ((probe < static_cast<int64_t>(4LL))) {
    auto pi = ((base_idx + probe) % static_cast<int64_t>(512LL));
    auto cand_slot = (ui_canvas__svg_cache() + (pi * static_cast<int64_t>(40LL)));
    if ((((ui_canvas__r64(cand_slot, static_cast<int64_t>(0LL)) == key) && (ui_canvas__r64(cand_slot, static_cast<int64_t>(1LL)) == px)) && (ui_canvas__r64(cand_slot, static_cast<int64_t>(3LL)) != static_cast<int64_t>(0LL)))) {
      slot = cand_slot;
      buf = ui_canvas__r64(cand_slot, static_cast<int64_t>(3LL));
      hit = true;
      break;
    }
    if ((ui_canvas__r64(cand_slot, static_cast<int64_t>(3LL)) == static_cast<int64_t>(0LL))) {
      slot = cand_slot;
      break;
    }
    probe += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(1231);
  if (hit) {
    if ((buf == (-static_cast<int64_t>(1LL)))) {
      return static_cast<int64_t>(0LL);
    }
    return slot;
  }
  BEN_TRACE_LINE(1235);
  auto path = ui_canvas__resolve_icon_svg(names_spec, px);
  BEN_TRACE_LINE(1236);
  if (path.empty()) {
    ui_canvas__w64(slot, static_cast<int64_t>(0LL), key);
    ui_canvas__w64(slot, static_cast<int64_t>(1LL), px);
    ui_canvas__w64(slot, static_cast<int64_t>(2LL), static_cast<int64_t>(0LL));
    ui_canvas__w64(slot, static_cast<int64_t>(3LL), (-static_cast<int64_t>(1LL)));
    ui_canvas__w64(slot, static_cast<int64_t>(4LL), (-static_cast<int64_t>(1LL)));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(1243);
  auto svg = ui_canvas__load_svg();
  BEN_TRACE_LINE(1244);
  buf = SvgLoader__rasterize_file(svg, path, px);
  BEN_TRACE_LINE(1245);
  if ((buf == static_cast<int64_t>(0LL))) {
    ui_canvas__w64(slot, static_cast<int64_t>(0LL), key);
    ui_canvas__w64(slot, static_cast<int64_t>(1LL), px);
    ui_canvas__w64(slot, static_cast<int64_t>(2LL), static_cast<int64_t>(0LL));
    ui_canvas__w64(slot, static_cast<int64_t>(3LL), (-static_cast<int64_t>(1LL)));
    ui_canvas__w64(slot, static_cast<int64_t>(4LL), (-static_cast<int64_t>(1LL)));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(1252);
  auto is_sym = (ben::contains_any(names_spec, ben::String("-symbolic")) || ben::contains_any(path, ben::String("/actions/")));
  BEN_TRACE_LINE(1253);
  auto old_b = ui_canvas__r64(slot, static_cast<int64_t>(3LL));
  BEN_TRACE_LINE(1254);
  if (((old_b != static_cast<int64_t>(0LL)) && (old_b != (-static_cast<int64_t>(1LL))))) {
    {
      ben::ffi_free(old_b);
    }
  }
  BEN_TRACE_LINE(1257);
  ui_canvas__w64(slot, static_cast<int64_t>(0LL), key);
  BEN_TRACE_LINE(1258);
  ui_canvas__w64(slot, static_cast<int64_t>(1LL), px);
  BEN_TRACE_LINE(1259);
  int64_t sym_v = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1260);
  if (is_sym) {
    sym_v = static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(1262);
  ui_canvas__w64(slot, static_cast<int64_t>(2LL), sym_v);
  BEN_TRACE_LINE(1263);
  ui_canvas__w64(slot, static_cast<int64_t>(3LL), buf);
  BEN_TRACE_LINE(1264);
  ui_canvas__w64(slot, static_cast<int64_t>(4LL), (-static_cast<int64_t>(1LL)));
  BEN_TRACE_LINE(1265);
  return slot;
}

int64_t ui_canvas__img_cache() {
  BEN_TRACE_FN("ui_canvas__img_cache", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 1268);
  BEN_TRACE_LINE(1269);
  int64_t p = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1270);
  {
    p = ben::ffi_global_get(static_cast<int64_t>(8LL));
    if ((p == static_cast<int64_t>(0LL))) {
      p = ben::ffi_alloc((static_cast<int64_t>(512LL) * static_cast<int64_t>(48LL)));
      ben::ffi_memset(p, static_cast<int64_t>(0LL), (static_cast<int64_t>(512LL) * static_cast<int64_t>(48LL)));
      ben::ffi_global_set(static_cast<int64_t>(8LL), p);
    }
  }
  BEN_TRACE_LINE(1276);
  return p;
}

int64_t ui_canvas__ppm_get_slot(const ben::String& path) {
  BEN_TRACE_FN("ui_canvas__ppm_get_slot", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 1278);
  BEN_TRACE_LINE(1279);
  if (path.empty()) {
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(1281);
  auto key = ui_canvas__str_hash64(path, static_cast<int64_t>(7919LL));
  BEN_TRACE_LINE(1282);
  auto base_idx = (key % static_cast<int64_t>(512LL));
  BEN_TRACE_LINE(1283);
  if ((base_idx < static_cast<int64_t>(0LL))) {
    base_idx = (-base_idx);
  }
  BEN_TRACE_LINE(1285);
  auto slot = (ui_canvas__img_cache() + (base_idx * static_cast<int64_t>(48LL)));
  BEN_TRACE_LINE(1286);
  int64_t buf = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1287);
  auto hit = false;
  BEN_TRACE_LINE(1288);
  int64_t probe = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1289);
  while ((probe < static_cast<int64_t>(8LL))) {
    auto pi = ((base_idx + probe) % static_cast<int64_t>(512LL));
    auto cand = (ui_canvas__img_cache() + (pi * static_cast<int64_t>(48LL)));
    if (((ui_canvas__r64(cand, static_cast<int64_t>(0LL)) == key) && (ui_canvas__r64(cand, static_cast<int64_t>(3LL)) != static_cast<int64_t>(0LL)))) {
      slot = cand;
      buf = ui_canvas__r64(cand, static_cast<int64_t>(3LL));
      hit = true;
      break;
    }
    if ((ui_canvas__r64(cand, static_cast<int64_t>(3LL)) == static_cast<int64_t>(0LL))) {
      slot = cand;
      break;
    }
    probe += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(1301);
  if (hit) {
    if ((buf == (-static_cast<int64_t>(1LL)))) {
      return static_cast<int64_t>(0LL);
    }
    return slot;
  }
  BEN_TRACE_LINE(1305);
  int64_t cp = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1306);
  int64_t n = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1307);
  {
    auto h = ben::ffi_dlopen(ben::String(""));
    auto fn_open = ben::ffi_dlsym(h, ben::String("open"));
    auto fn_lseek = ben::ffi_dlsym(h, ben::String("lseek"));
    auto fn_read = ben::ffi_dlsym(h, ben::String("read"));
    auto fn_close = ben::ffi_dlsym(h, ben::String("close"));
    if (((((fn_open != static_cast<int64_t>(0LL)) && (fn_lseek != static_cast<int64_t>(0LL))) && (fn_read != static_cast<int64_t>(0LL))) && (fn_close != static_cast<int64_t>(0LL)))) {
      auto fd = ben::ffi_call2(fn_open, ben::ffi_cstr(path), static_cast<int64_t>(0LL));
      if ((fd >= static_cast<int64_t>(0LL))) {
        auto fsize = ben::ffi_call3(fn_lseek, fd, static_cast<int64_t>(0LL), static_cast<int64_t>(2LL));
        (void)(ben::ffi_call3(fn_lseek, fd, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)));
        if (((fsize >= static_cast<int64_t>(12LL)) && (fsize <= static_cast<int64_t>(16777216LL)))) {
          auto rb = ben::ffi_alloc(fsize);
          if ((rb != static_cast<int64_t>(0LL))) {
            int64_t off = static_cast<int64_t>(0LL);
            while ((off < fsize)) {
              auto got = ben::ffi_call3(fn_read, fd, (rb + off), (fsize - off));
              if ((got <= static_cast<int64_t>(0LL))) {
                break;
              }
              off += got;
            }
            cp = rb;
            n = off;
          }
        }
        (void)(ben::ffi_call1(fn_close, fd));
      }
    }
  }
  BEN_TRACE_LINE(1330);
  if (((cp == static_cast<int64_t>(0LL)) || (n < static_cast<int64_t>(12LL)))) {
    if ((cp != static_cast<int64_t>(0LL))) {
      {
        ben::ffi_free(cp);
      }
    }
    ui_canvas__w64(slot, static_cast<int64_t>(0LL), key);
    ui_canvas__w64(slot, static_cast<int64_t>(3LL), (-static_cast<int64_t>(1LL)));
    ui_canvas__w64(slot, static_cast<int64_t>(4LL), (-static_cast<int64_t>(1LL)));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(1338);
  auto is_rgb = false;
  BEN_TRACE_LINE(1339);
  auto is_gray = false;
  BEN_TRACE_LINE(1340);
  {
    auto b0 = ben::ffi_read_u8(cp, static_cast<int64_t>(0LL));
    auto b1 = ben::ffi_read_u8(cp, static_cast<int64_t>(1LL));
    is_rgb = ((b0 == static_cast<int64_t>(80LL)) && (b1 == static_cast<int64_t>(54LL)));
    is_gray = ((b0 == static_cast<int64_t>(80LL)) && (b1 == static_cast<int64_t>(53LL)));
  }
  BEN_TRACE_LINE(1345);
  if (((!is_rgb) && (!is_gray))) {
    {
      ben::ffi_free(cp);
    }
    ui_canvas__w64(slot, static_cast<int64_t>(0LL), key);
    ui_canvas__w64(slot, static_cast<int64_t>(3LL), (-static_cast<int64_t>(1LL)));
    ui_canvas__w64(slot, static_cast<int64_t>(4LL), (-static_cast<int64_t>(1LL)));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(1352);
  int64_t pos = static_cast<int64_t>(2LL);
  BEN_TRACE_LINE(1353);
  ben::Array<int64_t> nums;
  BEN_TRACE_LINE(1354);
  int64_t out_buf = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1355);
  int64_t iw = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1356);
  int64_t ih = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(1357);
  {
    while (((pos < n) && (__ben_field_or_len(nums) < static_cast<int64_t>(3LL)))) {
      auto ch = ben::ffi_read_u8(cp, pos);
      if ((ch == static_cast<int64_t>(35LL))) {
        while (((pos < n) && (ben::ffi_read_u8(cp, pos) != static_cast<int64_t>(10LL)))) {
          pos += static_cast<int64_t>(1LL);
        }
      } else {
        if (((((ch == static_cast<int64_t>(32LL)) || (ch == static_cast<int64_t>(9LL))) || (ch == static_cast<int64_t>(10LL))) || (ch == static_cast<int64_t>(13LL)))) {
          pos += static_cast<int64_t>(1LL);
        } else {
          if (((ch >= static_cast<int64_t>(48LL)) && (ch <= static_cast<int64_t>(57LL)))) {
            int64_t val = static_cast<int64_t>(0LL);
            while ((pos < n)) {
              auto d = ben::ffi_read_u8(cp, pos);
              if (((d >= static_cast<int64_t>(48LL)) && (d <= static_cast<int64_t>(57LL)))) {
                val = ((val * static_cast<int64_t>(10LL)) + (d - static_cast<int64_t>(48LL)));
                pos += static_cast<int64_t>(1LL);
              } else {
                break;
              }
            }
            nums.push_back(val);
          } else {
            pos += static_cast<int64_t>(1LL);
          }
        }
      }
    }
    if ((__ben_field_or_len(nums) >= static_cast<int64_t>(3LL))) {
      pos += static_cast<int64_t>(1LL);
      iw = ben::get_idx<0>(nums);
      ih = ben::get_idx<1>(nums);
      int64_t bpp = static_cast<int64_t>(1LL);
      if (is_rgb) {
        bpp = static_cast<int64_t>(3LL);
      }
      if ((((iw > static_cast<int64_t>(0LL)) && (ih > static_cast<int64_t>(0LL))) && ((pos + ((iw * ih) * bpp)) <= n))) {
        out_buf = ben::ffi_alloc(((iw * ih) * static_cast<int64_t>(4LL)));
        if ((out_buf != static_cast<int64_t>(0LL))) {
          auto total = (iw * ih);
          int64_t pi = static_cast<int64_t>(0LL);
          while ((pi < total)) {
            auto soff = (pos + (pi * bpp));
            auto r = ben::ffi_read_u8(cp, soff);
            auto g = r;
            auto b = r;
            if (is_rgb) {
              g = ben::ffi_read_u8(cp, (soff + static_cast<int64_t>(1LL)));
              b = ben::ffi_read_u8(cp, (soff + static_cast<int64_t>(2LL)));
            }
            ben::ffi_write_i32(out_buf, (pi * static_cast<int64_t>(4LL)), ui_canvas__pack_argb(r, g, b, static_cast<int64_t>(255LL)));
            pi += static_cast<int64_t>(1LL);
          }
        }
      }
    }
    ben::ffi_free(cp);
  }
  BEN_TRACE_LINE(1400);
  if ((out_buf == static_cast<int64_t>(0LL))) {
    ui_canvas__w64(slot, static_cast<int64_t>(0LL), key);
    ui_canvas__w64(slot, static_cast<int64_t>(3LL), (-static_cast<int64_t>(1LL)));
    ui_canvas__w64(slot, static_cast<int64_t>(4LL), (-static_cast<int64_t>(1LL)));
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(1405);
  auto old_b = ui_canvas__r64(slot, static_cast<int64_t>(3LL));
  BEN_TRACE_LINE(1406);
  if (((old_b != static_cast<int64_t>(0LL)) && (old_b != (-static_cast<int64_t>(1LL))))) {
    {
      ben::ffi_free(old_b);
    }
  }
  BEN_TRACE_LINE(1409);
  ui_canvas__w64(slot, static_cast<int64_t>(0LL), key);
  BEN_TRACE_LINE(1410);
  ui_canvas__w64(slot, static_cast<int64_t>(1LL), iw);
  BEN_TRACE_LINE(1411);
  ui_canvas__w64(slot, static_cast<int64_t>(2LL), ih);
  BEN_TRACE_LINE(1412);
  ui_canvas__w64(slot, static_cast<int64_t>(3LL), out_buf);
  BEN_TRACE_LINE(1413);
  ui_canvas__w64(slot, static_cast<int64_t>(4LL), (-static_cast<int64_t>(1LL)));
  BEN_TRACE_LINE(1414);
  return slot;
}

bool ui_canvas__draw_icon_svg(int64_t id, const ben::String& names_spec, int64_t lx, int64_t ly, int64_t lsize, int64_t tr, int64_t tg, int64_t tb, int64_t ta) {
  BEN_TRACE_FN("ui_canvas__draw_icon_svg", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 1416);
  BEN_TRACE_LINE(1417);
  auto c = ui_canvas__canvas_slot(id);
  BEN_TRACE_LINE(1418);
  if ((((c == static_cast<int64_t>(0LL)) || names_spec.empty()) || (lsize <= static_cast<int64_t>(0LL)))) {
    return false;
  }
  BEN_TRACE_LINE(1420);
  auto sc = ui_canvas__r64(c, static_cast<int64_t>(2LL));
  BEN_TRACE_LINE(1421);
  auto px = (lsize * sc);
  BEN_TRACE_LINE(1422);
  auto slot = ui_canvas__svg_get_slot(names_spec, px);
  BEN_TRACE_LINE(1423);
  if ((slot == static_cast<int64_t>(0LL))) {
    return false;
  }
  BEN_TRACE_LINE(1425);
  auto buf = ui_canvas__r64(slot, static_cast<int64_t>(3LL));
  BEN_TRACE_LINE(1426);
  auto is_sym = (ui_canvas__r64(slot, static_cast<int64_t>(2LL)) != static_cast<int64_t>(0LL));
  BEN_TRACE_LINE(1427);
  auto dx0 = (lx * sc);
  BEN_TRACE_LINE(1428);
  auto dy0 = (ly * sc);
  BEN_TRACE_LINE(1429);
  auto ua = ta;
  BEN_TRACE_LINE(1430);
  if (((ua <= static_cast<int64_t>(0LL)) || (ua > static_cast<int64_t>(255LL)))) {
    ua = static_cast<int64_t>(255LL);
  }
  BEN_TRACE_LINE(1432);
  {
    int64_t y = static_cast<int64_t>(0LL);
    while ((y < px)) {
      int64_t x = static_cast<int64_t>(0LL);
      while ((x < px)) {
        auto sp = ben::ffi_read_u32(buf, (((y * px) + x) * static_cast<int64_t>(4LL)));
        auto sa = ((sp / static_cast<int64_t>(16777216LL)) % static_cast<int64_t>(256LL));
        if ((sa > static_cast<int64_t>(0LL))) {
          auto eff_a = ((sa * ua) / static_cast<int64_t>(255LL));
          if ((eff_a > static_cast<int64_t>(0LL))) {
            auto sr = tr;
            auto sg = tg;
            auto sb = tb;
            if ((!is_sym)) {
              sr = ((sp / static_cast<int64_t>(65536LL)) % static_cast<int64_t>(256LL));
              sg = ((sp / static_cast<int64_t>(256LL)) % static_cast<int64_t>(256LL));
              sb = (sp % static_cast<int64_t>(256LL));
              if ((sa < static_cast<int64_t>(255LL))) {
                sr = ((sr * static_cast<int64_t>(255LL)) / sa);
                sg = ((sg * static_cast<int64_t>(255LL)) / sa);
                sb = ((sb * static_cast<int64_t>(255LL)) / sa);
                if ((sr > static_cast<int64_t>(255LL))) {
                  sr = static_cast<int64_t>(255LL);
                }
                if ((sg > static_cast<int64_t>(255LL))) {
                  sg = static_cast<int64_t>(255LL);
                }
                if ((sb > static_cast<int64_t>(255LL))) {
                  sb = static_cast<int64_t>(255LL);
                }
              }
            }
            ui_canvas__blend_pixel(c, (dx0 + x), (dy0 + y), sr, sg, sb, eff_a);
          }
        }
        x += static_cast<int64_t>(1LL);
      }
      y += static_cast<int64_t>(1LL);
    }
  }
  BEN_TRACE_LINE(1462);
  return true;
}

int64_t ui_canvas__kde_color_rgb(const ben::String& section, const ben::String& key, int64_t fallback_packed) {
  BEN_TRACE_FN("ui_canvas__kde_color_rgb", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 1465);
  BEN_TRACE_LINE(1466);
  auto home = ben::or_else(ben::env_get(ben::String("HOME")), ben::String(""));
  BEN_TRACE_LINE(1467);
  if (home.empty()) {
    return fallback_packed;
  }
  BEN_TRACE_LINE(1469);
  auto raw = ben::or_else(fs__read_text((ben::to_str(home) + ben::String("/.config/kdeglobals"))), ben::String(""));
  BEN_TRACE_LINE(1470);
  if (raw.empty()) {
    return fallback_packed;
  }
  BEN_TRACE_LINE(1472);
  auto hdr = (ben::String("[") + ben::to_str(section) + ben::String("]"));
  BEN_TRACE_LINE(1473);
  auto prefix = (ben::to_str(key) + ben::String("="));
  BEN_TRACE_LINE(1474);
  auto in_sec = false;
  BEN_TRACE_LINE(1475);
  { auto __ben_iter = ben::RsValue::field_or_lines(raw);
  for (const auto& ln : __ben_iter) {
    auto t = ln.trim();
    if ((t.empty() || ben::str_starts_with(t, ben::String("#")))) {
      continue;
    }
    if (ben::str_starts_with(t, ben::String("["))) {
      in_sec = (t == hdr);
      continue;
    }
    if ((in_sec && ben::str_starts_with(t, prefix))) {
      auto val = ben::ben_slice(t, __ben_field_or_len(prefix), static_cast<int64_t>(t.size())).trim();
      auto parts = ben::str_split(val, ben::String(","));
      if ((__ben_field_or_len(parts) >= static_cast<int64_t>(3LL))) {
        auto r = ben::or_else(([&](const ben::String& _s) -> ben::Option<int64_t> { char* _e = nullptr; long long _v = ::strtoll(_s.c_str(), &_e, 10); if (_e && _e != _s.c_str()) return ben::some(static_cast<int64_t>(_v)); return ben::None; }(ben::get_idx<0>(parts).trim())), (-static_cast<int64_t>(1LL)));
        auto g = ben::or_else(([&](const ben::String& _s) -> ben::Option<int64_t> { char* _e = nullptr; long long _v = ::strtoll(_s.c_str(), &_e, 10); if (_e && _e != _s.c_str()) return ben::some(static_cast<int64_t>(_v)); return ben::None; }(ben::get_idx<1>(parts).trim())), (-static_cast<int64_t>(1LL)));
        auto b = ben::or_else(([&](const ben::String& _s) -> ben::Option<int64_t> { char* _e = nullptr; long long _v = ::strtoll(_s.c_str(), &_e, 10); if (_e && _e != _s.c_str()) return ben::some(static_cast<int64_t>(_v)); return ben::None; }(ben::get_idx<2>(parts).trim())), (-static_cast<int64_t>(1LL)));
        if (((((((r >= static_cast<int64_t>(0LL)) && (r <= static_cast<int64_t>(255LL))) && (g >= static_cast<int64_t>(0LL))) && (g <= static_cast<int64_t>(255LL))) && (b >= static_cast<int64_t>(0LL))) && (b <= static_cast<int64_t>(255LL)))) {
          return (((r * static_cast<int64_t>(65536LL)) + (g * static_cast<int64_t>(256LL))) + b);
        }
      }
      break;
    }
  } }
  BEN_TRACE_LINE(1492);
  return fallback_packed;
}

