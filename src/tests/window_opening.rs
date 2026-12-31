use std::fmt::{self, Write as _};

use arbor_config::Config;
use insta::assert_snapshot;
use rayon::iter::{IntoParallelIterator, ParallelIterator};

use super::*;
use crate::layout::LayoutElement as _;
use crate::utils::spawning::store_and_increase_nofile_rlimit;

// A buffer before acking an initial configure that was already sent counts as acking it (as
// KWin allows; Hyprland's Wayland backend does this), and the client's late ack still works.
#[test]
fn dont_ack_initial_configure() {
    let mut f = Fixture::new();
    f.add_output(1, (1920, 1080));

    let id = f.add_client();
    let window = f.client(id).create_window();
    let surface = window.surface.clone();
    window.commit();
    f.roundtrip(id);

    let window = f.client(id).window(&surface);
    window.attach_new_buffer();
    // Don't ack the configure.
    window.commit();
    f.double_roundtrip(id);

    // The late ack of that configure is fine too.
    let window = f.client(id).window(&surface);
    window.ack_last_and_commit();
    f.double_roundtrip(id);
}

// A buffer before any configure was sent is still a protocol error.
#[test]
#[should_panic(expected = "Protocol error 3 on object xdg_surface")]
fn buffer_before_initial_configure() {
    let mut f = Fixture::new();
    f.add_output(1, (1920, 1080));

    let id = f.add_client();
    let window = f.client(id).create_window();
    window.attach_new_buffer();
    window.commit();
    f.double_roundtrip(id);
}

#[derive(Clone, Copy)]
enum WantFullscreen {
    No,
    UnsetBeforeInitial,
    BeforeInitial(Option<&'static str>),
    UnsetAfterInitial,
    AfterInitial(Option<&'static str>),
}

impl fmt::Display for WantFullscreen {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            WantFullscreen::No => write!(f, "U")?,
            WantFullscreen::UnsetBeforeInitial => write!(f, "BU")?,
            WantFullscreen::UnsetAfterInitial => write!(f, "AU")?,
            WantFullscreen::BeforeInitial(m) => write!(f, "B{}", m.unwrap_or("N"))?,
            WantFullscreen::AfterInitial(m) => write!(f, "A{}", m.unwrap_or("N"))?,
        }
        Ok(())
    }
}

#[derive(Clone, Copy)]
enum DefaultSize {
    WindowChooses,
    Proportion(&'static str),
    Fixed(&'static str),
}

impl fmt::Display for DefaultSize {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            DefaultSize::WindowChooses => write!(f, "U"),
            DefaultSize::Proportion(prop) => write!(f, "P{prop}"),
            DefaultSize::Fixed(fixed) => write!(f, "F{fixed}"),
        }
    }
}

#[test]
fn target_size() {
    if std::env::var_os("RUN_SLOW_TESTS").is_none() {
        eprintln!("ignoring slow test");
        return;
    }

    store_and_increase_nofile_rlimit();

    // Here we test a massive powerset of settings that can affect the window size:
    //
    // * want fullscreen
    // * open-fullscreen
    // * open-maximized
    // * open-floating
    // * default-column-width
    // * border

    let open_fullscreen = [None, Some("false"), Some("true")];
    let want_fullscreen = [
        WantFullscreen::No,
        WantFullscreen::UnsetBeforeInitial, // GTK 4
        WantFullscreen::BeforeInitial(None),
        WantFullscreen::UnsetAfterInitial,
        // mpv, osu!
        WantFullscreen::AfterInitial(None),
    ];
    let open_maximized = [None, Some("true")];
    let open_floating = [None, Some("true")];
    let default_column_width = [
        None,
        Some(DefaultSize::WindowChooses),
        Some(DefaultSize::Proportion("0.25")),
        Some(DefaultSize::Fixed("1000")),
    ];
    let default_window_height = [
        None,
        Some(DefaultSize::WindowChooses),
        Some(DefaultSize::Proportion("0.5")),
        Some(DefaultSize::Fixed("500")),
    ];
    let border = [false, true];

    let mut powerset = Vec::new();
    for fs in open_fullscreen {
        for wfs in want_fullscreen {
            for om in open_maximized {
                for of in open_floating {
                    for dw in default_column_width {
                        for dh in default_window_height {
                            for b in border {
                                powerset.push((fs, wfs, om, of, dw, dh, b));
                            }
                        }
                    }
                }
            }
        }
    }

    powerset
        .into_par_iter()
        .for_each(|(fs, wfs, om, of, dw, dh, b)| {
            check_target_size(fs, wfs, om, of, dw, dh, b);
        });
}

