#include "ben_common.hpp"

CompositorCanvas compositor_loop__comp_canvas_new(int64_t w, int64_t h, bool nested) {
  BEN_TRACE_FN("compositor_loop__comp_canvas_new", "src/compositor_loop.ben", 25);
  BEN_TRACE_LINE(26);
  if (nested) {
    auto cid = ui__ui_canvas_new(w, h);
    auto px = ui_canvas__canvas_pixels_ptr(cid);
    return CompositorCanvas{w, h, ben::move(px), ben::move(cid)};
  }
  BEN_TRACE_LINE(30);
  auto px = [&]() { auto p = ben::ffi_alloc(((w * h) * static_cast<int64_t>(4LL)));
ben::ffi_memset(p, static_cast<int64_t>(0LL), ((w * h) * static_cast<int64_t>(4LL)));
return p;
}();
  BEN_TRACE_LINE(34);
  return CompositorCanvas{w, h, ben::move(px), static_cast<int64_t>(0LL)};
}

void compositor_loop__comp_canvas_free(CompositorCanvas& cc) {
  BEN_TRACE_FN("compositor_loop__comp_canvas_free", "src/compositor_loop.ben", 36);
  BEN_TRACE_LINE(37);
  if (((cc.ui_canvas_id == static_cast<int64_t>(0LL)) && (cc.pixels != static_cast<int64_t>(0LL)))) {
    {
      ben::ffi_free(cc.pixels);
    }
    cc.pixels = static_cast<int64_t>(0LL);
  }
}

bool compositor_loop__comp_save_png(const CompositorCanvas& cc, const ben::String& path) {
  BEN_TRACE_FN("compositor_loop__comp_save_png", "src/compositor_loop.ben", 43);
  BEN_TRACE_LINE(44);
  if ((((path.empty() || (cc.pixels == static_cast<int64_t>(0LL))) || (cc.w <= static_cast<int64_t>(0LL))) || (cc.h <= static_cast<int64_t>(0LL)))) {
    return false;
  }
  BEN_TRACE_LINE(46);
  auto ok = false;
  BEN_TRACE_LINE(47);
  {
    auto cairo = ben::ffi_dlopen(ben::String("libcairo.so.2"));
    if ((cairo != static_cast<int64_t>(0LL))) {
      auto fn_create = ben::ffi_dlsym(cairo, ben::String("cairo_image_surface_create_for_data"));
      auto fn_write_png = ben::ffi_dlsym(cairo, ben::String("cairo_surface_write_to_png"));
      auto fn_destroy = ben::ffi_dlsym(cairo, ben::String("cairo_surface_destroy"));
      if ((((fn_create != static_cast<int64_t>(0LL)) && (fn_write_png != static_cast<int64_t>(0LL))) && (fn_destroy != static_cast<int64_t>(0LL)))) {
        auto surf = ben::ffi_call5(fn_create, cc.pixels, static_cast<int64_t>(0LL), cc.w, cc.h, (cc.w * static_cast<int64_t>(4LL)));
        if ((surf != static_cast<int64_t>(0LL))) {
          auto rc = ben::ffi_call2(fn_write_png, surf, ben::ffi_cstr(path));
          (void)(ben::ffi_call1(fn_destroy, surf));
          ok = (rc == static_cast<int64_t>(0LL));
        }
      }
    }
  }
  BEN_TRACE_LINE(60);
  return ok;
}

void compositor_loop__comp_draw_wallpaper(const CompositorCanvas& cc) {
  BEN_TRACE_FN("compositor_loop__comp_draw_wallpaper", "src/compositor_loop.ben", 63);
  BEN_TRACE_LINE(64);
  if ((cc.pixels == static_cast<int64_t>(0LL))) {
    return;
  }
  BEN_TRACE_LINE(66);
  auto w = cc.w;
  BEN_TRACE_LINE(67);
  auto h = cc.h;
  BEN_TRACE_LINE(68);
  auto px = cc.pixels;
  BEN_TRACE_LINE(69);
  {
    int64_t y = static_cast<int64_t>(0LL);
    while ((y < h)) {
      auto r = (static_cast<int64_t>(18LL) + ((y * static_cast<int64_t>(9LL)) / h));
      auto g = (static_cast<int64_t>(22LL) + ((y * static_cast<int64_t>(12LL)) / h));
      auto b = (static_cast<int64_t>(34LL) + ((y * static_cast<int64_t>(18LL)) / h));
      auto col = ((((static_cast<int64_t>(255LL) << static_cast<int64_t>(24LL)) | (r << static_cast<int64_t>(16LL))) | (g << static_cast<int64_t>(8LL))) | b);
      auto row_off = ((y * w) * static_cast<int64_t>(4LL));
      int64_t x = static_cast<int64_t>(0LL);
      while ((x < w)) {
        ben::ffi_write_i32(px, (row_off + (x * static_cast<int64_t>(4LL))), col);
        x += static_cast<int64_t>(1LL);
      }
      y += static_cast<int64_t>(1LL);
    }
  }
}

