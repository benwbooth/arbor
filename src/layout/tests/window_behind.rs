//! Tests for `Layout::is_window_behind` (used to decide whether to emit
//! `Event::WindowOpenedBehind`).

use arbor_config::{FloatingPosition, RelativeTo};
use smithay::output::{Mode, Output, PhysicalProperties, Subpixel};
use smithay::utils::{Rectangle, Size};

use super::*;

fn make_output(name: &str, size: (i32, i32)) -> Output {
    let output = Output::new(
        name.to_owned(),
        PhysicalProperties {
            size: Size::from(size),
            subpixel: Subpixel::Unknown,
            make: String::new(),
            model: String::new(),
            serial_number: String::new(),
        },
    );
    output.change_current_state(
        Some(Mode {
            size: Size::from(size),
            refresh: 60000,
        }),
        None,
        None,
        None,
    );
    output.user_data().insert_if_missing(|| OutputName {
        connector: name.to_owned(),
        make: None,
        model: None,
        serial: None,
    });
    output
}

fn floating_window(id: usize, x: f64, y: f64, w: i32, h: i32) -> TestWindow {
    let mut params = TestWindowParams::new(id);
    params.is_floating = true;
    params.bbox = Rectangle::from_size(Size::from((w, h)));
    params.rules = Some(ResolvedWindowRules {
        default_floating_position: Some(FloatingPosition {
            x: FloatOrInt(x),
            y: FloatOrInt(y),
            relative_to: RelativeTo::TopLeft,
        }),
        ..Default::default()
    });
    TestWindow::new(params)
}

fn docked_window(id: usize, w: i32, h: i32) -> TestWindow {
    let mut params = TestWindowParams::new(id);
    params.is_floating = false;
    params.bbox = Rectangle::from_size(Size::from((w, h)));
    TestWindow::new(params)
}

fn layout_with_output(size: (i32, i32), options: Options) -> (Layout<TestWindow>, Output) {
    let mut layout = Layout::with_options(Clock::with_time(Duration::ZERO), options);
    let output = make_output("DP-1", size);
    layout.add_output(output.clone(), None);
    (layout, output)
}

fn no_border_options() -> Options {
    let mut opts = Options::default();
    opts.layout.border.off = true;
    opts.layout.title_bars.off = true;
    opts
}

#[test]
fn side_by_side_floating_windows_on_ultrawide_not_behind() {
    // Reproduces the Earshot + Antigravity scenario on a 3840x1620 ultrawide monitor:
    // Antigravity focused at x=960..2880, Earshot opens unfocused at x=2880..3840.
    let (mut layout, _) = layout_with_output((3840, 1620), no_border_options());

    let antigravity = floating_window(1, 960., 0., 1920, 1620);
    layout.add_window(
        antigravity.clone(),
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::Yes,
    );
    antigravity.communicate();
    layout.update_window(&1, None);

    let earshot = floating_window(2, 2880., 0., 960, 1620);
    layout.add_window(
        earshot.clone(),
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::No,
    );

    assert_eq!(layout.focus().map(|w| *w.id()), Some(1));
    assert!(
        !layout.is_window_behind(&2),
        "non-overlapping side-by-side floating window must not be considered behind"
    );
    assert!(!layout.is_window_behind(&1));

    // Also verify a 1px rounding seam overlap at x=2879 still does not false-positive.
    let seam_window = floating_window(3, 2879., 0., 960, 1620);
    layout.add_window(
        seam_window,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::No,
    );
    assert!(
        !layout.is_window_behind(&3),
        "1px shared-seam rounding must not count as occlusion"
    );
}

#[test]
fn overlapping_floating_window_behind_active_is_behind() {
    let (mut layout, _) = layout_with_output((3840, 1620), no_border_options());

    let focused = floating_window(1, 960., 0., 1920, 1620);
    layout.add_window(
        focused.clone(),
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::Yes,
    );
    focused.communicate();
    layout.update_window(&1, None);

    // Fully covered behind focused window.
    let hidden = floating_window(2, 1200., 200., 800, 600);
    layout.add_window(
        hidden,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::No,
    );
    assert!(layout.is_window_behind(&2));

    // Partially overlapped on its left edge by focused window (180px overlap).
    let partial = floating_window(3, 2700., 100., 960, 800);
    layout.add_window(
        partial,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::No,
    );
    assert!(layout.is_window_behind(&3));
}

