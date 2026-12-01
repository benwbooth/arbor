//! Dock-tree operations on `Layout`: minimize and restore, tab groups, title bars and the camera.

use smithay::output::Output;
use smithay::utils::{Logical, Point};

use super::title_bar::TitleBarHit;
use super::{InteractiveMoveState, Layout, LayoutElement, MonitorSet};

/// arbor: longest side (logical px) a docked window is drawn at while it is dragged.
const DRAG_PREVIEW_MAX: f64 = 520.;

impl<W: LayoutElement> Layout<W> {
    /// Minimizes a docked window (the focused one if `window` is `None`).
    /// Rearranges the dock tree of the workspace holding `window` into `shape`.
    pub fn apply_dock_shape_for(&mut self, window: &W::Id, shape: &super::dock::DockShape<W::Id>) {
        if let Some(ws) = self.workspaces_mut().find(|ws| ws.has_window(window)) {
            ws.apply_dock_shape(shape);
        }
    }

    /// Puts back the dock camera of the workspace holding `window` (in-place restarts).
    pub fn restore_camera_for(
        &mut self,
        window: &W::Id,
        mode: super::camera::CameraMode,
        view: super::camera::CameraView,
    ) {
        if let Some(ws) = self.workspaces_mut().find(|ws| ws.has_window(window)) {
            ws.restore_camera(mode, view);
        }
    }

    /// Puts back the saved camera views of the workspace holding `window` (restarts, login).
    pub fn restore_saved_views_for(
        &mut self,
        window: &W::Id,
        saved: [Option<super::camera::HistoryEntry>; super::camera::SAVED_VIEWS],
    ) {
        if let Some(ws) = self.workspaces_mut().find(|ws| ws.has_window(window)) {
            ws.dock_mut().restore_saved_views(saved);
        }
    }

    pub fn minimize_window(&mut self, window: Option<&W::Id>) {
        if let Some(InteractiveMoveState::Moving(move_)) = &self.interactive_move {
            if window.is_none_or(|win| win == move_.tile.window().id()) {
                return;
            }
        }

        let workspace = match window {
            Some(window) => self.workspaces_mut().find(|ws| ws.has_window(window)),
            None => self.active_workspace_mut(),
        };
        if let Some(ws) = workspace {
            ws.minimize_window(window);
        }
    }

    /// Restores a minimized window into its slot and focuses it. With `window` set to `None`,
    /// restores the most recently minimized window on the active workspace.
    pub fn restore_window(&mut self, window: Option<&W::Id>) {
        let window = match window {
            Some(window) => window.clone(),
            None => {
                let Some(ws) = self.active_workspace() else {
                    return;
                };
                let Some(window) = ws.last_minimized_window() else {
                    return;
                };
                window.clone()
            }
        };

        // Activating a minimized window restores it.
        self.activate_window(&window);
    }

    /// Shows the next (or previous) tab of the focused tab group.
    pub fn focus_tab(&mut self, forwards: bool) {
        if let Some(ws) = self.active_workspace_mut() {
            ws.focus_tab(forwards);
        }
    }

    /// The title bar part under the pointer, and its window.
    pub fn title_bar_under(
        &self,
        output: &Output,
        pos_within_output: Point<f64, Logical>,
    ) -> Option<(&W, TitleBarHit)> {
        if self.interactive_move.is_some() || self.is_overview_open() {
            return None;
        }
        let mon = self.monitor_for_output(output)?;
        let (ws, geo) = mon.workspace_under(pos_within_output)?;
        ws.title_bar_under(pos_within_output - geo.loc)
    }

    /// Updates the title bar button hover state for the pointer. Returns whether anything
    /// changed.
    pub fn update_title_bar_hover(
        &mut self,
        pointer: Option<(&Output, Point<f64, Logical>)>,
    ) -> bool {
        let overview = self.is_overview_open();
        let MonitorSet::Normal { monitors, .. } = &mut self.monitor_set else {
            return false;
        };

        let mut changed = false;
        for mon in monitors {
            let under = pointer
                .filter(|(output, _)| !overview && *output == &mon.output)
                .and_then(|(_, pos)| {
                    let (ws, geo) = mon.workspace_under(pos)?;
                    Some((ws.id(), pos - geo.loc))
                });
            for ws in &mut mon.workspaces {
                let pos = under.filter(|(id, _)| *id == ws.id()).map(|(_, pos)| pos);
                changed |= ws.update_title_bar_hover(pos);
            }
        }
        changed
    }

