//! arbor: every app opens where it was last time.
//!
//! When a window closes, hides (unmaps) or arbor quits, its app's placement is stored in
//! the SQLite database `$XDG_STATE_HOME/arbor/windows.db` (`~/.local/state/arbor/windows.db`,
//! table `placements`; an older `windows.json` is imported once): the output, whether
//! it was docked, and for floating windows the position (relative to the working area's top
//! left) and the window size. When a window of that app opens again, the placement fills in the
//! window-rule fields the user's own rules left unset (`default-column-width`,
//! `default-window-height`, `default-floating-position`, `open-on-output`, `open-docked`), so the
//! initial configure already carries the saved size.
//!
//! Each window title also keeps its own placement (the last 16 per app), used when a window
//! opens with a title seen before (keyed by the title a window opened with, not the one it closed
//! with), so an app's settings window and main window each come back
//! to their own spot.
//!
//! Dialogs and other windows with a parent are neither recorded nor placed. When another window
//! of the same app is already open, only the size is restored, so the new window doesn't land
//! exactly on top of the old one. Maximized and fullscreen windows keep their previous record.

use std::cell::RefCell;
use std::collections::BTreeMap;
use std::path::{Path, PathBuf};
use std::sync::mpsc;
use std::time::{Duration, Instant};

use arbor_config::utils::FloatOrInt;
use arbor_config::{FloatingPosition, PresetSize, RelativeTo};
use rusqlite::{params, Connection, OptionalExtension as _};
use serde::{Deserialize, Serialize};
use smithay::reexports::wayland_server::protocol::wl_surface::WlSurface;
use smithay::wayland::compositor::with_states;

use crate::layout::workspace::WorkspaceId;
use crate::window::ResolvedWindowRules;

/// Where an app's window was.
#[derive(Debug, Clone, PartialEq, Serialize, Deserialize)]
pub struct Placement {
    /// Output (connector) name.
    pub output: String,
    /// Named workspace, if the window was on a named workspace.
    #[serde(default)]
    pub workspace_name: Option<String>,
    /// 0-based workspace index on `output` when saved.
    #[serde(default)]
    pub workspace_idx: Option<usize>,
    /// Whether it was docked (in the dock tree) rather than floating.
    #[serde(default)]
    pub docked: bool,
    /// Floating: top-left of the tile, relative to the working area's top-left.
    #[serde(default)]
    pub pos: Option<(f64, f64)>,
    /// Floating: window size (without arbor's title bar and border).
    #[serde(default)]
    pub size: Option<(i32, i32)>,
    /// Docked: window size (width, height) when docked.
    #[serde(default)]
    pub dock_size: Option<(i32, i32)>,
    /// Whether the window was maximized to edges when closed.
    #[serde(default)]
    pub maximized: bool,
    /// Whether the window was fullscreen when closed.
    #[serde(default)]
    pub fullscreen: bool,
}

/// Ephemeral workspace info kept in memory for the current compositor session (not persisted to
/// SQLite): lets a restarted window return to its exact workspace even if workspace indices shift
/// or its unnamed workspace temporarily collapsed when it closed.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct RememberedWorkspace {
    pub workspace_id: Option<WorkspaceId>,
    pub workspace_idx: Option<usize>,
    pub was_alone: bool,
    pub recorded_at: Option<Instant>,
}

impl RememberedWorkspace {
    /// True when the window closed recently enough that reopening it is likely an app restart
    /// (`ben dev`, `devloop`, crash relaunch) rather than a fresh launch hours later.
    pub fn is_recent_restart(&self) -> bool {
        self.recorded_at
            .is_some_and(|t| t.elapsed() < Duration::from_secs(60))
    }
}

/// How many window titles are remembered per app (most recent kept).
const TITLES_PER_APP: usize = 16;

/// The old JSON store (`windows.json`), imported once into the database.
#[derive(Debug, Default, Deserialize)]
struct JsonFile {
    #[serde(default)]
    apps: BTreeMap<String, Placement>,
    #[serde(default)]
    titles: BTreeMap<String, Vec<(String, Placement)>>,
}

/// The stored placements: an in-memory copy for lookups while windows open, written through to
/// SQLite on a background thread so the compositor never waits for the disk.
#[derive(Debug, Default)]
pub struct WindowMemory {
    writer: Option<mpsc::Sender<Write>>,
    writer_thread: Option<std::thread::JoinHandle<()>>,
    apps: BTreeMap<String, Placement>,
    /// Per app, the last placement of each window title, oldest first.
    titles: BTreeMap<String, Vec<(String, Placement)>>,
    /// Per `(app_id, title)` ephemeral workspace metadata for the running compositor session.
    ephemeral_ws: BTreeMap<(String, String), RememberedWorkspace>,
}