#[test]
fn floating_window_above_older_unfocused_window_is_not_behind() {
    // Focused window on the left; older unfocused window on the right; new unfocused window opens
    // directly below focused (so ABOVE the older window) on the right.
    let (mut layout, _) = layout_with_output((3840, 1620), no_border_options());

    let focused = floating_window(1, 0., 0., 1200, 1620);
    layout.add_window(
        focused,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::Yes,
    );

    let older = floating_window(2, 2000., 100., 900, 800);
    layout.add_window(
        older,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::No,
    );
    assert!(!layout.is_window_behind(&2));

    let newer = floating_window(3, 2000., 100., 900, 800);
    layout.add_window(
        newer,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::No,
    );

    // `newer` was inserted at index 1 (below `focused` at 0, above `older` at 2).
    assert!(
        !layout.is_window_behind(&3),
        "new window above older window and clear of focused window is visible"
    );
    assert!(
        layout.is_window_behind(&2),
        "older window is now occluded by the newer window above it"
    );
}

#[test]
fn window_on_inactive_workspace_is_behind() {
    let (mut layout, _) = layout_with_output((1920, 1080), no_border_options());

    // Add a window on workspace 0 so workspace 1 exists as the empty workspace below.
    let first = floating_window(1, 0., 0., 600, 600);
    layout.add_window(
        first,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::Yes,
    );

    let inactive_ws_id = layout
        .workspaces()
        .nth(1)
        .expect("second workspace must exist")
        .2
        .id();

    // Open a window on the inactive workspace without activating it.
    let other = floating_window(2, 1000., 0., 600, 600);
    layout.add_window(
        other,
        AddWindowTarget::Workspace(inactive_ws_id),
        None,
        None,
        false,
        true,
        ActivateWindow::No,
    );

    assert!(
        layout.is_window_behind(&2),
        "window on an inactive workspace must be considered behind"
    );
}

#[test]
fn window_behind_fullscreen_is_behind() {
    // Test with fullscreen_own_workspace disabled so the new window stays on the same workspace
    // as the fullscreen window.
    let mut opts = no_border_options();
    opts.layout.fullscreen_own_workspace = false;
    let (mut layout, _) = layout_with_output((1920, 1080), opts);

    let fs = docked_window(1, 1920, 1080);
    layout.add_window(
        fs.clone(),
        AddWindowTarget::Auto,
        None,
        None,
        false,
        false,
        ActivateWindow::Yes,
    );
    layout.set_fullscreen(&1, true);
    fs.communicate();
    layout.update_window(&1, None);

    // Floating window opening without focus behind fullscreen docked window.
    let flt = floating_window(2, 100., 100., 500, 400);
    layout.add_window(
        flt,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::No,
    );
    assert!(
        layout.is_window_behind(&2),
        "floating window behind active fullscreen docked window must be behind"
    );

    // Docked window opening without focus on the same workspace as fullscreen docked window.
    let dck = docked_window(3, 500, 400);
    layout.add_window(
        dck,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        false,
        ActivateWindow::No,
    );
    assert!(
        layout.is_window_behind(&3),
        "docked window behind active fullscreen docked window must be behind"
    );
}

#[test]
fn window_redirected_by_fullscreen_own_workspace_is_behind() {
    // Default fullscreen_own_workspace = true: calm_workspace sends new unfocused windows to
    // another workspace, which is inactive -> behind.
    let mut opts = no_border_options();
    opts.layout.fullscreen_own_workspace = true;
    let (mut layout, _) = layout_with_output((1920, 1080), opts);

    let fs = docked_window(1, 1920, 1080);
    layout.add_window(
        fs.clone(),
        AddWindowTarget::Auto,
        None,
        None,
        false,
        false,
        ActivateWindow::Yes,
    );
    layout.set_fullscreen(&1, true);
    fs.communicate();
    layout.update_window(&1, None);

    let bg = floating_window(2, 1200., 100., 500, 400);
    layout.add_window(
        bg,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::No,
    );
    assert!(
        layout.is_window_behind(&2),
        "window redirected to calm workspace while fullscreen is active must be behind"
    );
}