    /// Scale of the interactively moved window: the overview zoom, times the camera zoom of the
    /// workspace under it for docked windows.
    pub(super) fn interactive_move_zoom(&self) -> f64 {
        let zoom = self.overview_zoom();
        let Some(InteractiveMoveState::Moving(move_)) = &self.interactive_move else {
            return zoom;
        };
        if move_.is_floating {
            return zoom;
        }
        let camera_zoom = self
            .monitor_for_output(&move_.output)
            .and_then(|mon| mon.workspace_under(move_.pointer_pos_within_output))
            .map_or(1., |(ws, _)| ws.dock().camera_view().zoom);
        // A docked window is dragged as a small preview held where it was grabbed: at its docked
        // size it covered the windows it could dock beside, and the insert hint drawn on them
        // (the docking tutorial's tab step: A never seemed to light up under a big B).
        let size = move_.tile.tile_size();
        let longest = f64::max(size.w, size.h) * camera_zoom;
        let preview = if longest > DRAG_PREVIEW_MAX {
            DRAG_PREVIEW_MAX / longest
        } else {
            1.
        };
        zoom * camera_zoom * preview
    }

    /// Runs a camera action on the active workspace's dock tree.
    pub fn camera_action(&mut self, f: impl FnOnce(&mut super::dock::DockSpace<W>)) {
        if let Some(ws) = self.active_workspace_mut() {
            f(ws.dock_mut());
        }
    }

    /// Frames `window` with its workspace's camera and focuses it. A window drawn as part of
    /// an icon tile frames the whole tile.
    pub fn camera_frame_window(&mut self, window: &W::Id) {
        self.activate_window(window);
        if let Some(ws) = self.workspaces_mut().find(|ws| ws.has_window(window)) {
            let dock = ws.dock_mut();
            if !dock.camera_frame_icon_tile(Some(window)) {
                dock.camera_frame_window(Some(window));
            }
        }
    }

    /// Frames the icon tile of the focused docked window, if it is drawn as one. Returns
    /// whether it did.
    pub fn frame_focused_icon_tile(&mut self) -> bool {
        let Some(ws) = self.active_workspace_mut() else {
            return false;
        };
        if ws
            .active_window()
            .is_none_or(|win| ws.is_floating(win.id()))
        {
            return false;
        }
        ws.dock_mut().camera_frame_icon_tile(None)
    }

    /// Zooms the camera of the workspace under the pointer by `factor` around the pointer.
    pub fn camera_zoom_at(
        &mut self,
        output: &Output,
        pos_within_output: Point<f64, Logical>,
        factor: f64,
    ) {
        if self.is_overview_open() {
            return;
        }
        let Some(mon) = self.monitor_for_output(output) else {
            return;
        };
        let Some((ws, geo)) = mon.workspace_under(pos_within_output) else {
            return;
        };
        let (id, pos) = (ws.id(), pos_within_output - geo.loc);
        if let Some(ws) = self.workspaces_mut().find(|ws| ws.id() == id) {
            ws.dock_mut().camera_zoom_by(factor, pos);
        }
    }

    /// Whether a plain pinch at the pointer zooms the camera: over a zoomed-out dock tree, or
    /// over empty space.
    pub fn camera_pinch_allowed(
        &self,
        output: &Output,
        pos_within_output: Point<f64, Logical>,
    ) -> bool {
        if self.interactive_move.is_some() || self.is_overview_open() {
            return false;
        }
        let Some(mon) = self.monitor_for_output(output) else {
            return false;
        };
        let Some((ws, geo)) = mon.workspace_under(pos_within_output) else {
            return false;
        };
        let pos = pos_within_output - geo.loc;
        match ws.window_under(pos) {
            None => true,
            // Zoomed-out docked windows take no input themselves; floating ones keep theirs.
            Some((win, _)) => ws.dock().is_zoomed() && !ws.is_floating(win.id()),
        }
    }