/// One change for the writer thread.
#[derive(Debug)]
enum Write {
    /// The app's last window (`title` empty) or one of its titles, at `seq` (recency).
    Upsert {
        app_id: String,
        title: String,
        placement: Placement,
        seq: i64,
    },
    /// Forget an app's title (dropped from the most recent `TITLES_PER_APP`).
    Delete { app_id: String, title: String },
}

/// `$XDG_STATE_HOME/arbor/windows.db`.
pub fn default_path() -> Option<PathBuf> {
    let state = std::env::var_os("XDG_STATE_HOME")
        .map(PathBuf::from)
        .filter(|p| p.is_absolute())
        .or_else(|| std::env::var_os("HOME").map(|h| Path::new(&h).join(".local/state")))?;
    Some(state.join("arbor").join("windows.db"))
}

const SCHEMA: &str = "
    PRAGMA journal_mode = WAL;
    PRAGMA synchronous = NORMAL;
    CREATE TABLE IF NOT EXISTS placements (
        app_id TEXT NOT NULL,
        title  TEXT NOT NULL,          -- '' = the app's last window
        output TEXT NOT NULL,
        docked INTEGER NOT NULL,
        x REAL, y REAL,                -- floating: tile position in the working area
        w INTEGER, h INTEGER,          -- floating: window size
        seq INTEGER NOT NULL,          -- recency (higher = newer)
        ws_name TEXT,                  -- named workspace, if any
        ws_idx INTEGER,                -- 0-based workspace index on output
        dock_w INTEGER, dock_h INTEGER,-- docked: window size
        maximized INTEGER NOT NULL DEFAULT 0,
        fullscreen INTEGER NOT NULL DEFAULT 0,
        PRIMARY KEY (app_id, title)
    );";

fn migrate_schema(conn: &Connection) -> rusqlite::Result<()> {
    let mut stmt = conn.prepare("PRAGMA table_info(placements)")?;
    let cols: Vec<String> = stmt
        .query_map([], |row| row.get::<_, String>(1))?
        .collect::<Result<_, _>>()?;
    let additions = [
        ("ws_name", "ALTER TABLE placements ADD COLUMN ws_name TEXT"),
        ("ws_idx", "ALTER TABLE placements ADD COLUMN ws_idx INTEGER"),
        ("dock_w", "ALTER TABLE placements ADD COLUMN dock_w INTEGER"),
        ("dock_h", "ALTER TABLE placements ADD COLUMN dock_h INTEGER"),
        (
            "maximized",
            "ALTER TABLE placements ADD COLUMN maximized INTEGER NOT NULL DEFAULT 0",
        ),
        (
            "fullscreen",
            "ALTER TABLE placements ADD COLUMN fullscreen INTEGER NOT NULL DEFAULT 0",
        ),
    ];
    for (col, sql) in additions {
        if !cols.iter().any(|c| c == col) {
            conn.execute(sql, [])?;
        }
    }
    Ok(())
}

fn open(path: &Path) -> rusqlite::Result<Connection> {
    if let Some(dir) = path.parent() {
        let _ = std::fs::create_dir_all(dir);
    }
    let conn = Connection::open(path)?;
    conn.execute_batch(SCHEMA)?;
    migrate_schema(&conn)?;
    Ok(conn)
}

fn row_placement(row: &rusqlite::Row) -> rusqlite::Result<Placement> {
    let x: Option<f64> = row.get("x")?;
    let y: Option<f64> = row.get("y")?;
    let w: Option<i32> = row.get("w")?;
    let h: Option<i32> = row.get("h")?;
    let ws_name: Option<String> = row.get("ws_name")?;
    let ws_idx: Option<i64> = row.get("ws_idx")?;
    let dock_w: Option<i32> = row.get("dock_w")?;
    let dock_h: Option<i32> = row.get("dock_h")?;
    let maximized: bool = row.get("maximized")?;
    let fullscreen: bool = row.get("fullscreen")?;
    Ok(Placement {
        output: row.get("output")?,
        workspace_name: ws_name.filter(|s| !s.is_empty()),
        workspace_idx: ws_idx.and_then(|i| usize::try_from(i).ok()),
        docked: row.get("docked")?,
        pos: x.zip(y),
        size: w.zip(h),
        dock_size: dock_w.zip(dock_h),
        maximized,
        fullscreen,
    })
}