#[test]
fn docked_window_overlapped_by_floating_vs_uncovered() {
    let mut opts = no_border_options();
    opts.layout.gaps = 0.;
    let (mut layout, _) = layout_with_output((2000, 1000), opts);

    // Docked window 1 on the left half, docked window 2 on the right half.
    let d1 = docked_window(1, 1000, 1000);
    layout.add_window(
        d1.clone(),
        AddWindowTarget::Auto,
        None,
        None,
        false,
        false,
        ActivateWindow::Yes,
    );
    d1.communicate();
    layout.update_window(&1, None);

    // Focus a floating window sitting strictly on the left half (x=100..600).
    let flt = floating_window(10, 100., 100., 500, 400);
    layout.add_window(
        flt.clone(),
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::Yes,
    );
    flt.communicate();
    layout.update_window(&10, None);

    // Open a second docked window without focus: splits dock 50/50 so d1 is x=0..1000 (covered by
    // flt at 100..600) and d2 is x=1000..2000 (completely uncovered!).
    let d2 = docked_window(2, 1000, 1000);
    layout.add_window(
        d2,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        false,
        ActivateWindow::No,
    );

    assert!(
        layout.is_window_behind(&1),
        "docked window on left half is covered by active floating window"
    );
    assert!(
        !layout.is_window_behind(&2),
        "docked window on right half is clear of the floating window on the left"
    );

    // Now move the floating window so it overlaps the right-half docked window too.
    layout.move_floating_window(
        Some(&10),
        PositionChange::SetFixed(900.),
        PositionChange::SetFixed(100.),
        false,
    );
    assert!(
        layout.is_window_behind(&2),
        "docked window becomes behind once floating window overlaps it"
    );
}

#[test]
fn floating_window_behind_focused_docked_window_when_dock_on_top() {
    let mut opts = no_border_options();
    opts.layout.gaps = 0.;
    let (mut layout, _) = layout_with_output((2000, 1000), opts);

    // Focused docked window filling the full 2000x1000 screen -> dock_on_top() == true.
    let d1 = docked_window(1, 2000, 1000);
    layout.add_window(
        d1.clone(),
        AddWindowTarget::Auto,
        None,
        None,
        false,
        false,
        ActivateWindow::Yes,
    );
    d1.communicate();
    layout.update_window(&1, None);

    // Floating window opens without focus -> docked window is rendered on top of it.
    let flt = floating_window(2, 1200., 100., 600, 500);
    layout.add_window(
        flt,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::No,
    );
    assert!(
        layout.is_window_behind(&2),
        "floating window under focused docked window must be behind"
    );
}

#[test]
fn docked_window_clipped_outside_viewport_is_behind() {
    let mut opts = no_border_options();
    opts.layout.gaps = 0.;
    opts.layout.camera.min_leaf_width = 500.;
    let (mut layout, _) = layout_with_output((1000, 800), opts);

    // Two docked windows fill 1000px exactly; adding a third without focus grows the dock canvas
    // to 1500px while the camera stays on active window 1 (at x=0..500), pushing window 3 outside
    // the 1000px viewport.
    let d1 = docked_window(1, 500, 800);
    layout.add_window(
        d1.clone(),
        AddWindowTarget::Auto,
        None,
        None,
        false,
        false,
        ActivateWindow::Yes,
    );
    d1.communicate();
    layout.update_window(&1, None);

    let d2 = docked_window(2, 500, 800);
    layout.add_window(
        d2.clone(),
        AddWindowTarget::Auto,
        None,
        None,
        false,
        false,
        ActivateWindow::No,
    );
    d2.communicate();
    layout.update_window(&2, None);

    // d2 is at x=500..1000, inside the 1000px viewport.
    assert!(!layout.is_window_behind(&2));

    let d3 = docked_window(3, 500, 800);
    layout.add_window(
        d3,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        false,
        ActivateWindow::No,
    );

    // With 3 leaves of min_leaf_width=500 on a 1000px monitor (camera anchored at active leaf 1 on
    // the left), the rightmost leaf is outside the visible 1000px viewport.
    assert!(
        layout.is_window_behind(&2) || layout.is_window_behind(&3),
        "at least one docked window must be outside the 1000px viewport when canvas is 1500px wide"
    );
    // Specifically verify whichever leaf sits past x=1000 reports behind.
    let ws = layout.active_workspace().unwrap();
    for (id, rect) in ws.tiles_with_render_positions().map(|(t, pos, _)| {
        (
            *t.window().id(),
            Rectangle::new(pos, t.tile_expected_or_current_size()),
        )
    }) {
        if rect.loc.x + rect.size.w > 1001. {
            assert!(
                layout.is_window_behind(&id),
                "docked window {id} at {rect:?} extends past 1000px viewport and must be behind"
            );
        }
    }
}