    /// Ends a pinch on the workspace under the pointer.
    pub fn camera_pinch_end(&mut self, output: &Output, pos_within_output: Point<f64, Logical>) {
        let Some(mon) = self.monitor_for_output(output) else {
            return;
        };
        let Some((ws, _)) = mon.workspace_under(pos_within_output) else {
            return;
        };
        let id = ws.id();
        if let Some(ws) = self.workspaces_mut().find(|ws| ws.id() == id) {
            ws.dock_mut().camera_pinch_end();
        }
    }

    /// The docked window under the pointer while its camera is zoomed.
    pub fn zoomed_dock_window_under(
        &self,
        output: &Output,
        pos_within_output: Point<f64, Logical>,
    ) -> Option<&W> {
        if self.interactive_move.is_some() || self.is_overview_open() {
            return None;
        }
        let mon = self.monitor_for_output(output)?;
        let (ws, geo) = mon.workspace_under(pos_within_output)?;
        ws.zoomed_dock_window_under(pos_within_output - geo.loc)
    }

    pub fn is_minimized(&self, window: &W::Id) -> bool {
        self.workspaces()
            .any(|(_, _, ws)| ws.has_window(window) && ws.is_minimized(window))
    }

    /// arbor: hides (or shows again) a window's tile while the minimize effect draws it.
    pub fn set_genie_hidden(&mut self, window: &W::Id, hidden: bool) {
        for ws in self.workspaces_mut() {
            for tile in ws.tiles_mut() {
                if tile.window().id() == window {
                    tile.set_genie_hidden(hidden);
                    return;
                }
            }
        }
    }
}

/// arbor: whole-workspace docking operations and the docking state for IPC.
impl<W: LayoutElement> Layout<W> {
    /// Hides or shows the Desktop (floating windows) of the focused workspace.
    pub fn toggle_desktop(&mut self) {
        if let Some(ws) = self.active_workspace_mut() {
            ws.toggle_desktop();
        }
    }

    /// Floats every docked window of the focused workspace where it is.
    pub fn float_all_windows(&mut self) {
        if let Some(ws) = self.active_workspace_mut() {
            ws.float_all_windows();
        }
    }

    /// Docks every floating window of the focused workspace in a grid.
    pub fn arrange_windows(&mut self) {
        if let Some(ws) = self.active_workspace_mut() {
            ws.arrange_windows();
        }
    }

    /// Gives every docked window of the focused workspace an equal share.
    pub fn balance_docked_windows(&mut self) {
        if let Some(ws) = self.active_workspace_mut() {
            ws.dock_mut().equalize();
        }
    }

    /// Zooms the camera of `output`'s active workspace to `rect` (output-local).
    pub fn camera_frame_output_rect(
        &mut self,
        output: &Output,
        rect: smithay::utils::Rectangle<f64, Logical>,
    ) {
        if let Some(mon) = self.monitor_for_output_mut(output) {
            mon.active_workspace().dock_mut().camera_frame_view_rect(rect);
        }
    }

    /// Docking state of the focused workspace.
    pub fn docking_state(&self) -> arbor_ipc::DockingState {
        let enabled = self.options.layout.docking.enabled;
        let Some(ws) = self.active_workspace() else {
            return arbor_ipc::DockingState {
                enabled,
                ..Default::default()
            };
        };
        let dock = ws.dock();
        let (mode, _) = dock.camera_state();
        let (can_go_back, can_go_forward) = dock.camera_history_state();
        arbor_ipc::DockingState {
            enabled,
            docked: dock.tiles().count() as u32,
            floating: ws.floating().tiles().count() as u32,
            zoomed: dock.is_zoomed(),
            showing_all: mode == super::camera::CameraMode::ShowAll,
            can_go_back,
            can_go_forward,
            saved_views: dock.saved_views(),
            desktop_hidden: ws.is_desktop_hidden(),
        }
    }
}