fn upsert(
    conn: &Connection,
    app_id: &str,
    title: &str,
    p: &Placement,
    seq: i64,
) -> rusqlite::Result<()> {
    conn.execute(
        "INSERT INTO placements (app_id, title, output, docked, x, y, w, h, seq, ws_name, ws_idx, dock_w, dock_h, maximized, fullscreen)
         VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, ?10, ?11, ?12, ?13, ?14, ?15)
         ON CONFLICT (app_id, title) DO UPDATE SET
           output = excluded.output, docked = excluded.docked, x = excluded.x, y = excluded.y,
           w = excluded.w, h = excluded.h, seq = excluded.seq,
           ws_name = excluded.ws_name, ws_idx = excluded.ws_idx,
           dock_w = excluded.dock_w, dock_h = excluded.dock_h,
           maximized = excluded.maximized, fullscreen = excluded.fullscreen",
        params![
            app_id,
            title,
            p.output,
            p.docked,
            p.pos.map(|p| p.0),
            p.pos.map(|p| p.1),
            p.size.map(|s| s.0),
            p.size.map(|s| s.1),
            seq,
            p.workspace_name.as_deref(),
            p.workspace_idx.map(|i| i as i64),
            p.dock_size.map(|s| s.0),
            p.dock_size.map(|s| s.1),
            p.maximized,
            p.fullscreen,
        ],
    )?;
    Ok(())
}

/// Copies the old `windows.json` next to `db` into the database, once (it's renamed after).
fn import_json(conn: &Connection, db: &Path) {
    let json = db.with_extension("json");
    let Ok(data) = std::fs::read(&json) else {
        return;
    };
    let Ok(file) = serde_json::from_slice::<JsonFile>(&data) else {
        warn!("window memory: couldn't read {}", json.display());
        return;
    };
    let mut seq = 0;
    let res = (|| -> rusqlite::Result<()> {
        let tx = conn.unchecked_transaction()?;
        for (app_id, p) in &file.apps {
            upsert(&tx, app_id, "", p, seq)?;
        }
        for (app_id, list) in &file.titles {
            for (title, p) in list {
                seq += 1;
                upsert(&tx, app_id, title, p, seq)?;
            }
        }
        tx.commit()
    })();
    match res {
        Ok(()) => {
            info!("window memory: imported {}", json.display());
            let _ = std::fs::rename(&json, json.with_extension("json.imported"));
        }
        Err(err) => warn!("window memory: couldn't import {}: {err}", json.display()),
    }
}

fn read_all(conn: &Connection) -> rusqlite::Result<Vec<(String, String, Placement, i64)>> {
    let mut stmt = conn.prepare("SELECT * FROM placements ORDER BY seq")?;
    let rows = stmt.query_map([], |row| {
        Ok((
            row.get::<_, String>("app_id")?,
            row.get::<_, String>("title")?,
            row_placement(row)?,
            row.get::<_, i64>("seq")?,
        ))
    })?;
    rows.collect()
}

impl WindowMemory {
    /// Opens the database at `path` (`None`: in memory only, for tests).
    pub fn load(path: Option<PathBuf>) -> Self {
        let mut mem = Self::default();
        let Some(path) = path else {
            return mem;
        };
        let conn = match open(&path) {
            Ok(conn) => conn,
            Err(err) => {
                warn!("window memory: couldn't open {}: {err}", path.display());
                return mem;
            }
        };
        let empty: bool = conn
            .query_row("SELECT 1 FROM placements LIMIT 1", [], |_| Ok(()))
            .optional()
            .map(|r| r.is_none())
            .unwrap_or(true);
        if empty {
            import_json(&conn, &path);
        }
        match read_all(&conn) {
            Ok(rows) => {
                for (app_id, title, placement, _) in rows {
                    if title.is_empty() {
                        mem.apps.insert(app_id, placement);
                    } else {
                        mem.titles.entry(app_id).or_default().push((title, placement));
                    }
                }
            }
            Err(err) => warn!("window memory: couldn't read {}: {err}", path.display()),
        }

        let (tx, rx) = mpsc::channel::<Write>();
        let spawned = std::thread::Builder::new()
            .name(String::from("window-memory"))
            .spawn(move || {
                for write in rx {
                    let res = match &write {
                        Write::Upsert {
                            app_id,
                            title,
                            placement,
                            seq,
                        } => upsert(&conn, app_id, title, placement, *seq),
                        Write::Delete { app_id, title } => conn
                            .execute(
                                "DELETE FROM placements WHERE app_id = ?1 AND title = ?2",
                                params![app_id, title],
                            )
                            .map(|_| ()),
                    };
                    if let Err(err) = res {
                        warn!("window memory: couldn't store {write:?}: {err}");
                    }
                }
            });
        match spawned {
            Ok(handle) => {
                mem.writer = Some(tx);
                mem.writer_thread = Some(handle);
            }
            Err(err) => warn!("window memory: couldn't start the writer thread: {err}"),
        }
        mem
    }

    /// Where `app_id`'s window titled `title` was, else where its last window was.
    pub fn get(&self, app_id: &str, title: Option<&str>) -> Option<&Placement> {
        self.get_with_workspace(app_id, title).map(|(p, _)| p)
    }