void compositor_loop__comp_fill_rect(const CompositorCanvas& cc, int64_t rx, int64_t ry, int64_t rw, int64_t rh, int64_t r, int64_t g, int64_t b) {
  BEN_TRACE_FN("compositor_loop__comp_fill_rect", "src/compositor_loop.ben", 85);
  BEN_TRACE_LINE(86);
  if ((((cc.pixels == static_cast<int64_t>(0LL)) || (rw <= static_cast<int64_t>(0LL))) || (rh <= static_cast<int64_t>(0LL)))) {
    return;
  }
  BEN_TRACE_LINE(88);
  auto x0 = rx;
  BEN_TRACE_LINE(89);
  auto y0 = ry;
  BEN_TRACE_LINE(90);
  auto x1 = (rx + rw);
  BEN_TRACE_LINE(91);
  auto y1 = (ry + rh);
  BEN_TRACE_LINE(92);
  if ((x0 < static_cast<int64_t>(0LL))) {
    x0 = static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(94);
  if ((y0 < static_cast<int64_t>(0LL))) {
    y0 = static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(96);
  if ((x1 > cc.w)) {
    x1 = cc.w;
  }
  BEN_TRACE_LINE(98);
  if ((y1 > cc.h)) {
    y1 = cc.h;
  }
  BEN_TRACE_LINE(100);
  if (((x0 >= x1) || (y0 >= y1))) {
    return;
  }
  BEN_TRACE_LINE(102);
  auto col = ((((static_cast<int64_t>(255LL) << static_cast<int64_t>(24LL)) | ((r & static_cast<int64_t>(255LL)) << static_cast<int64_t>(16LL))) | ((g & static_cast<int64_t>(255LL)) << static_cast<int64_t>(8LL))) | (b & static_cast<int64_t>(255LL)));
  BEN_TRACE_LINE(103);
  auto px = cc.pixels;
  BEN_TRACE_LINE(104);
  auto w = cc.w;
  BEN_TRACE_LINE(105);
  {
    auto y = y0;
    while ((y < y1)) {
      auto row_off = ((y * w) * static_cast<int64_t>(4LL));
      auto x = x0;
      while ((x < x1)) {
        ben::ffi_write_i32(px, (row_off + (x * static_cast<int64_t>(4LL))), col);
        x += static_cast<int64_t>(1LL);
      }
      y += static_cast<int64_t>(1LL);
    }
  }
}

void compositor_loop__comp_blit_surface(const CompositorCanvas& cc, const WlSurface& sf) {
  BEN_TRACE_FN("compositor_loop__comp_blit_surface", "src/compositor_loop.ben", 116);
  BEN_TRACE_LINE(117);
  if ((((((cc.pixels == static_cast<int64_t>(0LL)) || (sf.committed_pixels == static_cast<int64_t>(0LL))) || (sf.buf_w <= static_cast<int64_t>(0LL))) || (sf.buf_h <= static_cast<int64_t>(0LL))) || (sf.buf_stride <= static_cast<int64_t>(0LL)))) {
    return;
  }
  BEN_TRACE_LINE(119);
  auto dx = sf.layout_x;
  BEN_TRACE_LINE(120);
  auto dy = sf.layout_y;
  BEN_TRACE_LINE(121);
  auto copy_w = sf.buf_w;
  BEN_TRACE_LINE(122);
  auto copy_h = sf.buf_h;
  BEN_TRACE_LINE(123);
  if (((sf.layout_w > static_cast<int64_t>(0LL)) && (copy_w > sf.layout_w))) {
    copy_w = sf.layout_w;
  }
  BEN_TRACE_LINE(125);
  if (((sf.layout_h > static_cast<int64_t>(0LL)) && (copy_h > sf.layout_h))) {
    copy_h = sf.layout_h;
  }
  BEN_TRACE_LINE(128);
  auto dst_px = cc.pixels;
  BEN_TRACE_LINE(129);
  auto src_px = sf.committed_pixels;
  BEN_TRACE_LINE(130);
  auto dst_w = cc.w;
  BEN_TRACE_LINE(131);
  auto dst_h = cc.h;
  BEN_TRACE_LINE(132);
  auto src_stride = sf.buf_stride;
  BEN_TRACE_LINE(133);
  auto is_xrgb = (sf.buf_format == static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(135);
  {
    int64_t sy = static_cast<int64_t>(0LL);
    while ((sy < copy_h)) {
      auto ty = (dy + sy);
      if (((ty >= static_cast<int64_t>(0LL)) && (ty < dst_h))) {
        auto srow = (sy * src_stride);
        auto drow = ((ty * dst_w) * static_cast<int64_t>(4LL));
        if (is_xrgb) {
          int64_t sx = static_cast<int64_t>(0LL);
          while ((sx < copy_w)) {
            auto tx = (dx + sx);
            if (((tx >= static_cast<int64_t>(0LL)) && (tx < dst_w))) {
              auto sp = ben::ffi_read_u32(src_px, (srow + (sx * static_cast<int64_t>(4LL))));
              ben::ffi_write_i32(dst_px, (drow + (tx * static_cast<int64_t>(4LL))), (sp | (-static_cast<int64_t>(16777216LL))));
            }
            sx += static_cast<int64_t>(1LL);
          }
        } else {
          int64_t sx = static_cast<int64_t>(0LL);
          while ((sx < copy_w)) {
            auto tx = (dx + sx);
            if (((tx >= static_cast<int64_t>(0LL)) && (tx < dst_w))) {
              auto sp = ben::ffi_read_u32(src_px, (srow + (sx * static_cast<int64_t>(4LL))));
              auto sa = ((sp >> static_cast<int64_t>(24LL)) & static_cast<int64_t>(255LL));
              if ((sa == static_cast<int64_t>(255LL))) {
                ben::ffi_write_i32(dst_px, (drow + (tx * static_cast<int64_t>(4LL))), sp);
              } else {
                if ((sa > static_cast<int64_t>(0LL))) {
                  auto dp = ben::ffi_read_u32(dst_px, (drow + (tx * static_cast<int64_t>(4LL))));
                  auto inv = (static_cast<int64_t>(255LL) - sa);
                  auto sr = ((sp >> static_cast<int64_t>(16LL)) & static_cast<int64_t>(255LL));
                  auto sg = ((sp >> static_cast<int64_t>(8LL)) & static_cast<int64_t>(255LL));
                  auto sb = (sp & static_cast<int64_t>(255LL));
                  auto dr = ((dp >> static_cast<int64_t>(16LL)) & static_cast<int64_t>(255LL));
                  auto dg = ((dp >> static_cast<int64_t>(8LL)) & static_cast<int64_t>(255LL));
                  auto db = (dp & static_cast<int64_t>(255LL));
                  auto out_r = (sr + ((dr * inv) / static_cast<int64_t>(255LL)));
                  auto out_g = (sg + ((dg * inv) / static_cast<int64_t>(255LL)));
                  auto out_b = (sb + ((db * inv) / static_cast<int64_t>(255LL)));
                  if ((out_r > static_cast<int64_t>(255LL))) {
                    out_r = static_cast<int64_t>(255LL);
                  }
                  if ((out_g > static_cast<int64_t>(255LL))) {
                    out_g = static_cast<int64_t>(255LL);
                  }
                  if ((out_b > static_cast<int64_t>(255LL))) {
                    out_b = static_cast<int64_t>(255LL);
                  }
                  auto out_p = ((((static_cast<int64_t>(255LL) << static_cast<int64_t>(24LL)) | (out_r << static_cast<int64_t>(16LL))) | (out_g << static_cast<int64_t>(8LL))) | out_b);
                  ben::ffi_write_i32(dst_px, (drow + (tx * static_cast<int64_t>(4LL))), out_p);
                }
              }
            }
            sx += static_cast<int64_t>(1LL);
          }
        }
      }
      sy += static_cast<int64_t>(1LL);
    }
  }
}

void compositor_loop__comp_update_layout(WlServer& srv, ben::Array<WorkspaceState>& workspaces, int64_t active_ws_idx, int64_t gap) {
  BEN_TRACE_FN("compositor_loop__comp_update_layout", "src/compositor_loop.ben", 184);
  BEN_TRACE_LINE(185);
  auto out_w = srv.output_w;
  BEN_TRACE_LINE(186);
  auto out_h = srv.output_h;
  BEN_TRACE_LINE(187);
  int64_t work_x = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(188);
  int64_t work_y = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(189);
  auto work_w = out_w;
  BEN_TRACE_LINE(190);
  auto work_h = out_h;
  BEN_TRACE_LINE(193);
  int64_t si = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(194);
  while ((si < __ben_field_or_len(srv.surfaces))) {
    auto sf = srv.surfaces[si];
    if (((!sf.closed) && (sf.role == ben::String("layer_surface")))) {
      auto lw = sf.buf_w;
      auto lh = sf.buf_h;
      if ((lw <= static_cast<int64_t>(0LL))) {
        lw = sf.req_w;
      }
      if ((lh <= static_cast<int64_t>(0LL))) {
        lh = sf.req_h;
      }
      if ((lw <= static_cast<int64_t>(0LL))) {
        lw = out_w;
      }
      if ((lh <= static_cast<int64_t>(0LL))) {
        lh = static_cast<int64_t>(36LL);
      }
      int64_t lx = static_cast<int64_t>(0LL);
      int64_t ly = static_cast<int64_t>(0LL);
      auto anc = sf.anchor;
      if (((anc & static_cast<int64_t>(12LL)) == static_cast<int64_t>(12LL))) {
        lx = sf.margin_left;
        if ((sf.req_w == static_cast<int64_t>(0LL))) {
          lw = ((out_w - sf.margin_left) - sf.margin_right);
        }
      } else {
        if (((anc & static_cast<int64_t>(4LL)) != static_cast<int64_t>(0LL))) {
          lx = sf.margin_left;
        } else {
          if (((anc & static_cast<int64_t>(8LL)) != static_cast<int64_t>(0LL))) {
            lx = ((out_w - lw) - sf.margin_right);
          } else {
            lx = ((out_w - lw) / static_cast<int64_t>(2LL));
          }
        }
      }
      if (((anc & static_cast<int64_t>(3LL)) == static_cast<int64_t>(3LL))) {
        ly = sf.margin_top;
        if ((sf.req_h == static_cast<int64_t>(0LL))) {
          lh = ((out_h - sf.margin_top) - sf.margin_bottom);
        }
      } else {
        if (((anc & static_cast<int64_t>(1LL)) != static_cast<int64_t>(0LL))) {
          ly = sf.margin_top;
        } else {
          if (((anc & static_cast<int64_t>(2LL)) != static_cast<int64_t>(0LL))) {
            ly = ((out_h - lh) - sf.margin_bottom);
          } else {
            ly = ((out_h - lh) / static_cast<int64_t>(2LL));
          }
        }
      }
      sf.layout_x = lx;
      sf.layout_y = ly;
      sf.layout_w = lw;
      sf.layout_h = lh;
      srv.surfaces.set(si, sf);
      if ((sf.exclusive_zone > static_cast<int64_t>(0LL))) {
        if ((((anc & static_cast<int64_t>(1LL)) != static_cast<int64_t>(0LL)) && ((anc & static_cast<int64_t>(2LL)) == static_cast<int64_t>(0LL)))) {
          work_y += sf.exclusive_zone;
          work_h -= sf.exclusive_zone;
        } else {
          if ((((anc & static_cast<int64_t>(2LL)) != static_cast<int64_t>(0LL)) && ((anc & static_cast<int64_t>(1LL)) == static_cast<int64_t>(0LL)))) {
            work_h -= sf.exclusive_zone;
          } else {
            if ((((anc & static_cast<int64_t>(4LL)) != static_cast<int64_t>(0LL)) && ((anc & static_cast<int64_t>(8LL)) == static_cast<int64_t>(0LL)))) {
              work_x += sf.exclusive_zone;
              work_w -= sf.exclusive_zone;
            } else {
              if ((((anc & static_cast<int64_t>(8LL)) != static_cast<int64_t>(0LL)) && ((anc & static_cast<int64_t>(4LL)) == static_cast<int64_t>(0LL)))) {
                work_w -= sf.exclusive_zone;
              }
            }
          }
        }
      }
    }
    si += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(251);
  if ((work_w < static_cast<int64_t>(200LL))) {
    work_w = static_cast<int64_t>(200LL);
  }
  BEN_TRACE_LINE(253);
  if ((work_h < static_cast<int64_t>(200LL))) {
    work_h = static_cast<int64_t>(200LL);
  }
  BEN_TRACE_LINE(257);
  ben::Array<int64_t> live_gids;
  BEN_TRACE_LINE(258);
  { auto __ben_iter = srv.surfaces;
  for (const auto& sf : __ben_iter) {
    if (((((!sf.closed) && (sf.role == ben::String("xdg_toplevel"))) && (sf.mapped || sf.configured_sent)) && (!sf.minimized))) {
      live_gids.push_back(sf.global_id);
    }
  } }
  BEN_TRACE_LINE(262);
  if (live_gids.empty()) {
    return;
  }
  BEN_TRACE_LINE(265);
  auto ws = workspaces[active_ws_idx];
  BEN_TRACE_LINE(266);
  ws.dock_tree = DockTree{{}, (-static_cast<int64_t>(1LL)), (-static_cast<int64_t>(1LL))};
  BEN_TRACE_LINE(267);
  ben::Array<WindowTile> tiles;
  BEN_TRACE_LINE(268);
  int64_t next_tid = static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(269);
  ben::Array<int64_t> gid_to_tid;
  BEN_TRACE_LINE(271);
  { auto __ben_iter = live_gids;
  for (const auto& gid : __ben_iter) {
    auto idx = wl_server__wl_find_surface_by_gid(srv, gid);
    auto sf = srv.surfaces[idx];
    auto tid = layout__dock_split_focused(ws, tiles, next_tid, ben::String("h"), sf.app_id, sf.title);
    gid_to_tid.push_back(tid);
    if ((sf.maximized && (__ben_field_or_len(tiles) > static_cast<int64_t>(0LL)))) {
      auto last_t = tiles[(__ben_field_or_len(tiles) - static_cast<int64_t>(1LL))];
      last_t.maximized = true;
      tiles.set((__ben_field_or_len(tiles) - static_cast<int64_t>(1LL)), last_t);
    }
  } }
  BEN_TRACE_LINE(281);
  layout__dock_compute_layout(ws, tiles, (work_x + gap), (work_y + gap), (work_w - (gap * static_cast<int64_t>(2LL))), (work_h - (gap * static_cast<int64_t>(2LL))), gap);
  BEN_TRACE_LINE(282);
  workspaces.set(active_ws_idx, ws);
  BEN_TRACE_LINE(285);
  int64_t k = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(286);
  while ((k < __ben_field_or_len(live_gids))) {
    auto gid = live_gids[k];
    auto tid = gid_to_tid[k];
    { auto __ben_iter = tiles;
    for (const auto& wt : __ben_iter) {
      if ((wt.id == tid)) {
        wl_server__wl_configure_surface_size(srv, gid, wt.x, wt.y, wt.w, wt.h);
        break;
      }
    } }
    k += static_cast<int64_t>(1LL);
  }
}

void compositor_loop__comp_render_frame(const CompositorCanvas& cc, const WlServer& srv) {
  BEN_TRACE_FN("compositor_loop__comp_render_frame", "src/compositor_loop.ben", 296);
  BEN_TRACE_LINE(297);
  compositor_loop__comp_draw_wallpaper(cc);
  BEN_TRACE_LINE(300);
  { auto __ben_iter = srv.surfaces;
  for (const auto& sf : __ben_iter) {
    if (((((!sf.closed) && sf.mapped) && (sf.role == ben::String("layer_surface"))) && ((sf.layer == static_cast<int64_t>(0LL)) || (sf.layer == static_cast<int64_t>(1LL))))) {
      compositor_loop__comp_blit_surface(cc, sf);
    }
  } }
  BEN_TRACE_LINE(305);
  { auto __ben_iter = srv.surfaces;
  for (const auto& sf : __ben_iter) {
    if (((((!sf.closed) && sf.mapped) && (sf.role == ben::String("xdg_toplevel"))) && (!sf.minimized))) {
      auto is_foc = (srv.focused_surface_gid == sf.global_id);
      if (is_foc) {
        compositor_loop__comp_fill_rect(cc, (sf.layout_x - static_cast<int64_t>(2LL)), (sf.layout_y - static_cast<int64_t>(2LL)), (sf.layout_w + static_cast<int64_t>(4LL)), (sf.layout_h + static_cast<int64_t>(4LL)), static_cast<int64_t>(10LL), static_cast<int64_t>(132LL), static_cast<int64_t>(255LL));
      } else {
        compositor_loop__comp_fill_rect(cc, (sf.layout_x - static_cast<int64_t>(1LL)), (sf.layout_y - static_cast<int64_t>(1LL)), (sf.layout_w + static_cast<int64_t>(2LL)), (sf.layout_h + static_cast<int64_t>(2LL)), static_cast<int64_t>(58LL), static_cast<int64_t>(64LL), static_cast<int64_t>(82LL));
      }
      compositor_loop__comp_blit_surface(cc, sf);
    }
  } }
  BEN_TRACE_LINE(315);
  { auto __ben_iter = srv.surfaces;
  for (const auto& sf : __ben_iter) {
    if (((((!sf.closed) && sf.mapped) && (sf.role == ben::String("layer_surface"))) && ((sf.layer == static_cast<int64_t>(2LL)) || (sf.layer == static_cast<int64_t>(3LL))))) {
      compositor_loop__comp_blit_surface(cc, sf);
    }
  } }
}

void compositor_loop__comp_draw_cursor(const CompositorCanvas& cc, int64_t cx, int64_t cy) {
  BEN_TRACE_FN("compositor_loop__comp_draw_cursor", "src/compositor_loop.ben", 320);
  BEN_TRACE_LINE(321);
  if ((cc.pixels == static_cast<int64_t>(0LL))) {
    return;
  }
  BEN_TRACE_LINE(324);
  int64_t row = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(325);
  while ((row < static_cast<int64_t>(14LL))) {
    auto span = (row + static_cast<int64_t>(1LL));
    if ((row >= static_cast<int64_t>(10LL))) {
      span = (static_cast<int64_t>(14LL) - row);
    }
    int64_t col = static_cast<int64_t>(0LL);
    while ((col < span)) {
      auto px = (cx + col);
      auto py = (cy + row);
      if (((((px >= static_cast<int64_t>(0LL)) && (px < cc.w)) && (py >= static_cast<int64_t>(0LL))) && (py < cc.h))) {
        auto is_edge = ((((col == static_cast<int64_t>(0LL)) || (col == (span - static_cast<int64_t>(1LL)))) || (row == static_cast<int64_t>(0LL))) || (row == static_cast<int64_t>(13LL)));
        int64_t argb = (-static_cast<int64_t>(1LL));
        if (is_edge) {
          argb = ((((static_cast<int64_t>(255LL) << static_cast<int64_t>(24LL)) | (static_cast<int64_t>(16LL) << static_cast<int64_t>(16LL))) | (static_cast<int64_t>(20LL) << static_cast<int64_t>(8LL))) | static_cast<int64_t>(28LL));
        }
        {
          ben::ffi_write_i32(cc.pixels, (((py * cc.w) + px) * static_cast<int64_t>(4LL)), argb);
        }
      }
      col += static_cast<int64_t>(1LL);
    }
    row += static_cast<int64_t>(1LL);
  }
}

void compositor_loop__comp_poll_fds(const WlServer& srv, const IpcServerState& ipc_st, const InputBackend& inp, int64_t timeout_ms) {
  BEN_TRACE_FN("compositor_loop__comp_poll_fds", "src/compositor_loop.ben", 344);
  BEN_TRACE_LINE(345);
  ben::Array<int64_t> fds;
  BEN_TRACE_LINE(346);
  if ((srv.listen_fd >= static_cast<int64_t>(0LL))) {
    fds.push_back(srv.listen_fd);
  }
  BEN_TRACE_LINE(348);
  if ((ipc_st.listen_fd >= static_cast<int64_t>(0LL))) {
    fds.push_back(ipc_st.listen_fd);
  }
  BEN_TRACE_LINE(350);
  { auto __ben_iter = srv.clients;
  for (const auto& c : __ben_iter) {
    if ((c.alive && (c.fd >= static_cast<int64_t>(0LL)))) {
      fds.push_back(c.fd);
    }
  } }
  BEN_TRACE_LINE(353);
  { auto __ben_iter = input_backend__input_collect_fds(inp);
  for (const auto& ifd : __ben_iter) {
    fds.push_back(ifd);
  } }
  BEN_TRACE_LINE(355);
  if (fds.empty()) {
    return;
  }
  BEN_TRACE_LINE(357);
  {
    auto n = __ben_field_or_len(fds);
    auto pfds = ben::ffi_alloc((n * static_cast<int64_t>(8LL)));
    int64_t i = static_cast<int64_t>(0LL);
    while ((i < n)) {
      ben::ffi_write_i32(pfds, (i * static_cast<int64_t>(8LL)), fds[i]);
      ben::ffi_write_u8(pfds, ((i * static_cast<int64_t>(8LL)) + static_cast<int64_t>(4LL)), static_cast<int64_t>(1LL));
      ben::ffi_write_u8(pfds, ((i * static_cast<int64_t>(8LL)) + static_cast<int64_t>(5LL)), static_cast<int64_t>(0LL));
      ben::ffi_write_u8(pfds, ((i * static_cast<int64_t>(8LL)) + static_cast<int64_t>(6LL)), static_cast<int64_t>(0LL));
      ben::ffi_write_u8(pfds, ((i * static_cast<int64_t>(8LL)) + static_cast<int64_t>(7LL)), static_cast<int64_t>(0LL));
      i += static_cast<int64_t>(1LL);
    }
    (void)(ben::ffi_call3(srv.libc.fn_poll, pfds, n, timeout_ms));
    ben::ffi_free(pfds);
  }
}

int64_t compositor_loop__compositor_run(const ArborConfig& cfg, bool headless, bool drm_requested, const ben::String& screenshot_path, int64_t out_w_req, int64_t out_h_req) {
  BEN_TRACE_FN("compositor_loop__compositor_run", "src/compositor_loop.ben", 373);
  BEN_TRACE_LINE(375);
  auto host_wdisp = env__get_env_or(ben::String("WAYLAND_DISPLAY"), ben::String(""));
  BEN_TRACE_LINE(376);
  auto wdisp = env__get_env_or(ben::String("ARBOR_WAYLAND_DISPLAY"), ben::String(""));
  BEN_TRACE_LINE(377);
  auto out_w = out_w_req;
  BEN_TRACE_LINE(378);
  auto out_h = out_h_req;
  BEN_TRACE_LINE(379);
  auto nested_host = false;
  BEN_TRACE_LINE(380);
  auto drm = drm_backend___drm_empty_backend();
  BEN_TRACE_LINE(381);
  auto inp = input_backend__input_empty(out_w, out_h);
  BEN_TRACE_LINE(383);
  auto want_drm = (drm_requested || ((((!headless) && host_wdisp.empty()) && (env__get_env_or(ben::String("ARBOR_HEADLESS"), ben::String("")) != ben::String("1"))) && drm_backend__drm_is_available()));
  BEN_TRACE_LINE(384);
  if (want_drm) {
    drm = drm_backend__drm_init(ben::String(""));
    if (drm.active) {
      out_w = drm.width;
      out_h = drm.height;
      inp = input_backend__input_init(out_w, out_h);
      if (wdisp.empty()) {
        wdisp = ben::String("wayland-0");
      }
    } else {
      if (drm_requested) {
        ben::print(ben::String("ERROR arbor-ben: --drm requested but DRM/KMS initialization failed"));
        return static_cast<int64_t>(1LL);
      }
    }
  }
  BEN_TRACE_LINE(396);
  if ((((!drm.active) && (!headless)) && (!host_wdisp.empty()))) {
    if (ui__ui_window_open_app(ben::String("Arbor Compositor"), ben::String("io.github.benwbooth.Arbor"), false)) {
      nested_host = true;
    }
  }
  BEN_TRACE_LINE(400);
  if ((wdisp.empty() || ((!host_wdisp.empty()) && (wdisp == host_wdisp)))) {
    wdisp = ben::String("wayland-arbor-0");
  }
  BEN_TRACE_LINE(403);
  auto srv = wl_server__wl_server_start(wdisp, out_w, out_h);
  BEN_TRACE_LINE(404);
  if ((srv.listen_fd < static_cast<int64_t>(0LL))) {
    ben::print((ben::String("ERROR arbor-ben: failed to bind Wayland socket at ") + ben::to_str(srv.socket_path)));
    input_backend__input_shutdown(inp);
    drm_backend__drm_shutdown(drm);
    return static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(410);
  auto ipc_st = ipc_server__ipc_server_start(srv.libc, srv.display_name);
  BEN_TRACE_LINE(411);
  auto workspaces = layout__dock_default_workspaces();
  BEN_TRACE_LINE(412);
  int64_t active_ws_idx = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(413);
  auto overview_open = false;
  BEN_TRACE_LINE(414);
  auto should_quit = false;
  BEN_TRACE_LINE(415);
  auto gap = cfg.gaps;
  BEN_TRACE_LINE(416);
  if (((gap < static_cast<int64_t>(0LL)) || (gap > static_cast<int64_t>(48LL)))) {
    gap = static_cast<int64_t>(8LL);
  }
  BEN_TRACE_LINE(419);
  auto cc = compositor_loop__comp_canvas_new(out_w, out_h, nested_host);
  BEN_TRACE_LINE(420);
  compositor_loop__comp_render_frame(cc, srv);
  BEN_TRACE_LINE(421);
  if (drm.active) {
    compositor_loop__comp_draw_cursor(cc, inp.ptr_x, inp.ptr_y);
    (void)(drm_backend__drm_present(drm, cc.pixels, cc.w, cc.h));
  }
  BEN_TRACE_LINE(424);
  if ((!screenshot_path.empty())) {
    (void)(compositor_loop__comp_save_png(cc, screenshot_path));
  }
  BEN_TRACE_LINE(427);
  auto backend_tag = ben::String("headless");
  BEN_TRACE_LINE(428);
  if (drm.active) {
    backend_tag = (ben::String("drm:") + ben::to_str(drm.connector_name));
  } else {
    if (nested_host) {
      backend_tag = ben::String("nested");
    }
  }
  BEN_TRACE_LINE(432);
  ben::print((ben::String("INFO arbor-ben: Wayland compositor ready (backend=") + ben::to_str(backend_tag) + ben::String(", WAYLAND_DISPLAY=") + ben::to_str(srv.display_name) + ben::String(", socket=") + ben::to_str(srv.socket_path) + ben::String(", ARBOR_SOCKET=") + ben::to_str(ipc_st.socket_path) + ben::String(", ") + ben::to_str(out_w) + ben::String("x") + ben::to_str(out_h) + ben::String(", headless=") + ben::to_str(headless) + ben::String(")")));
  BEN_TRACE_LINE(434);
  auto max_ms_str = env__get_env_or(ben::String("ARBOR_MAX_MS"), ben::String(""));
  BEN_TRACE_LINE(435);
  int64_t max_ms = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(436);
  if ((!max_ms_str.empty())) {
    int64_t k = static_cast<int64_t>(0LL);
    while ((k < __ben_field_or_len(max_ms_str))) {
      auto b = ben::str_byte_at(max_ms_str, k);
      if (((b >= static_cast<int64_t>(48LL)) && (b <= static_cast<int64_t>(57LL)))) {
        max_ms = ((max_ms * static_cast<int64_t>(10LL)) + (b - static_cast<int64_t>(48LL)));
      }
      k += static_cast<int64_t>(1LL);
    }
  }
  BEN_TRACE_LINE(443);
  auto start_ms = wl_server__wl_now_ms(srv.libc);
  BEN_TRACE_LINE(445);
  while ((!should_quit)) {
    compositor_loop__comp_poll_fds(srv, ipc_st, inp, static_cast<int64_t>(16LL));
    if (inp.active) {
      input_backend__input_dispatch(inp, srv, workspaces, active_ws_idx, overview_open, should_quit);
    }
    wl_server__wl_server_dispatch(srv);
    wl_server__wl_server_health_check(srv);
    ipc_server__ipc_server_dispatch(ipc_st, srv, cfg, workspaces, active_ws_idx, overview_open, should_quit);
    if (srv.needs_composite) {
      srv.needs_composite = false;
      compositor_loop__comp_update_layout(srv, workspaces, active_ws_idx, gap);
      compositor_loop__comp_render_frame(cc, srv);
      if (drm.active) {
        compositor_loop__comp_draw_cursor(cc, inp.ptr_x, inp.ptr_y);
        (void)(drm_backend__drm_present(drm, cc.pixels, cc.w, cc.h));
      }
      wl_server__wl_server_finish_frame(srv);
      if ((!screenshot_path.empty())) {
        (void)(compositor_loop__comp_save_png(cc, screenshot_path));
      }
      if ((nested_host && (cc.ui_canvas_id > static_cast<int64_t>(0LL)))) {
        (void)(ui__ui_window_present(cc.ui_canvas_id));
      }
    }
    if ((max_ms > static_cast<int64_t>(0LL))) {
      auto now_ms = wl_server__wl_now_ms(srv.libc);
      if (((now_ms - start_ms) >= max_ms)) {
        should_quit = true;
      }
    }
  }
  BEN_TRACE_LINE(471);
  if ((!screenshot_path.empty())) {
    compositor_loop__comp_render_frame(cc, srv);
    (void)(compositor_loop__comp_save_png(cc, screenshot_path));
  }
  BEN_TRACE_LINE(475);
  compositor_loop__comp_canvas_free(cc);
  BEN_TRACE_LINE(476);
  input_backend__input_shutdown(inp);
  BEN_TRACE_LINE(477);
  drm_backend__drm_shutdown(drm);
  BEN_TRACE_LINE(478);
  ipc_server__ipc_server_shutdown(ipc_st, srv.libc);
  BEN_TRACE_LINE(479);
  wl_server__wl_server_shutdown(srv);
  BEN_TRACE_LINE(480);
  return static_cast<int64_t>(0LL);
}

