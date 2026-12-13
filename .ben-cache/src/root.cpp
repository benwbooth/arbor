#include "ben_common.hpp"

int64_t arbor_main(const ben::Array<ben::String>& raw_args) {
  BEN_TRACE_FN("arbor_main", "src/main.ben", 23);
  BEN_TRACE_LINE(24);
  auto act = cli__cli_dispatch(raw_args);
  BEN_TRACE_LINE(25);
  if (act.should_exit) {
    return act.exit_code;
  }
  BEN_TRACE_LINE(28);
  auto cfg_res = config__arbor_load_active_config(act.config_path);
  BEN_TRACE_LINE(31);
  if ((!act.shell_ui_mode)) {
    auto headless = act.headless_mode;
    if ((env__get_env_or(ben::String("ARBOR_HEADLESS"), ben::String("")) == ben::String("1"))) {
      headless = true;
    }
    auto shot_path = act.screenshot_path;
    if (shot_path.empty()) {
      shot_path = env__get_env_or(ben::String("ARBOR_SCREENSHOT"), ben::String(""));
    }
    int64_t out_w = static_cast<int64_t>(1280LL);
    int64_t out_h = static_cast<int64_t>(800LL);
    return compositor_loop__compositor_run(cfg_res.config, headless, act.drm_mode, shot_path, out_w, out_h);
  }
  BEN_TRACE_LINE(43);
  auto st = ui_compositor__arbor_init_state(cfg_res);
  BEN_TRACE_LINE(44);
  if ((act.initial_overlay == ben::String("menu"))) {
    st.menu_open = true;
  } else {
    if ((act.initial_overlay == ben::String("mru"))) {
      st.mru_open = true;
    } else {
      if ((act.initial_overlay == ben::String("hotkey"))) {
        st.hotkey_open = true;
      } else {
        if ((act.initial_overlay == ben::String("exit"))) {
          st.exit_confirm_open = true;
        } else {
          if ((act.initial_overlay == ben::String("screenshot"))) {
            st.screenshot_open = true;
          } else {
            if ((act.initial_overlay == ben::String("portal"))) {
              st.portal_open = true;
            } else {
              if ((act.initial_overlay == ben::String("overview"))) {
                st.overview_open = true;
              }
            }
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(59);
  int64_t win_w = static_cast<int64_t>(1220LL);
  BEN_TRACE_LINE(60);
  int64_t win_h = static_cast<int64_t>(760LL);
  BEN_TRACE_LINE(61);
  auto hovered_act = ben::String("");
  BEN_TRACE_LINE(63);
  if (ui__ui_window_open_app(ben::String("Arbor"), ben::String("io.github.benwbooth.Arbor"), true)) {
    auto init_w = ui__ui_window_width();
    auto init_h = ui__ui_window_height();
    if (((init_w >= static_cast<int64_t>(480LL)) && (init_h >= static_cast<int64_t>(360LL)))) {
      win_w = ben::move(init_w);
      win_h = ben::move(init_h);
    }
    auto canvas = ui__ui_canvas_new(win_w, win_h);
    while ((!st.should_quit)) {
      auto tree = ui_compositor__arbor_build_ui(st, win_w, win_h);
      ui__ui_render_tree_hovered(canvas, tree, hovered_act);
      (void)(ui__ui_window_present(canvas));
      auto ev = ui__ui_window_wait_event();
      if ((ev < static_cast<int64_t>(0LL))) {
        st.should_quit = true;
      } else {
        if ((ev == static_cast<int64_t>(1LL))) {
          auto hit = ui__ui_hit_test(tree, ui__ui_mouse_x(), ui__ui_mouse_y());
          ui_compositor__arbor_dispatch_action(st, hit);
        } else {
          if ((ev == static_cast<int64_t>(2LL))) {
            auto nw = ui__ui_window_width();
            auto nh = ui__ui_window_height();
            if (((nw >= static_cast<int64_t>(480LL)) && (nh >= static_cast<int64_t>(360LL)))) {
              win_w = nw;
              win_h = nh;
              ui__ui_canvas_resize(canvas, win_w, win_h);
            }
          } else {
            if ((ev == static_cast<int64_t>(4LL))) {
              ui_compositor__arbor_handle_key(st, ui__ui_key_code(), ui__ui_key_char());
            } else {
              if ((ev == static_cast<int64_t>(5LL))) {
                hovered_act = ui__ui_hit_test(tree, ui__ui_mouse_x(), ui__ui_mouse_y());
              }
            }
          }
        }
      }
    }
    return static_cast<int64_t>(0LL);
  }
  BEN_TRACE_LINE(92);
  return static_cast<int64_t>(0LL);
}