    /// Like [`Self::get`], also returning the ephemeral workspace metadata from the current
    /// compositor session (falling back to the persisted `workspace_idx` when loaded from disk).
    pub fn get_with_workspace(
        &self,
        app_id: &str,
        title: Option<&str>,
    ) -> Option<(&Placement, Option<RememberedWorkspace>)> {
        let matched = title.filter(|t| !t.is_empty()).and_then(|title| {
            self.titles
                .get(app_id)?
                .iter()
                .find(|(t, _)| t == title)
                .map(|(t, p)| (t.as_str(), p))
        });
        let (key_title, placement) = match matched {
            Some(pair) => pair,
            None => ("", self.apps.get(app_id)?),
        };
        let ws = self
            .ephemeral_ws
            .get(&(app_id.to_owned(), key_title.to_owned()))
            .copied()
            .or_else(|| {
                placement.workspace_idx.map(|idx| RememberedWorkspace {
                    workspace_id: None,
                    workspace_idx: Some(idx),
                    was_alone: false,
                    recorded_at: None,
                })
            });
        Some((placement, ws))
    }

    fn write(&self, write: Write) {
        if let Some(writer) = &self.writer {
            let _ = writer.send(write);
        }
    }

    /// Stores `placement` for `app_id` and its window `title` (written to the database when it
    /// changed).
    pub fn record(&mut self, app_id: &str, title: Option<&str>, placement: Placement) {
        self.record_full(app_id, title, None, placement, None, false);
    }

    /// Stores `placement` (and ephemeral workspace info) for `app_id`, updating `opening_title`,
    /// `closing_title` (if different), and when `single_window` is true also updating any older
    /// title entries in the same dynamic document-title family (e.g. `"Kog"` <->
    /// `"Start Jingle — Kog"`, `"Mail — Almanac"` <-> `"Calendar — Almanac"`).
    pub fn record_full(
        &mut self,
        app_id: &str,
        opening_title: Option<&str>,
        closing_title: Option<&str>,
        placement: Placement,
        ephemeral_ws: Option<RememberedWorkspace>,
        single_window: bool,
    ) {
        if app_id.is_empty() {
            return;
        }
        // Recency for the titles: milliseconds since the epoch.
        let seq = std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)
            .map(|d| d.as_millis() as i64)
            .unwrap_or(0);
        let mut changed = false;
        if let Some(ws) = ephemeral_ws {
            self.ephemeral_ws
                .insert((app_id.to_owned(), String::new()), ws);
        }
        if self.apps.get(app_id) != Some(&placement) {
            self.apps.insert(app_id.to_owned(), placement.clone());
            self.write(Write::Upsert {
                app_id: app_id.to_owned(),
                title: String::new(),
                placement: placement.clone(),
                seq,
            });
            changed = true;
        }

        let mut titles_to_record: Vec<String> = Vec::new();
        if let Some(t) = opening_title.filter(|t| !t.is_empty()) {
            titles_to_record.push(t.to_owned());
        }
        if let Some(t) = closing_title.filter(|t| !t.is_empty()) {
            if !titles_to_record.iter().any(|x| x == t) {
                titles_to_record.push(t.to_owned());
            }
        }
        if single_window && !titles_to_record.is_empty() {
            if let Some(existing) = self.titles.get(app_id) {
                let mut family_matches: Vec<String> = Vec::new();
                for (et, _) in existing {
                    if !titles_to_record.iter().any(|x| x == et)
                        && titles_to_record
                            .iter()
                            .any(|rt| same_title_family(et, rt))
                    {
                        family_matches.push(et.clone());
                    }
                }
                titles_to_record.extend(family_matches);
            }
        }

        for title in &titles_to_record {
            if let Some(ws) = ephemeral_ws {
                self.ephemeral_ws
                    .insert((app_id.to_owned(), title.clone()), ws);
            }
            let list = self.titles.entry(app_id.to_owned()).or_default();
            let idx = list.iter().position(|(t, _)| t == title);
            if idx.map(|i| &list[i].1) != Some(&placement) || idx != Some(list.len() - 1) {
                if let Some(i) = idx {
                    list.remove(i);
                }
                list.push((title.clone(), placement.clone()));
                let mut dropped = vec![];
                while list.len() > TITLES_PER_APP {
                    dropped.push(list.remove(0).0);
                }
                self.write(Write::Upsert {
                    app_id: app_id.to_owned(),
                    title: title.clone(),
                    placement: placement.clone(),
                    seq,
                });
                for dtitle in dropped {
                    self.ephemeral_ws
                        .remove(&(app_id.to_owned(), dtitle.clone()));
                    self.write(Write::Delete {
                        app_id: app_id.to_owned(),
                        title: dtitle,
                    });
                }
                changed = true;
            }
        }
        if changed {
            debug!("window memory: {app_id} {opening_title:?} -> {placement:?}");
        }
    }

    /// Waits until everything recorded so far is in the database, then stops writing (arbor is
    /// quitting or restarting in place, which exits without running destructors).
    pub fn flush(&mut self) {
        drop(self.writer.take());
        if let Some(handle) = self.writer_thread.take() {
            let _ = handle.join();
        }
    }
}

