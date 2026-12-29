//! arbor: what window memory (window_memory.rs) needs from the layout.

use std::time::Instant;

use smithay::output::Output;

use super::workspace::WorkspaceId;
use super::{Layout, LayoutElement, MonitorSet};
use crate::window_memory::{Placement, RememberedWorkspace};

impl<W: LayoutElement> Layout<W> {
    /// Where `window` is now, for remembering it: its output, workspace, docked or floating,
    /// maximized/fullscreen state, floating position/size, and docked size.
    pub fn window_placement(&self, window: &W::Id) -> Option<(Placement, RememberedWorkspace)> {
        for mon in self.monitors() {
            for (ws_idx, ws) in mon.workspaces.iter().enumerate() {
                if !ws.has_window(window) {
                    continue;
                }
                let output = mon.output().name();
                let workspace_name = ws.name().cloned();
                let workspace_id = ws.id();
                let was_alone = workspace_name.is_none() && ws.windows().count() <= 1;
                let rem_ws = RememberedWorkspace {
                    workspace_id: Some(workspace_id),
                    workspace_idx: Some(ws_idx),
                    was_alone,
                    recorded_at: Some(Instant::now()),
                };

                let win = ws.windows().find(|w| w.id() == window)?;
                let mode = win.pending_sizing_mode();
                if !mode.is_normal() {
                    // Maximized or fullscreen: remember the sizing state and workspace; the
                    // caller preserves the previous normal floating/docked geometry so restoring
                    // from maximized/fullscreen still returns to the prior size and position.
                    return Some((
                        Placement {
                            output,
                            workspace_name,
                            workspace_idx: Some(ws_idx),
                            docked: false,
                            pos: None,
                            size: None,
                            dock_size: None,
                            maximized: mode.is_maximized(),
                            fullscreen: mode.is_fullscreen(),
                        },
                        rem_ws,
                    ));
                }

                if !ws.is_floating(window) {
                    let size = win.expected_size().unwrap_or_else(|| win.size());
                    let dock_size = (size.w > 0 && size.h > 0).then_some((size.w, size.h));
                    return Some((
                        Placement {
                            output,
                            workspace_name,
                            workspace_idx: Some(ws_idx),
                            docked: true,
                            pos: None,
                            size: None,
                            dock_size,
                            maximized: false,
                            fullscreen: false,
                        },
                        rem_ws,
                    ));
                }

                let (pos, size) = ws.floating_placement(window)?;
                return Some((
                    Placement {
                        output,
                        workspace_name,
                        workspace_idx: Some(ws_idx),
                        docked: false,
                        pos: Some((pos.x.round(), pos.y.round())),
                        size: Some((size.w, size.h)),
                        dock_size: None,
                        maximized: false,
                        fullscreen: false,
                    },
                    rem_ws,
                ));
            }
        }
        None
    }

    /// Resolves a remembered workspace on `output` (read-only, for initial configure).
    pub fn find_remembered_workspace(
        &self,
        output: Option<&Output>,
        rem: RememberedWorkspace,
    ) -> Option<&super::workspace::Workspace<W>> {
        let mon = output
            .and_then(|o| self.monitor_for_output(o))
            .or_else(|| self.active_monitor_ref())?;
        if let Some(id) = rem.workspace_id {
            if let Some(ws) = mon.workspaces.iter().find(|ws| ws.id() == id) {
                return Some(ws);
            }
        }
        let idx = rem.workspace_idx?;
        if mon.workspaces.is_empty() {
            return None;
        }
        mon.workspaces.get(idx.min(mon.workspaces.len() - 1))
    }

    /// Resolves a remembered workspace on `output` when a window maps, inserting a fresh unnamed
    /// workspace at `idx` if the window was alone on that workspace before a recent restart and
    /// another workspace shifted into that slot when the old workspace collapsed.
    pub fn resolve_remembered_workspace_for_map(
        &mut self,
        output: Option<&Output>,
        rem: RememberedWorkspace,
    ) -> Option<WorkspaceId> {
        let MonitorSet::Normal {
            monitors,
            active_monitor_idx,
            ..
        } = &mut self.monitor_set
        else {
            return None;
        };
        let mon_idx = output
            .and_then(|o| monitors.iter().position(|m| &m.output == o))
            .unwrap_or(*active_monitor_idx);
        let mon = monitors.get_mut(mon_idx)?;

        if let Some(id) = rem.workspace_id {
            if mon.workspaces.iter().any(|ws| ws.id() == id) {
                return Some(id);
            }
        }

        let idx = rem.workspace_idx?;
        if mon.workspaces.is_empty() {
            return None;
        }
        let clamped = idx.min(mon.workspaces.len() - 1);
        if rem.was_alone
            && rem.is_recent_restart()
            && mon.workspaces[clamped].has_windows_or_name()
        {
            mon.add_workspace_at(clamped);
        }
        mon.workspaces.get(clamped).map(|ws| ws.id())
    }
}
