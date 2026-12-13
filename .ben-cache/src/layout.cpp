#include "ben_common.hpp"

CameraState layout__camera_default() {
  BEN_TRACE_FN("layout__camera_default", "src/layout.ben", 73);
  BEN_TRACE_LINE(74);
  return CameraState{ben::String("follow"), static_cast<int64_t>(100LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), ben::make_arr_or_tup(SavedCameraView{ben::String("Default"), ben::String("follow"), static_cast<int64_t>(100LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, SavedCameraView{ben::String("Overview Wide"), ben::String("show-all"), static_cast<int64_t>(72LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, SavedCameraView{ben::String("Detail Focus"), ben::String("framed"), static_cast<int64_t>(125LL), static_cast<int64_t>(40LL), static_cast<int64_t>(20LL)})};
}

void layout__camera_zoom_in(CameraState& cam) {
  BEN_TRACE_FN("layout__camera_zoom_in", "src/layout.ben", 86);
  BEN_TRACE_LINE(87);
  cam.mode = ben::String("manual");
  BEN_TRACE_LINE(88);
  cam.zoom_pct = (cam.zoom_pct + static_cast<int64_t>(15LL));
  BEN_TRACE_LINE(89);
  if ((cam.zoom_pct > static_cast<int64_t>(250LL))) {
    cam.zoom_pct = static_cast<int64_t>(250LL);
  }
}

void layout__camera_zoom_out(CameraState& cam) {
  BEN_TRACE_FN("layout__camera_zoom_out", "src/layout.ben", 92);
  BEN_TRACE_LINE(93);
  cam.mode = ben::String("manual");
  BEN_TRACE_LINE(94);
  cam.zoom_pct = (cam.zoom_pct - static_cast<int64_t>(15LL));
  BEN_TRACE_LINE(95);
  if ((cam.zoom_pct < static_cast<int64_t>(40LL))) {
    cam.zoom_pct = static_cast<int64_t>(40LL);
  }
}

void layout__camera_zoom_reset(CameraState& cam) {
  BEN_TRACE_FN("layout__camera_zoom_reset", "src/layout.ben", 98);
  BEN_TRACE_LINE(99);
  cam.mode = ben::String("follow");
  BEN_TRACE_LINE(100);
  cam.zoom_pct = static_cast<int64_t>(100LL);
  BEN_TRACE_LINE(101);
  cam.pan_x = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(102);
  cam.pan_y = static_cast<int64_t>(0LL);
}

void layout__camera_set_mode(CameraState& cam, const ben::String& mode) {
  BEN_TRACE_FN("layout__camera_set_mode", "src/layout.ben", 104);
  BEN_TRACE_LINE(105);
  cam.mode = mode;
  BEN_TRACE_LINE(106);
  if ((mode == ben::String("follow"))) {
    cam.zoom_pct = static_cast<int64_t>(100LL);
  } else {
    if ((mode == ben::String("framed"))) {
      cam.zoom_pct = static_cast<int64_t>(92LL);
    } else {
      if ((mode == ben::String("show-all"))) {
        cam.zoom_pct = static_cast<int64_t>(78LL);
      }
    }
  }
}

void layout__camera_save_view(CameraState& cam, const ben::String& name) {
  BEN_TRACE_FN("layout__camera_save_view", "src/layout.ben", 113);
  BEN_TRACE_LINE(114);
  cam.saved_views.push_back(SavedCameraView{name, cam.mode, cam.zoom_pct, cam.pan_x, cam.pan_y});
}

DockNode layout__dock_node_leaf(int64_t id, int64_t tile_id) {
  BEN_TRACE_FN("layout__dock_node_leaf", "src/layout.ben", 116);
  BEN_TRACE_LINE(117);
  return DockNode{id, ben::String("leaf"), tile_id, (-static_cast<int64_t>(1LL)), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(50LL), [&]() { auto _v0 = tile_id; ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }(), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)};
}

DockNode layout__dock_node_split(int64_t id, const ben::String& kind, int64_t left_id, int64_t right_id, int64_t ratio_pct) {
  BEN_TRACE_FN("layout__dock_node_split", "src/layout.ben", 119);
  BEN_TRACE_LINE(120);
  return DockNode{id, kind, (-static_cast<int64_t>(1LL)), left_id, right_id, ratio_pct, {}, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)};
}

DockNode layout__dock_node_tabs(int64_t id, const ben::Array<int64_t>& tiles, int64_t active_tab) {
  BEN_TRACE_FN("layout__dock_node_tabs", "src/layout.ben", 122);
  BEN_TRACE_LINE(123);
  return DockNode{id, ben::String("tab_group"), (-static_cast<int64_t>(1LL)), (-static_cast<int64_t>(1LL)), (-static_cast<int64_t>(1LL)), static_cast<int64_t>(50LL), tiles, active_tab, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)};
}

void layout__dock_layout_node(DockTree& tree, ben::Array<WindowTile>& tiles, int64_t node_id, int64_t x, int64_t y, int64_t w, int64_t h, int64_t gap) {
  BEN_TRACE_FN("layout__dock_layout_node", "src/layout.ben", 125);
  BEN_TRACE_LINE(126);
  if (((node_id < static_cast<int64_t>(0LL)) || (node_id >= __ben_field_or_len(tree.nodes)))) {
    return;
  }
  BEN_TRACE_LINE(128);
  auto nd = tree.nodes[node_id];
  BEN_TRACE_LINE(129);
  nd.x = x;
  BEN_TRACE_LINE(130);
  nd.y = y;
  BEN_TRACE_LINE(131);
  nd.w = w;
  BEN_TRACE_LINE(132);
  nd.h = h;
  BEN_TRACE_LINE(133);
  tree.nodes.set(node_id, nd);
  BEN_TRACE_LINE(135);
  if ((nd.kind == ben::String("leaf"))) {
    int64_t ti = static_cast<int64_t>(0LL);
    while ((ti < __ben_field_or_len(tiles))) {
      if ((tiles[ti].id == nd.tile_id)) {
        auto wt = tiles[ti];
        wt.x = x;
        wt.y = y;
        wt.w = w;
        wt.h = h;
        tiles.set(ti, wt);
        break;
      }
      ti += static_cast<int64_t>(1LL);
    }
  } else {
    if ((nd.kind == ben::String("tab_group"))) {
      int64_t active_tid = (-static_cast<int64_t>(1LL));
      if ((__ben_field_or_len(nd.tab_tile_ids) > static_cast<int64_t>(0LL))) {
        auto idx = nd.active_tab;
        if (((idx < static_cast<int64_t>(0LL)) || (idx >= __ben_field_or_len(nd.tab_tile_ids)))) {
          idx = static_cast<int64_t>(0LL);
        }
        active_tid = nd.tab_tile_ids[idx];
      }
      { auto __ben_iter = nd.tab_tile_ids;
      for (const auto& tid : __ben_iter) {
        int64_t ti = static_cast<int64_t>(0LL);
        while ((ti < __ben_field_or_len(tiles))) {
          if ((tiles[ti].id == tid)) {
            auto wt = tiles[ti];
            if ((tid == active_tid)) {
              wt.x = x;
              wt.y = y;
              wt.w = w;
              wt.h = h;
            } else {
              wt.x = static_cast<int64_t>(0LL);
              wt.y = static_cast<int64_t>(0LL);
              wt.w = static_cast<int64_t>(0LL);
              wt.h = static_cast<int64_t>(0LL);
            }
            tiles.set(ti, wt);
            break;
          }
          ti += static_cast<int64_t>(1LL);
        }
      } }
    } else {
      if ((nd.kind == ben::String("split_h"))) {
        auto lw = (((w - gap) * nd.ratio_pct) / static_cast<int64_t>(100LL));
        auto rw = ((w - gap) - lw);
        layout__dock_layout_node(tree, tiles, nd.left_id, x, y, lw, h, gap);
        layout__dock_layout_node(tree, tiles, nd.right_id, ((x + lw) + gap), y, rw, h, gap);
      } else {
        if ((nd.kind == ben::String("split_v"))) {
          auto lh = (((h - gap) * nd.ratio_pct) / static_cast<int64_t>(100LL));
          auto rh = ((h - gap) - lh);
          layout__dock_layout_node(tree, tiles, nd.left_id, x, y, w, lh, gap);
          layout__dock_layout_node(tree, tiles, nd.right_id, x, ((y + lh) + gap), w, rh, gap);
        }
      }
    }
  }
}

void layout__dock_compute_layout(WorkspaceState& ws, ben::Array<WindowTile>& tiles, int64_t vx, int64_t vy, int64_t vw, int64_t vh, int64_t gap) {
  BEN_TRACE_FN("layout__dock_compute_layout", "src/layout.ben", 183);
  BEN_TRACE_LINE(185);
  int64_t max_id = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(186);
  { auto __ben_iter = tiles;
  for (const auto& wt : __ben_iter) {
    if ((((wt.workspace_id == ws.id) && wt.maximized) && (!wt.minimized))) {
      max_id = wt.id;
      break;
    }
  } }
  BEN_TRACE_LINE(190);
  if ((max_id >= static_cast<int64_t>(0LL))) {
    int64_t ti = static_cast<int64_t>(0LL);
    while ((ti < __ben_field_or_len(tiles))) {
      if ((tiles[ti].workspace_id == ws.id)) {
        auto wt = tiles[ti];
        if ((wt.id == max_id)) {
          wt.x = vx;
          wt.y = vy;
          wt.w = vw;
          wt.h = vh;
        } else {
          wt.x = static_cast<int64_t>(0LL);
          wt.y = static_cast<int64_t>(0LL);
          wt.w = static_cast<int64_t>(0LL);
          wt.h = static_cast<int64_t>(0LL);
        }
        tiles.set(ti, wt);
      }
      ti += static_cast<int64_t>(1LL);
    }
    return;
  }
  BEN_TRACE_LINE(209);
  layout__dock_layout_node(ws.dock_tree, tiles, ws.dock_tree.root_id, vx, vy, vw, vh, gap);
  BEN_TRACE_LINE(212);
  int64_t ti = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(213);
  while ((ti < __ben_field_or_len(tiles))) {
    if ((((tiles[ti].workspace_id == ws.id) && tiles[ti].floating) && (!tiles[ti].minimized))) {
      auto wt = tiles[ti];
      wt.x = (vx + wt.float_x);
      wt.y = (vy + wt.float_y);
      wt.w = wt.float_w;
      wt.h = wt.float_h;
      tiles.set(ti, wt);
    }
    ti += static_cast<int64_t>(1LL);
  }
}

int64_t layout__dock_find_node_for_tile(const DockTree& tree, int64_t tile_id) {
  BEN_TRACE_FN("layout__dock_find_node_for_tile", "src/layout.ben", 223);
  BEN_TRACE_LINE(224);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(225);
  while ((i < __ben_field_or_len(tree.nodes))) {
    auto nd = tree.nodes[i];
    if (((nd.kind == ben::String("leaf")) && (nd.tile_id == tile_id))) {
      return i;
    }
    if ((nd.kind == ben::String("tab_group"))) {
      { auto __ben_iter = nd.tab_tile_ids;
      for (const auto& tid : __ben_iter) {
        if ((tid == tile_id)) {
          return i;
        }
      } }
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(234);
  return (-static_cast<int64_t>(1LL));
}

int64_t layout__dock_split_focused(WorkspaceState& ws, ben::Array<WindowTile>& tiles, int64_t& next_tile_id, const ben::String& dir, const ben::String& app_id, const ben::String& title) {
  BEN_TRACE_FN("layout__dock_split_focused", "src/layout.ben", 236);
  BEN_TRACE_LINE(237);
  auto new_tid = next_tile_id;
  BEN_TRACE_LINE(238);
  next_tile_id += static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(239);
  int64_t ar = static_cast<int64_t>(10LL);
  BEN_TRACE_LINE(240);
  int64_t ag = static_cast<int64_t>(132LL);
  BEN_TRACE_LINE(241);
  int64_t ab = static_cast<int64_t>(255LL);
  BEN_TRACE_LINE(242);
  if (((new_tid % static_cast<int64_t>(3LL)) == static_cast<int64_t>(1LL))) {
    ar = static_cast<int64_t>(48LL);
    ag = static_cast<int64_t>(209LL);
    ab = static_cast<int64_t>(88LL);
  } else {
    if (((new_tid % static_cast<int64_t>(3LL)) == static_cast<int64_t>(2LL))) {
      ar = static_cast<int64_t>(191LL);
      ag = static_cast<int64_t>(90LL);
      ab = static_cast<int64_t>(242LL);
    }
  }
  BEN_TRACE_LINE(250);
  tiles.push_back(WindowTile{new_tid, app_id, title, ws.id, ws.output_name, false, false, false, false, true, ben::String("regular"), ar, ag, ab, static_cast<int64_t>(120LL), static_cast<int64_t>(80LL), static_cast<int64_t>(380LL), static_cast<int64_t>(240LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)});
  BEN_TRACE_LINE(275);
  auto target_nid = layout__dock_find_node_for_tile(ws.dock_tree, ws.dock_tree.focused_tile_id);
  BEN_TRACE_LINE(276);
  if ((target_nid < static_cast<int64_t>(0LL))) {
    auto nid = __ben_field_or_len(ws.dock_tree.nodes);
    ws.dock_tree.nodes.push_back(layout__dock_node_leaf(nid, new_tid));
    ws.dock_tree.root_id = ben::move(nid);
    ws.dock_tree.focused_tile_id = new_tid;
    return new_tid;
  }
  BEN_TRACE_LINE(283);
  auto old = ws.dock_tree.nodes[target_nid];
  BEN_TRACE_LINE(284);
  if ((dir == ben::String("tab"))) {
    if ((old.kind == ben::String("tab_group"))) {
      auto upd = ben::move(old);
      upd.tab_tile_ids.push_back(new_tid);
      upd.active_tab = (__ben_field_or_len(upd.tab_tile_ids) - static_cast<int64_t>(1LL));
      ws.dock_tree.nodes.set(target_nid, upd);
    } else {
      ben::Array<int64_t> tlist = ben::make_arr_or_tup(old.tile_id, new_tid);
      auto upd = layout__dock_node_tabs(target_nid, tlist, static_cast<int64_t>(1LL));
      ws.dock_tree.nodes.set(target_nid, upd);
    }
    ws.dock_tree.focused_tile_id = new_tid;
    return new_tid;
  }
  BEN_TRACE_LINE(297);
  auto left_nid = __ben_field_or_len(ws.dock_tree.nodes);
  BEN_TRACE_LINE(298);
  auto left_copy = ben::move(old);
  BEN_TRACE_LINE(299);
  left_copy.id = left_nid;
  BEN_TRACE_LINE(300);
  ws.dock_tree.nodes.push_back(ben::move(left_copy));
  BEN_TRACE_LINE(302);
  auto right_nid = __ben_field_or_len(ws.dock_tree.nodes);
  BEN_TRACE_LINE(303);
  ws.dock_tree.nodes.push_back(layout__dock_node_leaf(right_nid, new_tid));
  BEN_TRACE_LINE(305);
  auto skind = ben::String("split_h");
  BEN_TRACE_LINE(306);
  if ((dir == ben::String("v"))) {
    skind = ben::String("split_v");
  }
  BEN_TRACE_LINE(308);
  ws.dock_tree.nodes.set(target_nid, layout__dock_node_split(target_nid, skind, left_nid, right_nid, static_cast<int64_t>(52LL)));
  BEN_TRACE_LINE(309);
  ws.dock_tree.focused_tile_id = new_tid;
  BEN_TRACE_LINE(310);
  return new_tid;
}

void layout__dock_select_tab(WorkspaceState& ws, int64_t tile_id) {
  BEN_TRACE_FN("layout__dock_select_tab", "src/layout.ben", 312);
  BEN_TRACE_LINE(313);
  auto nid = layout__dock_find_node_for_tile(ws.dock_tree, tile_id);
  BEN_TRACE_LINE(314);
  if ((nid >= static_cast<int64_t>(0LL))) {
    auto nd = ws.dock_tree.nodes[nid];
    if ((nd.kind == ben::String("tab_group"))) {
      int64_t k = static_cast<int64_t>(0LL);
      while ((k < __ben_field_or_len(nd.tab_tile_ids))) {
        if ((nd.tab_tile_ids[k] == tile_id)) {
          nd.active_tab = k;
          ws.dock_tree.nodes.set(nid, nd);
          break;
        }
        k += static_cast<int64_t>(1LL);
      }
    }
  }
  BEN_TRACE_LINE(324);
  ws.dock_tree.focused_tile_id = tile_id;
}

void layout__dock_resize_focused(WorkspaceState& ws, int64_t delta_pct) {
  BEN_TRACE_FN("layout__dock_resize_focused", "src/layout.ben", 326);
  BEN_TRACE_LINE(327);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(328);
  while ((i < __ben_field_or_len(ws.dock_tree.nodes))) {
    auto nd = ws.dock_tree.nodes[i];
    if (((nd.kind == ben::String("split_h")) || (nd.kind == ben::String("split_v")))) {
      nd.ratio_pct = (nd.ratio_pct + delta_pct);
      if ((nd.ratio_pct < static_cast<int64_t>(20LL))) {
        nd.ratio_pct = static_cast<int64_t>(20LL);
      }
      if ((nd.ratio_pct > static_cast<int64_t>(80LL))) {
        nd.ratio_pct = static_cast<int64_t>(80LL);
      }
      ws.dock_tree.nodes.set(i, nd);
      return;
    }
    i += static_cast<int64_t>(1LL);
  }
}

void layout__dock_focus_cycle(WorkspaceState& ws, const ben::Array<WindowTile>& tiles, int64_t dir) {
  BEN_TRACE_FN("layout__dock_focus_cycle", "src/layout.ben", 340);
  BEN_TRACE_LINE(341);
  ben::Array<int64_t> ws_ids;
  BEN_TRACE_LINE(342);
  { auto __ben_iter = tiles;
  for (const auto& wt : __ben_iter) {
    if (((wt.workspace_id == ws.id) && (!wt.minimized))) {
      ws_ids.push_back(wt.id);
    }
  } }
  BEN_TRACE_LINE(345);
  if ((__ben_field_or_len(ws_ids) == static_cast<int64_t>(0LL))) {
    return;
  }
  BEN_TRACE_LINE(347);
  int64_t cur_idx = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(348);
  int64_t k = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(349);
  while ((k < __ben_field_or_len(ws_ids))) {
    if ((ws_ids[k] == ws.dock_tree.focused_tile_id)) {
      cur_idx = k;
      break;
    }
    k += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(354);
  auto nxt = (((cur_idx + dir) + __ben_field_or_len(ws_ids)) % __ben_field_or_len(ws_ids));
  BEN_TRACE_LINE(355);
  auto tid = ws_ids[nxt];
  BEN_TRACE_LINE(356);
  layout__dock_select_tab(ws, tid);
}

TitleBarHit layout__title_bar_hit_test(int64_t bar_x, int64_t bar_y, int64_t bar_w, int64_t bar_h, int64_t mx, int64_t my, int64_t tile_id) {
  BEN_TRACE_FN("layout__title_bar_hit_test", "src/layout.ben", 358);
  BEN_TRACE_LINE(359);
  if (((((mx < bar_x) || (mx >= (bar_x + bar_w))) || (my < bar_y)) || (my >= (bar_y + bar_h)))) {
    return TitleBarHit{ben::String("none"), (-static_cast<int64_t>(1LL))};
  }
  BEN_TRACE_LINE(362);
  auto close_cx = ((bar_x + bar_w) - static_cast<int64_t>(16LL));
  BEN_TRACE_LINE(363);
  auto max_cx = ((bar_x + bar_w) - static_cast<int64_t>(40LL));
  BEN_TRACE_LINE(364);
  auto min_cx = ((bar_x + bar_w) - static_cast<int64_t>(64LL));
  BEN_TRACE_LINE(365);
  auto cy = (bar_y + (bar_h / static_cast<int64_t>(2LL)));
  BEN_TRACE_LINE(366);
  auto dy = (my - cy);
  BEN_TRACE_LINE(367);
  if (((dy >= (-static_cast<int64_t>(11LL))) && (dy <= static_cast<int64_t>(11LL)))) {
    if (((mx >= (close_cx - static_cast<int64_t>(11LL))) && (mx <= (close_cx + static_cast<int64_t>(11LL))))) {
      return TitleBarHit{ben::String("close"), tile_id};
    }
    if (((mx >= (max_cx - static_cast<int64_t>(11LL))) && (mx <= (max_cx + static_cast<int64_t>(11LL))))) {
      return TitleBarHit{ben::String("maximize"), tile_id};
    }
    if (((mx >= (min_cx - static_cast<int64_t>(11LL))) && (mx <= (min_cx + static_cast<int64_t>(11LL))))) {
      return TitleBarHit{ben::String("minimize"), tile_id};
    }
  }
  BEN_TRACE_LINE(374);
  return TitleBarHit{ben::String("bar"), tile_id};
}

ben::Array<WorkspaceState> layout__dock_default_workspaces() {
  BEN_TRACE_FN("layout__dock_default_workspaces", "src/layout.ben", 376);
  BEN_TRACE_LINE(378);
  auto ws1_nodes = ben::make_arr_or_tup(layout__dock_node_split(static_cast<int64_t>(0LL), ben::String("split_h"), static_cast<int64_t>(1LL), static_cast<int64_t>(2LL), static_cast<int64_t>(54LL)), layout__dock_node_leaf(static_cast<int64_t>(1LL), static_cast<int64_t>(1LL)), layout__dock_node_split(static_cast<int64_t>(2LL), ben::String("split_v"), static_cast<int64_t>(3LL), static_cast<int64_t>(4LL), static_cast<int64_t>(56LL)), layout__dock_node_tabs(static_cast<int64_t>(3LL), ben::make_arr_or_tup(static_cast<int64_t>(2LL), static_cast<int64_t>(3LL)), static_cast<int64_t>(0LL)), layout__dock_node_leaf(static_cast<int64_t>(4LL), static_cast<int64_t>(4LL)));
  BEN_TRACE_LINE(385);
  auto ws1 = WorkspaceState{static_cast<int64_t>(1LL), ben::String("1 · Engineering"), ben::String("headless-1"), DockTree{ben::move(ws1_nodes), static_cast<int64_t>(0LL), static_cast<int64_t>(1LL)}, layout__camera_default()};
  BEN_TRACE_LINE(394);
  auto ws2_nodes = ben::make_arr_or_tup(layout__dock_node_split(static_cast<int64_t>(0LL), ben::String("split_h"), static_cast<int64_t>(1LL), static_cast<int64_t>(2LL), static_cast<int64_t>(60LL)), layout__dock_node_leaf(static_cast<int64_t>(1LL), static_cast<int64_t>(5LL)), layout__dock_node_leaf(static_cast<int64_t>(2LL), static_cast<int64_t>(6LL)));
  BEN_TRACE_LINE(399);
  auto ws2 = WorkspaceState{static_cast<int64_t>(2LL), ben::String("2 · Design & Docs"), ben::String("headless-1"), DockTree{ben::move(ws2_nodes), static_cast<int64_t>(0LL), static_cast<int64_t>(5LL)}, CameraState{ben::String("framed"), static_cast<int64_t>(92LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), layout__camera_default().saved_views}};
  BEN_TRACE_LINE(408);
  auto ws3_nodes = [&]() { auto _v0 = layout__dock_node_leaf(static_cast<int64_t>(0LL), static_cast<int64_t>(7LL)); ben::Array<ben::decay_t<decltype(_v0)>> _a; _a.push_back(_v0); return _a; }();
  BEN_TRACE_LINE(411);
  auto ws3 = WorkspaceState{static_cast<int64_t>(3LL), ben::String("3 · Media & Comms"), ben::String("eDP-1"), DockTree{ben::move(ws3_nodes), static_cast<int64_t>(0LL), static_cast<int64_t>(7LL)}, layout__camera_default()};
  BEN_TRACE_LINE(419);
  return ben::make_arr_or_tup(ben::move(ws1), ben::move(ws2), ben::move(ws3));
}

ben::Array<WindowTile> layout__dock_default_tiles() {
  BEN_TRACE_FN("layout__dock_default_tiles", "src/layout.ben", 421);
  BEN_TRACE_LINE(422);
  return ben::make_arr_or_tup(WindowTile{static_cast<int64_t>(1LL), ben::String("org.wezfurlong.wezterm"), ben::String("WezTerm — ben@benos:~/src/arbor-ben"), static_cast<int64_t>(1LL), ben::String("headless-1"), false, false, false, false, true, ben::String("regular"), static_cast<int64_t>(10LL), static_cast<int64_t>(132LL), static_cast<int64_t>(255LL), static_cast<int64_t>(60LL), static_cast<int64_t>(40LL), static_cast<int64_t>(380LL), static_cast<int64_t>(240LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, WindowTile{static_cast<int64_t>(2LL), ben::String("dev.zed.Zed"), ben::String("Zed — src/layout/dock.ben"), static_cast<int64_t>(1LL), ben::String("headless-1"), false, false, false, false, true, ben::String("regular"), static_cast<int64_t>(48LL), static_cast<int64_t>(209LL), static_cast<int64_t>(88LL), static_cast<int64_t>(80LL), static_cast<int64_t>(60LL), static_cast<int64_t>(380LL), static_cast<int64_t>(240LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, WindowTile{static_cast<int64_t>(3LL), ben::String("org.mozilla.firefox"), ben::String("Wayland Protocol Reference — Firefox"), static_cast<int64_t>(1LL), ben::String("headless-1"), false, false, false, false, false, ben::String("clear"), static_cast<int64_t>(255LL), static_cast<int64_t>(159LL), static_cast<int64_t>(10LL), static_cast<int64_t>(100LL), static_cast<int64_t>(80LL), static_cast<int64_t>(380LL), static_cast<int64_t>(240LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, WindowTile{static_cast<int64_t>(4LL), ben::String("io.github.benwbooth.Hearth"), ben::String("Hearth Shell Inspector"), static_cast<int64_t>(1LL), ben::String("headless-1"), false, false, false, false, true, ben::String("regular"), static_cast<int64_t>(191LL), static_cast<int64_t>(90LL), static_cast<int64_t>(242LL), static_cast<int64_t>(120LL), static_cast<int64_t>(100LL), static_cast<int64_t>(380LL), static_cast<int64_t>(240LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, WindowTile{static_cast<int64_t>(5LL), ben::String("org.kde.okular"), ben::String("ARBOR.md — Design Specification"), static_cast<int64_t>(2LL), ben::String("headless-1"), false, false, false, false, true, ben::String("clear"), static_cast<int64_t>(10LL), static_cast<int64_t>(132LL), static_cast<int64_t>(255LL), static_cast<int64_t>(80LL), static_cast<int64_t>(50LL), static_cast<int64_t>(400LL), static_cast<int64_t>(260LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, WindowTile{static_cast<int64_t>(6LL), ben::String("org.gnome.Loupe"), ben::String("Liquid Glass Shader Test"), static_cast<int64_t>(2LL), ben::String("headless-1"), false, false, false, false, true, ben::String("clear"), static_cast<int64_t>(255LL), static_cast<int64_t>(159LL), static_cast<int64_t>(10LL), static_cast<int64_t>(140LL), static_cast<int64_t>(90LL), static_cast<int64_t>(360LL), static_cast<int64_t>(240LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}, WindowTile{static_cast<int64_t>(7LL), ben::String("com.spotify.Client"), ben::String("Music — Ambient Focus"), static_cast<int64_t>(3LL), ben::String("eDP-1"), false, false, false, false, true, ben::String("clear"), static_cast<int64_t>(48LL), static_cast<int64_t>(209LL), static_cast<int64_t>(88LL), static_cast<int64_t>(100LL), static_cast<int64_t>(70LL), static_cast<int64_t>(420LL), static_cast<int64_t>(280LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)});
}