/// Extracts the app-name suffix from a document title like `"Start Jingle — Kog"` or
/// `"Untitled - Turbine"`, returning the trimmed suffix after the last `" — "` or `" - "`,
/// or the whole title if it has no separator.
fn title_family_suffix(title: &str) -> Option<&str> {
    let sep = title
        .rfind(" — ")
        .map(|i| (i, " — ".len()))
        .or_else(|| title.rfind(" - ").map(|i| (i, " - ".len())));
    let suffix = match sep {
        Some((i, len)) => title[i + len..].trim(),
        None => title.trim(),
    };
    (!suffix.is_empty()).then_some(suffix)
}

/// True when two titles of the same app are dynamic document/view variants of the same main window
/// (e.g. `"Kog"` and `"Start Jingle — Kog"`, or `"Mail — Almanac"` and `"Calendar — Almanac"`),
/// rather than distinct windows like `"Settings"` and `"Screenshot — Region"` or `"Main"` and
/// `"Settings"`.
fn same_title_family(a: &str, b: &str) -> bool {
    if a == b {
        return true;
    }
    let a_has_sep = a.contains(" — ") || a.contains(" - ");
    let b_has_sep = b.contains(" — ") || b.contains(" - ");
    if !a_has_sep && !b_has_sep {
        return false;
    }
    let (Some(sa), Some(sb)) = (title_family_suffix(a), title_family_suffix(b)) else {
        return false;
    };
    sa.eq_ignore_ascii_case(sb)
}

/// The placement a new toplevel should open with, kept in its surface's data map so that every
/// window-rule computation (initial configure, later recomputes) sees it.
#[derive(Default)]
struct RememberedPlacement(RefCell<Option<(Placement, Option<RememberedWorkspace>)>>);

/// Attaches `placement` (or clears it with `None`) to a toplevel's surface.
pub fn set_for_surface(
    surface: &WlSurface,
    placement: Option<(Placement, Option<RememberedWorkspace>)>,
) {
    with_states(surface, |states| {
        let data = states.data_map.get_or_insert(RememberedPlacement::default);
        *data.0.borrow_mut() = placement;
    });
}

/// Returns the remembered workspace attached to `surface`, if any.
pub fn remembered_workspace(surface: &WlSurface) -> Option<RememberedWorkspace> {
    with_states(surface, |states| {
        states
            .data_map
            .get::<RememberedPlacement>()
            .and_then(|data| data.0.borrow().as_ref().and_then(|(_, ws)| *ws))
    })
}

/// The title a toplevel had when it first opened. Its placement is stored under that title,
/// not the title it has when it closes: apps put the folder or command in the title (grove,
/// tessera), and the next window opens with its startup title again, so that's what lookups use.
#[derive(Default)]
struct OpeningTitle(RefCell<Option<String>>);

/// Remembers `title` as the toplevel's opening title, unless it already has one.
pub fn set_opening_title(surface: &WlSurface, title: Option<String>) {
    with_states(surface, |states| {
        let data = states.data_map.get_or_insert(OpeningTitle::default);
        let mut data = data.0.borrow_mut();
        if data.is_none() {
            *data = title;
        }
    });
}

/// The toplevel's opening title (see [`OpeningTitle`]).
pub fn opening_title(surface: &WlSurface) -> Option<String> {
    with_states(surface, |states| {
        states
            .data_map
            .get::<OpeningTitle>()
            .and_then(|data| data.0.borrow().clone())
    })
}

/// Fills the rule fields the user's window rules left unset from the surface's placement.
pub fn apply_to_rules(surface: &WlSurface, rules: &mut ResolvedWindowRules) {
    let placement = with_states(surface, |states| {
        states
            .data_map
            .get::<RememberedPlacement>()
            .and_then(|data| data.0.borrow().as_ref().map(|(p, _)| p.clone()))
    });
    if let Some(placement) = placement {
        fill_rules(&placement, rules);
    }
}