#[test]
fn minimized_window_above_does_not_occlude_below() {
    let (mut layout, _) = layout_with_output((1920, 1080), no_border_options());

    let top = floating_window(1, 200., 100., 800, 600);
    layout.add_window(
        top,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::Yes,
    );

    let bottom = floating_window(2, 200., 100., 800, 600);
    layout.add_window(
        bottom,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::No,
    );
    assert!(layout.is_window_behind(&2));

    // Minimize `top`: now `top` is hidden (`is_window_behind == true`) and `bottom` is uncovered.
    layout.minimize_window(Some(&1));
    assert!(layout.is_window_behind(&1));
    assert!(!layout.is_window_behind(&2));
}

#[test]
fn multi_monitor_active_workspace_uncovered_is_not_behind() {
    let (mut layout, _out1) = layout_with_output((1920, 1080), no_border_options());
    let out2 = make_output("DP-2", (1920, 1080));
    layout.add_output(out2.clone(), None);

    // Focused window on DP-1.
    let w1 = floating_window(1, 0., 0., 1920, 1080);
    layout.add_window(
        w1,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::Yes,
    );

    // Unfocused window opens on DP-2's active workspace with nothing covering it.
    let w2 = floating_window(2, 100., 100., 800, 600);
    layout.add_window(
        w2,
        AddWindowTarget::Output(&out2),
        None,
        None,
        false,
        true,
        ActivateWindow::No,
    );

    assert_eq!(layout.focus().map(|w| *w.id()), Some(1));
    assert!(
        !layout.is_window_behind(&2),
        "uncovered window on another monitor's active workspace is visible, not behind"
    );
}

#[test]
fn side_by_side_floating_windows_with_borders_and_fractional_scale() {
    let mut opts = Options::default();
    opts.layout.border.off = false;
    opts.layout.border.width = 4.;
    opts.layout.title_bars.off = false;

    let mut layout = Layout::with_options(Clock::with_time(Duration::ZERO), opts);
    let output = make_output("DP-1", (3840, 1620));
    output.change_current_state(
        None,
        None,
        Some(smithay::output::Scale::Fractional(1.25)),
        None,
    );
    layout.add_output(output, None);

    // At 1.25 scale, logical view is 3072x1296. Border is rounded to physical pixels (4.0 logical).
    // Tile size = window_size + 2 * border_width (8) horizontally.
    // Put window 1 at x=768 with window width 1528 -> tile width 1536 -> x=768..2304.
    let w1 = floating_window(1, 768., 0., 1528, 1200);
    layout.add_window(
        w1.clone(),
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::Yes,
    );
    w1.communicate();
    layout.update_window(&1, None);

    // Window 2 sits immediately to the right at x=2304 with tile width 768 -> x=2304..3072.
    let w2 = floating_window(2, 2304., 0., 760, 1200);
    layout.add_window(
        w2,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::No,
    );
    assert!(
        !layout.is_window_behind(&2),
        "side-by-side floating windows with borders at fractional scale must not false-positive"
    );

    // Window 3 overlaps window 1 by 20px (x=2284..3052).
    let w3 = floating_window(3, 2284., 0., 760, 1200);
    layout.add_window(
        w3,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::No,
    );
    assert!(
        layout.is_window_behind(&3),
        "overlapping floating window with borders at fractional scale must be behind"
    );
}

#[test]
fn borderless_fullscreen_floating_window_covers_new_windows() {
    let (mut layout, _) = layout_with_output((3840, 1620), no_border_options());

    // Borderless fullscreen floating app (fills the entire 3840x1620 output).
    let video = floating_window(1, 0., 0., 3840, 1620);
    layout.add_window(
        video.clone(),
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::Yes,
    );
    video.communicate();
    layout.update_window(&1, None);

    let bg_float = floating_window(2, 2880., 0., 960, 1620);
    layout.add_window(
        bg_float,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::No,
    );
    assert!(layout.is_window_behind(&2));

    let bg_dock = docked_window(3, 960, 1620);
    layout.add_window(
        bg_dock,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        false,
        ActivateWindow::No,
    );
    assert!(layout.is_window_behind(&3));
}