#[allow(clippy::too_many_arguments)]
fn check_target_size(
    open_fullscreen: Option<&str>,
    want_fullscreen: WantFullscreen,
    open_maximized: Option<&str>,
    open_floating: Option<&str>,
    default_width: Option<DefaultSize>,
    default_height: Option<DefaultSize>,
    border: bool,
) {
    let mut snapshot_desc = Vec::new();
    let mut snapshot_suffix = Vec::new();

    let mut config = String::from(
        r##"
window-rule {
"##,
    );

    if let Some(x) = open_fullscreen {
        writeln!(config, "    open-fullscreen {x}").unwrap();

        let x = if x == "true" { "T" } else { "F" };
        snapshot_suffix.push(format!("fs{x}"));
    }

    if let Some(x) = open_maximized {
        writeln!(config, "    open-maximized {x}").unwrap();

        let x = if x == "true" { "T" } else { "F" };
        snapshot_suffix.push(format!("om{x}"));
    }

    if let Some(x) = open_floating {
        writeln!(config, "    open-floating {x}").unwrap();

        let x = if x == "true" { "T" } else { "F" };
        snapshot_suffix.push(format!("of{x}"));
    }

    if let Some(x) = default_width {
        let value = match x {
            DefaultSize::WindowChooses => String::new(),
            DefaultSize::Proportion(prop) => format!("proportion {prop};"),
            DefaultSize::Fixed(fixed) => format!("fixed {fixed};"),
        };
        writeln!(config, "    default-column-width {{ {value} }}").unwrap();

        snapshot_suffix.push(format!("dw{x}"));
    }

    if let Some(x) = default_height {
        let value = match x {
            DefaultSize::WindowChooses => String::new(),
            DefaultSize::Proportion(prop) => format!("proportion {prop};"),
            DefaultSize::Fixed(fixed) => format!("fixed {fixed};"),
        };
        writeln!(config, "    default-window-height {{ {value} }}").unwrap();

        snapshot_suffix.push(format!("dh{x}"));
    }

    if border {
        writeln!(config, "    border {{ on; }}").unwrap();
        snapshot_suffix.push(String::from("b"));
    }

    config.push('}');

    match &want_fullscreen {
        WantFullscreen::No => (),
        x => {
            snapshot_desc.push(format!("want fullscreen: {x}"));
            snapshot_suffix.push(format!("wfs{x}"));
        }
    }

    snapshot_desc.push(format!("config:{config}"));

    let config = Config::parse_mem(&config).unwrap();

    let mut f = Fixture::with_config(config);
    f.add_output(1, (1280, 720));
    f.add_output(2, (1920, 1080));

    let id = f.add_client();

    // To get output names.
    f.roundtrip(id);

    let client = f.client(id);
    let window = client.create_window();
    let surface = window.surface.clone();

    if let WantFullscreen::UnsetBeforeInitial = want_fullscreen {
        client.window(&surface).unset_fullscreen();
    } else if let WantFullscreen::BeforeInitial(mon) = want_fullscreen {
        let output = mon.map(|mon| client.output(&format!("headless-{mon}")));
        client.window(&surface).set_fullscreen(output.as_ref());
    }

    client.window(&surface).commit();
    f.roundtrip(id);

    let client = f.client(id);
    let initial = client.window(&surface).format_recent_configures();

    if let WantFullscreen::UnsetAfterInitial = want_fullscreen {
        client.window(&surface).unset_fullscreen();
    } else if let WantFullscreen::AfterInitial(mon) = want_fullscreen {
        let output = mon.map(|mon| client.output(&format!("headless-{mon}")));
        client.window(&surface).set_fullscreen(output.as_ref());
    }

    let window = client.window(&surface);
    window.attach_new_buffer();
    let serial = window.configures_received.last().unwrap().0;
    window.ack_last_and_commit();
    f.double_roundtrip(id);

    // Commit to the post-initial configures.
    let window = f.client(id).window(&surface);
    let new_serial = window.configures_received.last().unwrap().0;
    if new_serial != serial {
        window.ack_last_and_commit();
        f.double_roundtrip(id);
    }

    let window = f.client(id).window(&surface);
    let post_map = window.format_recent_configures();

    // If the window ended up fullscreen, unfullscreen it and output the configure.
    let mut post_unfullscreen = String::new();
    let mapped = f.arbor().layout.windows().next().unwrap().1;
    let is_fullscreen = mapped.sizing_mode().is_fullscreen();
    let win = mapped.window.clone();
    if is_fullscreen {
        f.arbor().layout.set_fullscreen(&win, false);
        f.double_roundtrip(id);

        let window = f.client(id).window(&surface);
        post_unfullscreen = format!(
            "\n\nunfullscreen configure:\n{}",
            window.format_recent_configures()
        );
    }

    let snapshot = format!(
        "\
initial configure:
{initial}

post-map configures:
{post_map}{post_unfullscreen}",
    );

    let mut settings = insta::Settings::clone_current();
    settings.set_snapshot_suffix(snapshot_suffix.join("-"));
    settings.set_description(snapshot_desc.join("\n"));
    let _guard = settings.bind_to_scope();
    assert_snapshot!(snapshot);
}

fn map_independent_window(
    f: &mut Fixture,
    app_id: &str,
    size: (u16, u16),
    maximized: bool,
) -> (
    client::ClientId,
    wayland_client::protocol::wl_surface::WlSurface,
) {
    let id = f.add_independent_client();
    let window = f.client(id).create_window();
    let surface = window.surface.clone();
    window.xdg_toplevel.set_app_id(app_id.to_owned());
    if maximized {
        window.set_maximized();
    }
    window.commit();
    f.roundtrip(id);

    let window = f.client(id).window(&surface);
    window.attach_new_buffer();
    window.set_size(size.0, size.1);
    window.ack_last_and_commit();
    f.double_roundtrip(id);
    (id, surface)
}

#[test]
fn focused_app_restart_reclaims_focus_across_clients() {
    let mut f = Fixture::new();
    f.add_output(1, (3840, 1620));

    // Client 1 ("earshot") opens and gets focus.
    let (_earshot_id, _earshot_surface) = map_independent_window(&mut f, "earshot", (960, 1593), false);
    assert_eq!(
        f.arbor().layout.focus().and_then(|m| m.app_id()).as_deref(),
        Some("earshot")
    );

    // Client 2 ("kog") opens in the background (no activation token), then user focuses it.
    let (kog1_id, kog1_surface) = map_independent_window(&mut f, "kog", (960, 1593), false);
    let kog1_win = f
        .arbor()
        .layout
        .windows()
        .find(|(_, m)| m.app_id().as_deref() == Some("kog"))
        .unwrap()
        .1
        .window
        .clone();
    f.arbor_state().focus_window(&kog1_win);
    assert_eq!(
        f.arbor().layout.focus().and_then(|m| m.app_id()).as_deref(),
        Some("kog")
    );

    // Old kog exits (e.g. `ben dev` SIGTERM): focus falls back to earshot automatically.
    f.client(kog1_id)
        .window(&kog1_surface)
        .xdg_toplevel
        .destroy();
    f.double_roundtrip(kog1_id);
    assert_eq!(
        f.arbor().layout.focus().and_then(|m| m.app_id()).as_deref(),
        Some("earshot")
    );

    // Unrelated app mapping in the background does NOT steal focus or consume the restart slot.
    let (_other_id, _other_surface) = map_independent_window(&mut f, "other", (400, 400), false);
    assert_eq!(
        f.arbor().layout.focus().and_then(|m| m.app_id()).as_deref(),
        Some("earshot")
    );

    // New kog process maps without an activation token: reclaims focus and is not urgent.
    let (_kog2_id, _kog2_surface) = map_independent_window(&mut f, "kog", (960, 1593), false);
    let focused = f.arbor().layout.focus().unwrap();
    assert_eq!(focused.app_id().as_deref(), Some("kog"));
    assert!(!focused.is_urgent());
}

#[test]
fn background_urgency_gated_on_being_behind() {
    let config = Config::parse_mem(
        r#"
        window-rule {
            match app-id="^center$"
            open-floating true
            default-floating-position x=960 y=0 relative-to="top-left"
        }
        window-rule {
            match app-id="^side$"
            open-floating true
            default-floating-position x=2880 y=0 relative-to="top-left"
        }
        window-rule {
            match app-id="^covered$"
            open-floating true
            default-floating-position x=960 y=0 relative-to="top-left"
        }
        layout {
            border { off; }
            title-bars { off; }
        }
        "#,
    )
    .unwrap();
    let mut f = Fixture::with_config(config);
    f.add_output(1, (3840, 1620));

    let (_c1, _) = map_independent_window(&mut f, "center", (1920, 1620), false);
    assert_eq!(
        f.arbor().layout.focus().and_then(|m| m.app_id()).as_deref(),
        Some("center")
    );

    // Visible side-by-side floating window opens unfocused, NOT behind -> must NOT be urgent.
    let (_c2, _) = map_independent_window(&mut f, "side", (960, 1620), false);
    assert_eq!(
        f.arbor().layout.focus().and_then(|m| m.app_id()).as_deref(),
        Some("center")
    );
    let side_urgent = f
        .arbor()
        .layout
        .windows()
        .find(|(_, m)| m.app_id().as_deref() == Some("side"))
        .unwrap()
        .1
        .is_urgent();
    assert!(
        !side_urgent,
        "visible side-by-side background window must not be marked urgent"
    );

    // Occluded floating window opens behind `center` -> MUST be marked urgent.
    let (_c3, _) = map_independent_window(&mut f, "covered", (1920, 1620), false);
    let covered = f
        .arbor()
        .layout
        .windows()
        .find(|(_, m)| m.app_id().as_deref() == Some("covered"))
        .unwrap()
        .1;
    assert!(
        covered.is_urgent(),
        "occluded background window must be marked urgent"
    );
}

#[test]
fn background_maximized_window_moves_to_own_workspace_without_stealing_focus() {
    let mut f = Fixture::new();
    f.add_output(1, (1920, 1080));

    let (_c1, _) = map_independent_window(&mut f, "app1", (800, 600), false);
    let home_ws = f.arbor().layout.active_workspace().unwrap().id();
    assert_eq!(
        f.arbor().layout.focus().and_then(|m| m.app_id()).as_deref(),
        Some("app1")
    );

    // Background maximized app maps without an activation token.
    let (_c2, _) = map_independent_window(&mut f, "app2", (1920, 1080), true);
    let active_ws = f.arbor().layout.active_workspace().unwrap().id();
    assert_eq!(
        active_ws, home_ws,
        "background maximized window must not switch away from the active workspace"
    );
    assert_eq!(
        f.arbor().layout.focus().and_then(|m| m.app_id()).as_deref(),
        Some("app1")
    );

    let app2_ws = f
        .arbor()
        .layout
        .workspaces()
        .find(|(_, _, ws)| ws.windows().any(|m| m.app_id().as_deref() == Some("app2")))
        .map(|(_, _, ws)| ws.id())
        .unwrap();
    assert_ne!(app2_ws, home_ws, "background maximized window gets its own workspace");

    let app2 = f
        .arbor()
        .layout
        .windows()
        .find(|(_, m)| m.app_id().as_deref() == Some("app2"))
        .unwrap()
        .1;
    assert!(
        app2.is_urgent(),
        "background maximized window placed on an inactive own workspace must be marked urgent"
    );
}