fn fill_rules(placement: &Placement, rules: &mut ResolvedWindowRules) {
    if rules.open_on_output.is_none() && !placement.output.is_empty() {
        rules.open_on_output = Some(placement.output.clone());
    }
    if rules.open_on_workspace.is_none() {
        if let Some(ref name) = placement.workspace_name {
            if !name.is_empty() {
                rules.open_on_workspace = Some(name.clone());
            }
        }
    }
    if placement.fullscreen && rules.open_fullscreen.is_none() {
        rules.open_fullscreen = Some(true);
    } else if placement.maximized && rules.open_maximized_to_edges.is_none() {
        rules.open_maximized_to_edges = Some(true);
    }
    if placement.docked {
        if rules.open_docked.is_none() && rules.open_floating.is_none() {
            rules.open_docked = Some(true);
        }
        if let Some((w, h)) = placement.dock_size {
            if rules.default_width.is_none() && w > 0 {
                rules.default_width = Some(Some(PresetSize::Fixed(w.max(1))));
            }
            if rules.default_height.is_none() && h > 0 {
                rules.default_height = Some(Some(PresetSize::Fixed(h.max(1))));
            }
        }
        return;
    }
    if let Some((w, h)) = placement.size {
        if rules.default_width.is_none() {
            rules.default_width = Some(Some(PresetSize::Fixed(w.max(1))));
        }
        if rules.default_height.is_none() {
            rules.default_height = Some(Some(PresetSize::Fixed(h.max(1))));
        }
    }
    if let Some((x, y)) = placement.pos {
        if rules.default_floating_position.is_none() {
            rules.default_floating_position = Some(FloatingPosition {
                x: FloatOrInt(x.clamp(-65535., 65535.)),
                y: FloatOrInt(y.clamp(-65535., 65535.)),
                relative_to: RelativeTo::TopLeft,
            });
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn floating() -> Placement {
        Placement {
            output: String::from("DP-1"),
            workspace_name: None,
            workspace_idx: Some(1),
            docked: false,
            pos: Some((100., 50.)),
            size: Some((800, 600)),
            dock_size: None,
            maximized: false,
            fullscreen: false,
        }
    }

    #[test]
    fn fills_only_unset_fields() {
        let mut rules = ResolvedWindowRules {
            default_width: Some(Some(PresetSize::Proportion(0.5))),
            ..Default::default()
        };
        fill_rules(&floating(), &mut rules);
        assert_eq!(rules.default_width, Some(Some(PresetSize::Proportion(0.5))));
        assert_eq!(rules.default_height, Some(Some(PresetSize::Fixed(600))));
        assert_eq!(rules.open_on_output.as_deref(), Some("DP-1"));
        let pos = rules.default_floating_position.unwrap();
        assert_eq!((pos.x.0, pos.y.0), (100., 50.));
        assert_eq!(pos.relative_to, RelativeTo::TopLeft);
        assert_eq!(rules.open_docked, None);
    }

    #[test]
    fn docked_opens_docked_with_saved_size() {
        let mut rules = ResolvedWindowRules::default();
        let p = Placement {
            docked: true,
            pos: None,
            size: None,
            dock_size: Some((900, 720)),
            workspace_name: Some(String::from("Work")),
            ..floating()
        };
        fill_rules(&p, &mut rules);
        assert_eq!(rules.open_docked, Some(true));
        assert_eq!(rules.default_width, Some(Some(PresetSize::Fixed(900))));
        assert_eq!(rules.default_height, Some(Some(PresetSize::Fixed(720))));
        assert_eq!(rules.open_on_workspace.as_deref(), Some("Work"));

        // A user rule saying floating wins.
        let mut rules = ResolvedWindowRules {
            open_floating: Some(true),
            ..Default::default()
        };
        fill_rules(&p, &mut rules);
        assert_eq!(rules.open_docked, None);
    }

    #[test]
    fn maximized_and_fullscreen_fill_rules_while_keeping_floating_fallback() {
        let mut rules = ResolvedWindowRules::default();
        let p = Placement {
            maximized: true,
            ..floating()
        };
        fill_rules(&p, &mut rules);
        assert_eq!(rules.open_maximized_to_edges, Some(true));
        assert_eq!(rules.open_fullscreen, None);
        assert_eq!(rules.default_width, Some(Some(PresetSize::Fixed(800))));
        assert!(rules.default_floating_position.is_some());

        let mut rules = ResolvedWindowRules::default();
        let p_fs = Placement {
            fullscreen: true,
            ..floating()
        };
        fill_rules(&p_fs, &mut rules);
        assert_eq!(rules.open_fullscreen, Some(true));
        assert_eq!(rules.open_maximized_to_edges, None);
    }

    #[test]
    fn title_family_propagates_document_titles_but_keeps_distinct_windows_separate() {
        let mut mem = WindowMemory::default();
        let old = Placement {
            pos: Some((1360., 527.)),
            size: Some((1120, 540)),
            workspace_idx: Some(0),
            ..floating()
        };
        let moved = Placement {
            pos: Some((2880., 0.)),
            size: Some((960, 1593)),
            workspace_idx: Some(1),
            ..floating()
        };
        mem.record_full("kog", Some("Kog"), None, old, None, true);
        mem.record_full(
            "kog",
            Some("Start Jingle — Kog"),
            None,
            moved.clone(),
            None,
            true,
        );
        // Opening again as "Kog" must get the moved placement, not the stale one!
        assert_eq!(mem.get("kog", Some("Kog")), Some(&moved));
        assert_eq!(mem.get("kog", Some("Start Jingle — Kog")), Some(&moved));

        // Distinct windows (e.g. org.quickshell Settings vs Screenshot — Region) stay separate.
        let settings_p = Placement {
            pos: Some((0., 0.)),
            size: Some((960, 1563)),
            ..floating()
        };
        let shot_p = Placement {
            pos: Some((1510., 757.)),
            size: Some((860, 600)),
            ..floating()
        };
        mem.record_full(
            "org.quickshell",
            Some("Settings"),
            None,
            settings_p.clone(),
            None,
            true,
        );
        mem.record_full(
            "org.quickshell",
            Some("Screenshot — Region"),
            None,
            shot_p.clone(),
            None,
            true,
        );
        assert_eq!(mem.get("org.quickshell", Some("Settings")), Some(&settings_p));
        assert_eq!(
            mem.get("org.quickshell", Some("Screenshot — Region")),
            Some(&shot_p)
        );
    }

    #[test]
    fn migrates_legacy_sqlite_schema() {
        let dir = std::env::temp_dir().join(format!("arbor-wm-mig-{}", std::process::id()));
        std::fs::create_dir_all(&dir).unwrap();
        let path = dir.join("windows.db");
        {
            let conn = Connection::open(&path).unwrap();
            conn.execute_batch(
                "CREATE TABLE placements (
                    app_id TEXT NOT NULL,
                    title TEXT NOT NULL,
                    output TEXT NOT NULL,
                    docked INTEGER NOT NULL,
                    x REAL, y REAL, w INTEGER, h INTEGER,
                    seq INTEGER NOT NULL,
                    PRIMARY KEY (app_id, title)
                );
                INSERT INTO placements VALUES ('almanac', '', 'DP-1', 0, 10.0, 20.0, 960, 1593, 1);",
            )
            .unwrap();
        }
        let mut mem = WindowMemory::load(Some(path.clone()));
        let loaded = mem.get("almanac", None).unwrap().clone();
        assert_eq!(loaded.pos, Some((10.0, 20.0)));
        assert_eq!(loaded.size, Some((960, 1593)));
        assert_eq!(loaded.workspace_idx, None);
        assert!(!loaded.maximized);

        let updated = Placement {
            workspace_idx: Some(2),
            maximized: true,
            ..loaded
        };
        mem.record("almanac", None, updated.clone());
        mem.flush();

        let again = WindowMemory::load(Some(path));
        assert_eq!(again.get("almanac", None), Some(&updated));
        let _ = std::fs::remove_dir_all(dir);
    }

    #[test]
    fn store_round_trip() {
        let dir = std::env::temp_dir().join(format!("arbor-wm-test-{}", std::process::id()));
        let path = dir.join("windows.db");
        let mut mem = WindowMemory::load(Some(path.clone()));
        mem.record("org.example.App", Some("Main"), floating());
        let settings = Placement {
            pos: Some((5., 5.)),
            workspace_name: Some(String::from("Tools")),
            workspace_idx: Some(2),
            dock_size: Some((780, 540)),
            maximized: true,
            ..floating()
        };
        mem.record("org.example.App", Some("Settings"), settings.clone());
        mem.flush();
        let again = WindowMemory::load(Some(path));
        // A known title gets its own place; anything else the app's last window's.
        assert_eq!(
            again.get("org.example.App", Some("Main")),
            Some(&floating())
        );
        assert_eq!(
            again.get("org.example.App", Some("Settings")),
            Some(&settings)
        );
        assert_eq!(again.get("org.example.App", Some("Other")), Some(&settings));
        assert_eq!(again.get("org.example.App", None), Some(&settings));
        assert_eq!(again.get("nope", None), None);
        let _ = std::fs::remove_dir_all(dir);
    }

    #[test]
    fn imports_json_once() {
        let dir = std::env::temp_dir().join(format!("arbor-wm-json-{}", std::process::id()));
        std::fs::create_dir_all(&dir).unwrap();
        std::fs::write(
            dir.join("windows.json"),
            r#"{"version":1,"apps":{"treetop":{"output":"DP-1","docked":false,"pos":[10.0,20.0],"size":[900,700]}},
               "titles":{"treetop":[["treetop",{"output":"DP-1","docked":true,"pos":null,"size":null}]]}}"#,
        )
        .unwrap();
        let mem = WindowMemory::load(Some(dir.join("windows.db")));
        assert_eq!(mem.get("treetop", None).unwrap().size, Some((900, 700)));
        assert!(mem.get("treetop", Some("treetop")).unwrap().docked);
        assert!(!dir.join("windows.json").exists());
        assert!(dir.join("windows.json.imported").exists());
        let _ = std::fs::remove_dir_all(dir);
    }

    #[test]
    fn keeps_the_newest_titles() {
        let dir = std::env::temp_dir().join(format!("arbor-wm-titles-{}", std::process::id()));
        let path = dir.join("windows.db");
        let mut mem = WindowMemory::load(Some(path.clone()));
        for i in 0..(TITLES_PER_APP + 3) {
            mem.record("app", Some(&format!("t{i}")), floating());
        }
        mem.flush();
        let again = WindowMemory::load(Some(path));
        assert_eq!(again.titles["app"].len(), TITLES_PER_APP);
        assert_eq!(again.titles["app"][0].0, "t3");
        let _ = std::fs::remove_dir_all(dir);
    }
}

