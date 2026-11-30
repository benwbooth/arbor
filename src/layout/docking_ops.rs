//! arbor: whole-workspace docking operations (TrellisWM-style): Arrange Windows docks every
//! floating window into a tidy grid, Float All Windows undocks everything where it is, and the
//! Desktop (the floating windows) can be hidden to see the docked windows unobstructed.

use smithay::utils::{Logical, Point};

use super::{FloatingActive, Workspace};
use crate::layout::dock::{next_minimize_seq, DockInsert, DockSide, DockTarget};
use crate::layout::LayoutElement;
use crate::utils::transaction::Transaction;

impl<W: LayoutElement> Workspace<W> {
    /// Whether the Desktop (floating windows) is hidden by `toggle-desktop`.
    pub fn is_desktop_hidden(&self) -> bool {
        self.desktop_hidden
    }

    /// Hides the floating windows so the docked ones show unobstructed, or shows them again.
    /// Hiding with nothing docked does nothing. Focus moves with it.
    pub fn toggle_desktop(&mut self) {
        self.set_desktop_hidden(!self.desktop_hidden);
    }

    pub fn set_desktop_hidden(&mut self, hidden: bool) {
        if hidden && self.dock.is_empty() {
            return;
        }
        self.desktop_hidden = hidden;
        if hidden {
            self.floating_is_active = FloatingActive::No;
        } else if !self.floating.is_empty() {
            self.floating_is_active = FloatingActive::Yes;
        }
    }

    /// Floats every docked window where it is now, at the size it has now (tab groups come
    /// apart; minimized windows stay minimized, floating). Works with docking off too: it is
    /// the way back to free-floating windows.
    pub fn float_all_windows(&mut self) {
        let docked: Vec<(W::Id, Point<f64, Logical>, bool)> = self
            .dock
            .tiles_with_render_positions()
            .map(|(tile, pos, _)| {
                let id = tile.window().id().clone();
                let minimized = self.dock.is_minimized(&id);
                (id, pos, minimized)
            })
            .collect();
        if docked.is_empty() {
            return;
        }
        let zoom = self.dock.camera_view().zoom;
        let active = self.active_window().map(|w| w.id().clone());
        // Back to actual size first: floating windows aren't drawn through the camera.
        self.dock.camera_reset();

        for (id, pos, minimized) in docked {
            if minimized {
                self.dock.restore_window(&id);
            }
            let mut removed = self.dock.remove_tile(&id, Transaction::new());
            removed.tile.stop_move_animations();
            let size = removed.tile.window().size();
            // Where it is on screen now; while zoomed out, keep its centre where it was.
            let tile_size = removed.tile.tile_size();
            let pos = if zoom < 1. {
                let center = pos + tile_size.upscale(zoom).downscale(2.).to_point();
                center - tile_size.downscale(2.).to_point()
            } else {
                pos
            };
            let pos = self.floating.clamp_within_working_area(pos, tile_size);
            removed.tile.floating_pos = Some(self.floating.logical_to_size_frac(pos));
            removed.tile.floating_window_size = Some(size);
            let activate = active.as_ref() == Some(&id);
            self.floating.add_tile(removed.tile, activate);
            if minimized {
                self.floating.minimize_window(&id, next_minimize_seq());
            }
        }
        self.desktop_hidden = false;
        if !self.floating.is_empty() {
            self.floating_is_active = FloatingActive::Yes;
        }
    }

    /// Docks every floating window of this workspace (not dialogs, not minimized ones) in a
    /// grid, left to right and top to bottom in their on-screen order, beside what is docked
    /// already, then gives every split equal shares. Does nothing with docking off.
    pub fn arrange_windows(&mut self) {
        if !self.options.layout.docking.enabled {
            return;
        }
        let mut floating: Vec<(W::Id, Point<f64, Logical>)> = self
            .floating
            .tiles_with_render_positions()
            .filter(|(tile, _)| {
                let id = tile.window().id();
                !self.floating.is_minimized(id) && tile.window().sizing_mode().is_normal()
            })
            .filter(|(tile, _)| {
                // Dialogs stay floating over their parents.
                !self
                    .floating
                    .tiles()
                    .chain(self.dock.tiles())
                    .any(|other| tile.window().is_child_of(other.window()))
            })
            .map(|(tile, pos)| (tile.window().id().clone(), pos))
            .collect();
        if floating.is_empty() {
            return;
        }
        // Reading order: rows by y (within 64 px count as one row), then x.
        floating.sort_by(|(_, a), (_, b)| {
            let row = |p: &Point<f64, Logical>| (p.y / 64.).floor();
            f64::total_cmp(&row(a), &row(b)).then(f64::total_cmp(&a.x, &b.x))
        });

        let n = floating.len();
        let cols = (n as f64).sqrt().ceil() as usize;
        let active = self.active_window().map(|w| w.id().clone());
        let mut placed: Vec<W::Id> = Vec::with_capacity(n);

        for (i, (id, _)) in floating.into_iter().enumerate() {
            let removed = self.floating.remove_tile(&id);
            let (row, col) = (i / cols, i % cols);
            let dock = if row > 0 {
                // Below the window above it in the grid.
                let above = &placed[(row - 1) * cols + col];
                match self.dock.leaf_id_of(above) {
                    Some(leaf) => DockInsert {
                        target: DockTarget::Leaf(leaf),
                        side: DockSide::Bottom,
                    },
                    None => DockInsert {
                        target: DockTarget::Root,
                        side: DockSide::Right,
                    },
                }
            } else if col > 0 {
                // Right of the previous one in the first row.
                match self.dock.leaf_id_of(&placed[col - 1]) {
                    Some(leaf) => DockInsert {
                        target: DockTarget::Leaf(leaf),
                        side: DockSide::Right,
                    },
                    None => DockInsert {
                        target: DockTarget::Root,
                        side: DockSide::Right,
                    },
                }
            } else {
                // The first one goes beside everything docked already.
                DockInsert {
                    target: DockTarget::Root,
                    side: DockSide::Right,
                }
            };
            let mut tile = removed.tile;
            tile.restore_to_floating = false;
            self.dock.add_tile_docked(tile, dock, false);
            placed.push(id);
        }

        self.dock.equalize();
        if let Some(active) = active {
            self.dock.activate_window(&active);
        }
        self.desktop_hidden = false;
        self.floating_is_active = if self.floating.is_empty() {
            FloatingActive::No
        } else {
            self.floating_is_active
        };
        if self.dock.active_window().is_some()
            && placed
                .iter()
                .any(|id| Some(id) == self.active_window().map(|w| w.id()))
        {
            self.floating_is_active = FloatingActive::No;
        }
    }
}