#[test]
fn inactive_tab_in_dock_tab_group_is_behind() {
    use crate::layout::dock::DockTarget;

    let mut opts = no_border_options();
    opts.layout.gaps = 0.;
    let (mut layout, _) = layout_with_output((1920, 1080), opts);

    let d1 = docked_window(1, 1920, 1080);
    layout.add_window(
        d1.clone(),
        AddWindowTarget::Auto,
        None,
        None,
        false,
        false,
        ActivateWindow::Yes,
    );
    d1.communicate();
    layout.update_window(&1, None);

    // Rest over the center of d1 past the tab-hover dwell delay so insert_position returns Tab.
    let center = Point::from((960., 540.));
    let _ = layout
        .active_workspace()
        .unwrap()
        .scrolling_insert_position(center);
    layout.clock.set_complete_instantly(false);
    layout.clock.set_unadjusted(Duration::from_secs(2));

    let d2 = docked_window(2, 1920, 1080);
    let ws = layout.active_workspace_mut().unwrap();
    let InsertPosition::Dock(dock) = ws.scrolling_insert_position(center) else {
        panic!("center of docked window must produce a DockTarget::Tab insert position");
    };
    assert!(
        matches!(dock.target, DockTarget::Tab(_)),
        "expected DockTarget::Tab, got {dock:?}"
    );
    let tile = ws.make_tile(d2);
    ws.add_tile_docked(tile, dock, true);

    assert!(!layout.is_window_behind(&2), "active tab must be visible");
    assert!(layout.is_window_behind(&1), "hidden tab must be behind");
}

#[test]
fn three_column_floating_unfocused_right_above_older_right_not_behind() {
    // 3-column ultrawide floating layout:
    // - left [0..960]
    // - center [960..2880] (focused, idx 0)
    // - older right [2880..3840] (below)
    // When a new unfocused window opens in [2880..3840] at idx 1 (below focused center, above
    // older right at idx 2), it does not overlap the focused center window so it is fully visible.
    let (mut layout, _) = layout_with_output((3840, 1620), no_border_options());

    let older_right = floating_window(1, 2880., 27., 960, 1593);
    layout.add_window(
        older_right.clone(),
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::Yes,
    );
    older_right.communicate();
    layout.update_window(&1, None);

    let left = floating_window(2, 0., 27., 960, 1593);
    layout.add_window(
        left.clone(),
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::Yes,
    );
    left.communicate();
    layout.update_window(&2, None);

    let center = floating_window(3, 960., 27., 1920, 1593);
    layout.add_window(
        center.clone(),
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::Yes,
    );
    center.communicate();
    layout.update_window(&3, None);

    // New unfocused right-column window is inserted at idx 1 (above older_right at idx 2).
    let new_right = floating_window(4, 2880., 27., 960, 1593);
    layout.add_window(
        new_right,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::No,
    );

    assert_eq!(layout.focus().unwrap().id(), &3);
    assert!(
        !layout.is_window_behind(&4),
        "new right-column window at idx 1 above older right-column window must not be behind"
    );
    assert!(
        layout.is_window_behind(&1),
        "older right-column window covered by new right-column window must be behind"
    );
}

#[test]
fn three_column_floating_unfocused_right_behind_focused_right_is_behind() {
    // Same 3-column ultrawide layout, except the right column [2880..3840] is focused (idx 0).
    // An unfocused window opening in [2880..3840] at idx 1 sits directly behind the focused
    // right-column window and must be reported as behind.
    let (mut layout, _) = layout_with_output((3840, 1620), no_border_options());

    let left = floating_window(1, 0., 27., 960, 1593);
    layout.add_window(
        left.clone(),
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::Yes,
    );
    left.communicate();
    layout.update_window(&1, None);

    let center = floating_window(2, 960., 27., 1920, 1593);
    layout.add_window(
        center.clone(),
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::Yes,
    );
    center.communicate();
    layout.update_window(&2, None);

    let focused_right = floating_window(3, 2880., 27., 960, 1593);
    layout.add_window(
        focused_right.clone(),
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::Yes,
    );
    focused_right.communicate();
    layout.update_window(&3, None);

    let new_right = floating_window(4, 2880., 27., 960, 1593);
    layout.add_window(
        new_right,
        AddWindowTarget::Auto,
        None,
        None,
        false,
        true,
        ActivateWindow::No,
    );

    assert_eq!(layout.focus().unwrap().id(), &3);
    assert!(
        layout.is_window_behind(&4),
        "new right-column window at idx 1 behind focused right-column window at idx 0 must be behind"
    );
}