use smithay::desktop::Window;
use smithay::wayland::shell::xdg::ToplevelSurface;

use crate::arbor::State;
use crate::utils::with_toplevel_role;

fn app_id_of(toplevel: &ToplevelSurface) -> String {
    with_toplevel_role(toplevel, |role| role.app_id.clone()).unwrap_or_default()
}

fn title_of(toplevel: &ToplevelSurface) -> Option<String> {
    with_toplevel_role(toplevel, |role| role.title.clone())
}

impl State {
    /// Before a toplevel's initial configure: attach where its app's window was last time.
    pub fn window_memory_prepare(&mut self, toplevel: &ToplevelSurface) {
        let app_id = app_id_of(toplevel);
        let placement = if app_id.is_empty() || toplevel.parent().is_some() {
            None
        } else {
            let title = title_of(toplevel);
            set_opening_title(toplevel.wl_surface(), title.clone());
            self.arbor
                .window_memory
                .get_with_workspace(&app_id, title.as_deref())
                .map(|(p, ws)| (p.clone(), ws))
                .map(|(mut p, mut ws)| {
                    // Another window of this app is already open: restore only the size, so the
                    // new window opens on the current workspace and doesn't cover the existing one.
                    let other_open = self.arbor.layout.windows().any(|(_, mapped)| {
                        mapped.toplevel() != toplevel && app_id_of(mapped.toplevel()) == app_id
                    });
                    if other_open {
                        p.pos = None;
                        p.workspace_name = None;
                        p.workspace_idx = None;
                        p.maximized = false;
                        p.fullscreen = false;
                        ws = None;
                    }
                    (p, ws)
                })
        };
        set_for_surface(toplevel.wl_surface(), placement);
    }

