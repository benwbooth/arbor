#include "ben_common.hpp"

ben::String session__arbor_state_dir() {
  BEN_TRACE_FN("session__arbor_state_dir", "src/session.ben", 30);
  BEN_TRACE_LINE(31);
  auto xdg = env__get_env_or(ben::String("XDG_STATE_HOME"), ben::String(""));
  BEN_TRACE_LINE(32);
  if ((!xdg.empty())) {
    return (ben::to_str(xdg) + ben::String("/arbor"));
  }
  BEN_TRACE_LINE(34);
  auto home = env__get_env_or(ben::String("HOME"), ben::String("/tmp"));
  BEN_TRACE_LINE(35);
  return (ben::to_str(home) + ben::String("/.local/state/arbor"));
}

ben::String session__session_file_path() {
  BEN_TRACE_FN("session__session_file_path", "src/session.ben", 37);
  BEN_TRACE_LINE(38);
  return (ben::to_str(session__arbor_state_dir()) + ben::String("/session.json"));
}

ben::Array<WindowMemoryEntry> session__session_default_memory() {
  BEN_TRACE_FN("session__session_default_memory", "src/session.ben", 40);
  BEN_TRACE_LINE(41);
  return ben::make_arr_or_tup(WindowMemoryEntry{ben::String("org.wezfurlong.wezterm"), static_cast<int64_t>(1LL), static_cast<int64_t>(880LL), static_cast<int64_t>(620LL), false}, WindowMemoryEntry{ben::String("dev.zed.Zed"), static_cast<int64_t>(1LL), static_cast<int64_t>(920LL), static_cast<int64_t>(540LL), false}, WindowMemoryEntry{ben::String("org.mozilla.firefox"), static_cast<int64_t>(1LL), static_cast<int64_t>(920LL), static_cast<int64_t>(540LL), false}, WindowMemoryEntry{ben::String("org.kde.okular"), static_cast<int64_t>(2LL), static_cast<int64_t>(760LL), static_cast<int64_t>(600LL), false});
}

ben::String session__session_save_json(const ben::Array<WorkspaceState>& workspaces, const ben::Array<WindowTile>& tiles) {
  BEN_TRACE_FN("session__session_save_json", "src/session.ben", 48);
  BEN_TRACE_LINE(49);
  ben::Array<ben::String> ws_items;
  BEN_TRACE_LINE(50);
  { auto __ben_iter = workspaces;
  for (const auto& ws : __ben_iter) {
    ws_items.push_back(json__obj(ben::make_arr_or_tup(json__kv_int(ben::String("id"), ws.id), json__kv(ben::String("name"), ws.name), json__kv(ben::String("output"), ws.output_name), json__kv(ben::String("camera_mode"), ws.camera.mode), json__kv_int(ben::String("zoom_pct"), ws.camera.zoom_pct))));
  } }
  BEN_TRACE_LINE(58);
  ben::Array<ben::String> win_items;
  BEN_TRACE_LINE(59);
  { auto __ben_iter = tiles;
  for (const auto& wt : __ben_iter) {
    win_items.push_back(json__obj(ben::make_arr_or_tup(json__kv_int(ben::String("id"), wt.id), json__kv(ben::String("app_id"), wt.app_id), json__kv(ben::String("title"), wt.title), json__kv_int(ben::String("workspace_id"), wt.workspace_id), json__kv_bool(ben::String("floating"), wt.floating), json__kv_bool(ben::String("minimized"), wt.minimized), json__kv_bool(ben::String("maximized"), wt.maximized), json__kv_int(ben::String("width"), wt.w), json__kv_int(ben::String("height"), wt.h))));
  } }
  BEN_TRACE_LINE(71);
  return json__obj(ben::make_arr_or_tup(json__kv_int(ben::String("version"), static_cast<int64_t>(1LL)), (ben::String("\"workspaces\":") + ben::to_str(json__arr(ws_items))), (ben::String("\"windows\":") + ben::to_str(json__arr(win_items)))));
}

bool session__session_save_to_disk(const ben::Array<WorkspaceState>& workspaces, const ben::Array<WindowTile>& tiles) {
  BEN_TRACE_FN("session__session_save_to_disk", "src/session.ben", 77);
  BEN_TRACE_LINE(78);
  auto dir = session__arbor_state_dir();
  BEN_TRACE_LINE(79);
  (void)(fs__mkdir_p(dir));
  BEN_TRACE_LINE(80);
  auto payload = session__session_save_json(workspaces, tiles);
  BEN_TRACE_LINE(81);
  auto r = fs__write_text(session__session_file_path(), payload);
  BEN_TRACE_LINE(82);
  return static_cast<bool>(r);
}

CompositorBackendState session__backend_default_state(const ben::Array<WindowTile>& tiles) {
  BEN_TRACE_FN("session__backend_default_state", "src/session.ben", 84);
  BEN_TRACE_LINE(85);
  ben::Array<WaylandSurfaceState> surfs;
  BEN_TRACE_LINE(86);
  { auto __ben_iter = tiles;
  for (const auto& wt : __ben_iter) {
    surfs.push_back(WaylandSurfaceState{wt.id, wt.app_id, wt.title, ben::String("xdg_toplevel"), (!wt.minimized)});
  } }
  BEN_TRACE_LINE(88);
  auto wsock = env__get_env_or(ben::String("WAYLAND_DISPLAY"), ben::String("wayland-1"));
  BEN_TRACE_LINE(89);
  auto isock = env__get_env_or(ben::String("ARBOR_SOCKET"), env__get_env_or(ben::String("NIRI_SOCKET"), (ben::String("/run/user/1000/arbor.") + ben::to_str(wsock) + ben::String(".sock"))));
  BEN_TRACE_LINE(90);
  auto xdisp = env__get_env_or(ben::String("DISPLAY"), ben::String(":0"));
  BEN_TRACE_LINE(91);
  auto sup = (env__get_env_or(ben::String("ARBOR_SUPERVISOR_FD"), ben::String("")) != ben::String(""));
  BEN_TRACE_LINE(92);
  return CompositorBackendState{ben::String("HeadlessBackend"), ben::move(wsock), ben::move(isock), ben::move(xdisp), ben::move(sup), ben::move(surfs)};
}