    /// Remembers where `window` is (before it closes or unmaps).
    pub fn window_memory_record(&mut self, window: &Window) {
        let Some(toplevel) = window.toplevel() else {
            return;
        };
        if toplevel.parent().is_some() {
            return;
        }
        let app_id = app_id_of(toplevel);
        if app_id.is_empty() {
            return;
        }
        let Some((mut placement, rem_ws)) = self.arbor.layout.window_placement(window) else {
            return;
        };
        let open_title = opening_title(toplevel.wl_surface());
        let close_title = title_of(toplevel);
        let lookup_title = open_title.as_deref().or(close_title.as_deref());

        if let Some(prev) = self.arbor.window_memory.get(&app_id, lookup_title) {
            if placement.maximized || placement.fullscreen {
                // Keep the previous normal floating/docked geometry so unmaximizing or
                // unfullscreening returns to where the window used to be.
                placement.docked = prev.docked;
                placement.pos = prev.pos;
                placement.size = prev.size;
                placement.dock_size = prev.dock_size;
            } else if placement.docked {
                // Docked now: keep the last floating geometry for when it floats again.
                placement.pos = prev.pos;
                placement.size = prev.size;
            } else {
                // Floating now: keep the last docked size for when it docks again.
                placement.dock_size = prev.dock_size;
            }
        }

        let other_open = self.arbor.layout.windows().any(|(_, mapped)| {
            mapped.window != *window && app_id_of(mapped.toplevel()) == app_id
        });
        self.arbor.window_memory.record_full(
            &app_id,
            open_title.as_deref(),
            close_title.as_deref(),
            placement,
            Some(rem_ws),
            !other_open,
        );
    }

    /// Remembers every open window (arbor is quitting or restarting).
    pub fn window_memory_record_all(&mut self) {
        let windows: Vec<Window> = self
            .arbor
            .layout
            .windows()
            .map(|(_, mapped)| mapped.window.clone())
            .collect();
        for window in windows {
            self.window_memory_record(&window);
        }
    }
}
