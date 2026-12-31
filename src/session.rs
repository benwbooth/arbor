//! Plasma-style session restore.
//!
//! On quit (and every few minutes while running) arbor saves the running apps to
//! `$XDG_STATE_HOME/arbor/session.json` (`~/.local/state/arbor/session.json`): for each window
//! its app id, how to launch it (the app's desktop entry, or the process command line), its
//! workspace, its dock tree slot (the whole tree shape with splits, fractions and tab groups) or
//! floating geometry, and maximized/fullscreen/minimized. At the next session start
//! (`session-restore { on; }`, the default) the apps are launched again, one launch per saved
//! process (an app with several windows in one process gets one launch and is expected to
//! reopen its windows itself, as browsers do), and each window that maps is matched by app id,
//! in saved order, and put back in its place. Windows that don't show up within
//! `RESTORE_TIMEOUT` are forgotten.
//!
//! Apps hidden in the system tray have no window, so they are tracked apart: an app whose
//! windows are all gone while its process keeps running is saved under `background`, and at the
//! next login it is launched again in the background (with the app's start-hidden flag, from
//! its desktop entry's `X-Arbor-Background-Args` or a list of common tray apps), unless an
//! autostart entry starts it anyway.

use std::collections::HashMap;
use std::path::{Path, PathBuf};
use std::time::{Duration, Instant};

use arbor_ipc::PositionChange;
use calloop::timer::{TimeoutAction, Timer};
use serde::{Deserialize, Serialize};
use smithay::desktop::Window;
use smithay::output::Output;

use crate::arbor::State;
use crate::ipc::server::make_ipc_window;
use crate::layout::camera::{CameraMode, CameraView};
use crate::layout::dock::DockShape;
use crate::layout::{ActivateWindow, LayoutElement as _};
use crate::utils::spawning::spawn;
use crate::utils::with_toplevel_role;

pub const SESSION_VERSION: u32 = 1;
/// How long relaunched apps get to map their windows.
const RESTORE_TIMEOUT: Duration = Duration::from_secs(90);
/// A restored app starts as its own user service, `app-restore-<name>-<n>`:
/// hearth's session module orders every `app-*.service` after
/// hearth-ready.service (its tray, notifications and menu registrar up, the
/// portal answering), so an app that asks those once, at start, finds them
/// (the Claude app came up light when the portal hadn't answered yet).
/// Without systemd-run the command runs as before.
fn gated_launch(command: Vec<String>) -> Vec<String> {
    use std::sync::atomic::{AtomicU32, Ordering as AtomicOrdering};
    static N: AtomicU32 = AtomicU32::new(0);
    let has_systemd_run = std::env::var_os("PATH").is_some_and(|p| {
        std::env::split_paths(&p).any(|d| d.join("systemd-run").is_file())
    });
    if !has_systemd_run || command.is_empty() {
        return command;
    }
    let name: String = command[0]
        .rsplit('/')
        .next()
        .unwrap_or("app")
        .chars()
        .map(|c| if c.is_ascii_alphanumeric() || c == '.' || c == '_' { c } else { '_' })
        .collect();
    let unit = format!(
        "app-restore-{name}-{}-{}",
        std::process::id(),
        N.fetch_add(1, AtomicOrdering::Relaxed)
    );
    let mut out: Vec<String> = [
        "systemd-run", "--user", "--collect", "--quiet", "-p", "ExitType=cgroup",
    ]
    .iter()
    .map(|s| s.to_string())
    .collect();
    out.push(format!("--unit={unit}"));
    out.push("--".into());
    out.extend(command);
    out
}

/// Apps are relaunched only once the desktop is up: a monitor is on and a shell has put a
/// panel on screen (hearth's menu bar, any bar), and that has held for `READY_SETTLE`. A fixed
/// 2 s delay relaunched them mid-login, and Chromium/Electron apps (Spotify) whose Wayland
/// connection wasn't answered yet fell back to X11 for good (no fitting into dock slots).
/// Checked every `READY_POLL`; after `READY_MAX` it restores anyway.
const READY_POLL: Duration = Duration::from_millis(250);
const READY_SETTLE: Duration = Duration::from_millis(1500);
const READY_MAX: Duration = Duration::from_secs(30);
const AUTOSAVE_INTERVAL: Duration = Duration::from_secs(180);

#[derive(Debug, Clone, PartialEq, Eq, Serialize, Deserialize)]
pub struct SavedWorkspaceRef {
    /// Output (connector) name.
    pub output: Option<String>,
    /// Index of the workspace on its output, from 0.
    pub index: usize,
    /// Name of a named workspace.
    pub name: Option<String>,
}

#[derive(Debug, Clone, Copy, PartialEq, Serialize, Deserialize)]
pub struct SavedGeometry {
    pub x: f64,
    pub y: f64,
    pub width: i32,
    pub height: i32,
}

#[derive(Debug, Clone, PartialEq, Serialize, Deserialize)]
pub struct SavedWindow {
    /// Id of this entry within the file (dock trees refer to it).
    pub slot: u32,
    pub app_id: String,
    pub title: Option<String>,
    /// Windows with the same `launch_group` came from one process and share one launch.
    pub launch_group: u32,
    /// Command to launch the app (desktop entry `Exec`, or the process command line).
    pub command: Vec<String>,
    /// Desktop entry id the command came from, if any.
    pub desktop_entry: Option<String>,
    pub workspace: SavedWorkspaceRef,
    /// Floating geometry (workspace view coordinates); `None` for docked windows.
    pub floating: Option<SavedGeometry>,
    pub maximized: bool,
    pub fullscreen: bool,
    pub minimized: bool,
    /// Process id when saved: after an in-place restart, an app whose process is still alive
    /// reconnects by itself and is not launched again.
    #[serde(default)]
    pub pid: Option<i32>,
    /// In-place restarts: the window's id, which the next compositor gives it back.
    #[serde(default, skip_serializing_if = "Option::is_none")]
    pub window_id: Option<u64>,
}

/// An app running without a window (hidden in the system tray).
#[derive(Debug, Clone, PartialEq, Serialize, Deserialize)]
pub struct SavedBackgroundApp {
    pub app_id: String,
    /// How to launch it (as for windows), without the start-hidden flag.
    pub command: Vec<String>,
    #[serde(default)]
    pub desktop_entry: Option<String>,
    /// Its process when saved, and that process's command line (to tell a reused pid apart).
    #[serde(default)]
    pub pid: Option<i32>,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub cmdline: Vec<String>,
}

/// Apps seen with a window in this compositor (and background apps carried over from the
/// session it restored), by app id: once their windows are gone, those whose process still
/// runs are the background apps.
static SEEN_APPS: std::sync::Mutex<std::collections::BTreeMap<String, SavedBackgroundApp>> =
    std::sync::Mutex::new(std::collections::BTreeMap::new());

fn seen_apps() -> std::sync::MutexGuard<'static, std::collections::BTreeMap<String, SavedBackgroundApp>> {
    SEEN_APPS.lock().unwrap_or_else(|e| e.into_inner())
}

/// Carries a restored session's background apps over, so they are saved again once their
/// process is found running (they never map a window to be seen by).
fn seed_background(file: &SessionFile) {
    let mut seen = seen_apps();
    for app in &file.background {
        seen.entry(app.app_id.clone()).or_insert_with(|| app.clone());
    }
}

/// Whether `app`'s process is still running; looks it up by its program (argv[0]) when the
/// saved pid is gone (a relaunch at login), and remembers the pid it finds.
fn background_alive(app: &mut SavedBackgroundApp) -> bool {
    if let Some(pid) = app.pid {
        if pid_alive(pid) && (app.cmdline.is_empty() || proc_cmdline(pid) == app.cmdline) {
            return true;
        }
    }
    let Some(program) = app.cmdline.first().cloned() else {
        return false;
    };
    let me = std::process::id() as i32;
    let Ok(dir) = std::fs::read_dir("/proc") else {
        return false;
    };
    for entry in dir.flatten() {
        let Some(pid) = entry.file_name().to_str().and_then(|n| n.parse::<i32>().ok()) else {
            continue;
        };
        if pid == me || !pid_alive(pid) {
            continue;
        }
        let cmdline = proc_cmdline(pid);
        // The program, and its first argument too (the script, for an interpreter).
        if cmdline.first() == Some(&program) && cmdline.get(1) == app.cmdline.get(1) {
            app.pid = Some(pid);
            app.cmdline = cmdline;
            return true;
        }
    }
    false
}

/// Arguments that start a tray app hidden: the desktop entry's `X-Arbor-Background-Args`, or
/// the flag of a well-known tray app.
fn background_args(app: &SavedBackgroundApp, data_dirs: &[PathBuf]) -> Vec<String> {
    let names: Vec<String> = app
        .desktop_entry
        .iter()
        .cloned()
        .chain([app.app_id.clone(), app.app_id.to_lowercase()])
        .collect();
    for dir in data_dirs {
        for name in &names {
            let path = dir.join("applications").join(format!("{name}.desktop"));
            if let Some(args) = desktop_key(&path, "X-Arbor-Background-Args") {
                return parse_exec(&args);
            }
        }
    }
    let id = app.app_id.to_lowercase();
    let flag: &[&str] = match id.as_str() {
        "steam" => &["-silent"],
        "brave-browser" | "chromium-browser" | "chromium" | "google-chrome" => {
            &["--no-startup-window"]
        }
        "discord" | "com.discordapp.discord" | "vesktop" | "dev.vencord.vesktop" => {
            &["--start-minimized"]
        }
        "org.telegram.desktop" | "telegramdesktop" => &["-startintray"],
        "org.keepassxc.keepassxc" | "keepassxc" => &["--minimized"],
        "com.nextcloud.desktopclient.nextcloud" | "nextcloud" => &["--background"],
        "signal" | "signal-desktop" | "org.signal.signal" => &["--start-in-tray"],
        _ => &[],
    };
    flag.iter().map(|s| s.to_string()).collect()
}

/// The value of `key` in a desktop file's `[Desktop Entry]` group.
fn desktop_key(path: &Path, key: &str) -> Option<String> {
    let contents = std::fs::read_to_string(path).ok()?;
    let mut in_entry = false;
    for line in contents.lines() {
        let line = line.trim();
        if line.starts_with('[') {
            in_entry = line == "[Desktop Entry]";
        } else if in_entry {
            if let Some(v) = line.strip_prefix(key).and_then(|r| r.strip_prefix('=')) {
                return Some(v.trim().to_owned());
            }
        }
    }
    None
}

/// Whether the user's autostart folder starts this app at login already.
fn autostarted(app: &SavedBackgroundApp) -> bool {
    let dir = std::env::var_os("XDG_CONFIG_HOME")
        .filter(|v| !v.is_empty())
        .map(PathBuf::from)
        .or_else(|| std::env::var_os("HOME").map(|h| PathBuf::from(h).join(".config")))
        .map(|c| c.join("autostart"));
    let Some(dir) = dir else {
        return false;
    };
    let names: Vec<String> = app
        .desktop_entry
        .iter()
        .cloned()
        .chain([app.app_id.clone(), app.app_id.to_lowercase()])
        .collect();
    names.iter().any(|name| {
        let path = dir.join(format!("{name}.desktop"));
        path.is_file() && desktop_key(&path, "Hidden").as_deref() != Some("true")
    })
}

/// A dock camera (in-place restarts).
#[derive(Debug, Clone, PartialEq, Serialize, Deserialize)]
pub struct SavedCamera {
    /// "follow", "framed", "show-all" or "free".
    pub mode: String,
    #[serde(default)]
    pub depth: usize,
    pub x: f64,
    pub y: f64,
    pub zoom: f64,
}

impl SavedCamera {
    fn new(mode: CameraMode, view: CameraView) -> Self {
        let (mode, depth) = match mode {
            CameraMode::Follow => ("follow", 0),
            CameraMode::Framed { depth } => ("framed", depth),
            CameraMode::ShowAll => ("show-all", 0),
            CameraMode::Free => ("free", 0),
        };
        Self {
            mode: mode.to_owned(),
            depth,
            x: view.offset.x,
            y: view.offset.y,
            zoom: view.zoom,
        }
    }

    fn get(&self) -> (CameraMode, CameraView) {
        let mode = match self.mode.as_str() {
            "framed" => CameraMode::Framed { depth: self.depth },
            "show-all" => CameraMode::ShowAll,
            "free" => CameraMode::Free,
            _ => CameraMode::Follow,
        };
        let view = CameraView {
            offset: smithay::utils::Point::from((self.x, self.y)),
            zoom: if self.zoom > 0. { self.zoom } else { 1. },
        };
        (mode, view)
    }
}

#[derive(Debug, Clone, PartialEq, Serialize, Deserialize)]
pub struct SavedWorkspace {
    pub workspace: SavedWorkspaceRef,
    /// Dock tree with window slots as leaves.
    pub tree: Option<DockShape<u32>>,
    #[serde(default)]
    pub camera: Option<SavedCamera>,
    /// Saved camera views 1..=9 as `[x, y, zoom]` (free views: they don't depend on which
    /// window had focus, whose ids don't survive a restart).
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub views: Vec<Option<[f64; 3]>>,
}

#[derive(Debug, Clone, PartialEq, Serialize, Deserialize, Default)]
pub struct SessionFile {
    pub version: u32,
    pub windows: Vec<SavedWindow>,
    pub workspaces: Vec<SavedWorkspace>,
    /// Slot of the focused window.
    #[serde(default)]
    pub focused: Option<u32>,
    /// In-place restarts: the GlobalShortcuts portal sessions apps have open.
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub portal_sessions: Vec<crate::global_shortcuts::SavedPortalSession>,
    /// In-place restarts: KDE (kglobalaccel) apps' runtime registrations.
    #[serde(default, skip_serializing_if = "Option::is_none")]
    pub kde_shortcuts: Option<crate::kglobalaccel::SavedKde>,
    /// In-place restarts: the window zones the shell set (`SetZones`). The shell's IPC
    /// connections outlive the compositor through the supervisor's proxy, so it never learns of
    /// the restart and doesn't send them again: without these Shift-drag snapping stopped after
    /// every swap until a zone layout was picked again.
    #[serde(default, skip_serializing_if = "Option::is_none")]
    pub zones: Option<arbor_ipc::SetZones>,
    /// Apps running without a window (hidden in the tray), launched again in the background.
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub background: Vec<SavedBackgroundApp>,
}

impl SessionFile {
    /// The launches to do: one per launch group, in saved order.
    pub fn launch_commands(&self) -> Vec<Vec<String>> {
        let mut seen = Vec::new();
        let mut out = Vec::new();
        for win in &self.windows {
            if win.command.is_empty() || seen.contains(&win.launch_group) {
                continue;
            }
            seen.push(win.launch_group);
            out.push(win.command.clone());
        }
        out
    }
}

/// A restore in progress: saved windows waiting for their app to map them.
#[derive(Debug)]
pub struct PendingRestore {
    pub file: SessionFile,
    pub deadline: Instant,
    /// Slots taken by mapped windows.
    pub claimed: Vec<(u32, Window)>,
    /// Launch groups launched so far (in-place restarts launch only the apps that died).
    pub launched: Vec<u32>,
    /// An in-place restart (supervisor.rs) rather than a login.
    pub restart: bool,
}

impl PendingRestore {
    /// Claims the first unclaimed slot for `app_id`, preferring one with the same title.
    pub fn claim(
        &mut self,
        app_id: &str,
        title: Option<&str>,
        pid: Option<i32>,
        window: &Window,
    ) -> Option<SavedWindow> {
        let free = |w: &&SavedWindow| {
            // Case-insensitive: an app saved while it ran under X11 ("Spotify", its WM class)
            // comes back on Wayland ("spotify").
            w.app_id.eq_ignore_ascii_case(app_id) && !self.claimed.iter().any(|(s, _)| *s == w.slot)
        };
        let same_pid = |w: &&SavedWindow| pid.is_some() && w.pid == pid;
        let same_title = |w: &&SavedWindow| title.is_some() && w.title.as_deref() == title;
        // The same process and title, then the same process (the app's windows after an
        // in-place restart), then the same title, then any.
        let windows = &self.file.windows;
        let saved = windows
            .iter()
            .filter(free)
            .find(|w| same_pid(w) && same_title(w))
            .or_else(|| windows.iter().filter(free).find(same_pid))
            .or_else(|| windows.iter().filter(free).find(same_title))
            .or_else(|| windows.iter().find(free))?
            .clone();
        self.claimed.push((saved.slot, window.clone()));
        Some(saved)
    }

    pub fn is_complete(&self) -> bool {
        self.claimed.len() >= self.file.windows.len()
    }
}

/// `$XDG_STATE_HOME/arbor/session.json`.
pub fn default_session_path() -> Option<PathBuf> {
    let state = std::env::var_os("XDG_STATE_HOME")
        .map(PathBuf::from)
        .filter(|p| p.is_absolute())
        .or_else(|| std::env::var_os("HOME").map(|h| Path::new(&h).join(".local/state")))?;
    Some(state.join("arbor").join("session.json"))
}

pub fn load(path: &Path) -> anyhow::Result<SessionFile> {
    let data = std::fs::read(path)?;
    let file: SessionFile = serde_json::from_slice(&data)?;
    anyhow::ensure!(
        file.version == SESSION_VERSION,
        "unsupported session file version {}",
        file.version
    );
    Ok(file)
}

pub fn store(path: &Path, file: &SessionFile) -> anyhow::Result<()> {
    if let Some(dir) = path.parent() {
        std::fs::create_dir_all(dir)?;
    }
    let tmp = path.with_extension("json.tmp");
    std::fs::write(&tmp, serde_json::to_vec_pretty(file)?)?;
    std::fs::rename(&tmp, path)?;
    Ok(())
}

/// Splits a desktop entry `Exec=` value into arguments, dropping field codes (`%f`, `%U`, ...).
pub fn parse_exec(exec: &str) -> Vec<String> {
    let mut args = Vec::new();
    let mut cur = String::new();
    let mut in_quotes = false;
    let mut has_arg = false;
    let mut chars = exec.chars().peekable();
    while let Some(c) = chars.next() {
        match c {
            '"' => {
                in_quotes = !in_quotes;
                has_arg = true;
            }
            '\\' if in_quotes => {
                if let Some(next) = chars.next() {
                    cur.push(next);
                }
            }
            ' ' | '\t' if !in_quotes => {
                if has_arg {
                    args.push(std::mem::take(&mut cur));
                    has_arg = false;
                }
            }
            '%' => match chars.next() {
                Some('%') => {
                    cur.push('%');
                    has_arg = true;
                }
                // Field codes expand to nothing for a plain launch.
                Some(_) => (),
                None => (),
            },
            c => {
                cur.push(c);
                has_arg = true;
            }
        }
    }
    if has_arg && !cur.is_empty() {
        args.push(cur);
    }
    args
}

/// Finds the desktop entry for an app id: `<app-id>.desktop` (as is, lowercase) in the
/// application dirs. Returns the entry id and its parsed `Exec`.
pub fn desktop_entry_for(app_id: &str, data_dirs: &[PathBuf]) -> Option<(String, Vec<String>)> {
    let candidates = [app_id.to_owned(), app_id.to_lowercase()];
    for dir in data_dirs {
        for name in &candidates {
            let path = dir.join("applications").join(format!("{name}.desktop"));
            let Ok(contents) = std::fs::read_to_string(&path) else {
                continue;
            };
            let mut in_entry = false;
            for line in contents.lines() {
                let line = line.trim();
                if line.starts_with('[') {
                    in_entry = line == "[Desktop Entry]";
                } else if in_entry {
                    if let Some(exec) = line.strip_prefix("Exec=") {
                        let args = parse_exec(exec.trim());
                        if !args.is_empty() {
                            return Some((name.clone(), args));
                        }
                    }
                }
            }
        }
    }
    None
}

fn proc_cmdline(pid: i32) -> Vec<String> {
    let Ok(data) = std::fs::read(format!("/proc/{pid}/cmdline")) else {
        return Vec::new();
    };
    data.split(|b| *b == 0)
        .filter(|s| !s.is_empty())
        .map(|s| String::from_utf8_lossy(s).into_owned())
        .collect()
}

fn output_name(output: &Output) -> String {
    output.name()
}

impl State {
    /// Collects the current session.
    pub fn session_collect(&self) -> SessionFile {
        self.session_collect_for(false)
    }

    /// Collects the current session; `for_restart` (in-place restarts) keeps the windows of
    /// apps excluded from session restore too, without a command, so they go back in place when
    /// they reconnect but are never launched.
    pub fn session_collect_for(&self, for_restart: bool) -> SessionFile {
        let config = self.arbor.config.borrow();
        let excluded = &config.session_restore.exclude_app_ids;
        let focused = self.arbor.layout.focus().map(|m| m.window.clone());
        let layout = &self.arbor.layout;
        let data_dirs = crate::layout::icon_tile::data_dirs();

        // Workspace id -> reference.
        let mut ws_refs = HashMap::new();
        for (mon, idx, ws) in layout.workspaces() {
            ws_refs.insert(
                ws.id(),
                SavedWorkspaceRef {
                    output: mon.map(|mon| output_name(mon.output())),
                    index: idx,
                    name: ws.name().cloned(),
                },
            );
        }

        let mut windows = Vec::new();
        let mut slots: Vec<(Window, u32)> = Vec::new();
        let mut groups: HashMap<i32, u32> = HashMap::new();
        let mut next_group = 0;
        layout.with_windows(|mapped, _output, ws_id, win_layout| {
            let has_parent = with_toplevel_role(mapped.toplevel(), |role| role.parent.is_some());
            if has_parent {
                // Dialogs come back with their app, if at all.
                return;
            }
            let ipc = make_ipc_window(mapped, ws_id, win_layout);
            let Some(app_id) = ipc.app_id.clone().filter(|a| !a.is_empty()) else {
                return;
            };
            let is_excluded = excluded.contains(&app_id);
            if is_excluded && !for_restart {
                return;
            }
            let Some(workspace) = ws_id.and_then(|id| ws_refs.get(&id)).cloned() else {
                return;
            };

            let (desktop_entry, command) = if is_excluded {
                (None, Vec::new())
            } else {
                match desktop_entry_for(&app_id, &data_dirs) {
                    Some((id, exec)) => (Some(id), exec),
                    None => (None, ipc.pid.map(proc_cmdline).unwrap_or_default()),
                }
            };
            let launch_group = match ipc.pid {
                Some(pid) => *groups.entry(pid).or_insert_with(|| {
                    next_group += 1;
                    next_group
                }),
                None => {
                    next_group += 1;
                    next_group
                }
            };

            let floating = ipc.is_floating.then(|| {
                let (x, y) = ipc.layout.tile_pos_in_workspace_view.unwrap_or_default();
                SavedGeometry {
                    x,
                    y,
                    width: ipc.layout.window_size.0,
                    height: ipc.layout.window_size.1,
                }
            });
            let mode = mapped.pending_sizing_mode();
            let slot = windows.len() as u32;
            slots.push((mapped.window.clone(), slot));
            windows.push(SavedWindow {
                slot,
                app_id,
                title: ipc.title.clone(),
                launch_group,
                command,
                desktop_entry,
                workspace,
                floating,
                maximized: mode.is_maximized(),
                fullscreen: mode.is_fullscreen(),
                minimized: ipc.is_minimized,
                pid: ipc.pid,
                window_id: Some(mapped.id().get()),
            });
        });

        let mut workspaces = Vec::new();
        for (_, _, ws) in layout.workspaces() {
            let Some(shape) = ws.dock_shape() else {
                continue;
            };
            let tree = shape.filter_map(&|win: &Window| {
                slots.iter().find(|(w, _)| w == win).map(|(_, slot)| *slot)
            });
            if tree.is_none() {
                continue;
            }
            let Some(workspace) = ws_refs.get(&ws.id()).cloned() else {
                continue;
            };
            let camera = for_restart.then(|| {
                let (mode, view) = ws.camera_state();
                SavedCamera::new(mode, view)
            });
            let saved = ws.dock().saved_view_entries();
            let views = if saved.iter().any(Option::is_some) {
                saved
                    .iter()
                    .map(|e| e.map(|(view, _, _)| [view.offset.x, view.offset.y, view.zoom]))
                    .collect()
            } else {
                Vec::new()
            };
            workspaces.push(SavedWorkspace {
                workspace,
                tree,
                camera,
                views,
            });
        }

        let focused = focused.and_then(|f| slots.iter().find(|(w, _)| *w == f).map(|(_, s)| *s));

        // Background apps: seen with a window before, none now, process still running.
        let mut background = Vec::new();
        {
            let mut seen = seen_apps();
            for w in &windows {
                if w.command.is_empty() {
                    continue;
                }
                seen.insert(
                    w.app_id.clone(),
                    SavedBackgroundApp {
                        app_id: w.app_id.clone(),
                        command: w.command.clone(),
                        desktop_entry: w.desktop_entry.clone(),
                        pid: w.pid,
                        cmdline: w.pid.map(proc_cmdline).unwrap_or_default(),
                    },
                );
            }
            seen.retain(|app_id, app| {
                if windows.iter().any(|w| &w.app_id == app_id) {
                    return true;
                }
                if excluded.contains(app_id) || !background_alive(app) {
                    return false;
                }
                background.push(app.clone());
                true
            });
        }

        SessionFile {
            version: SESSION_VERSION,
            windows,
            workspaces,
            focused,
            portal_sessions: Vec::new(),
            kde_shortcuts: None,
            zones: None,
            background,
        }
    }

    /// Saves the session now (`session save`), even if empty.
    pub fn session_save_now(&mut self) {
        let file = self.session_collect();
        self.session_write(&file);
    }

    fn session_write(&self, file: &SessionFile) {
        let Some(path) = self.arbor.session_path.clone() else {
            return;
        };
        match store(&path, file) {
            Ok(()) => debug!(
                "saved session ({} windows) to {}",
                file.windows.len(),
                path.display()
            ),
            Err(err) => warn!("error saving session to {}: {err:?}", path.display()),
        }
    }

    /// Saves the session automatically (on quit, periodically): only with session restore on,
    /// not while a restore is still placing windows, and never overwriting a saved session with
    /// an empty one (at logout the apps may be gone before arbor).
    pub fn session_autosave(&mut self) {
        if self.arbor.config.borrow().session_restore.off || self.arbor.session_restore.is_some() {
            return;
        }
        let file = self.session_collect();
        if file.windows.is_empty() && file.background.is_empty() {
            return;
        }
        self.session_write(&file);
    }

    /// Deletes the saved session (`session clear`).
    pub fn session_clear(&mut self) {
        self.arbor.session_restore = None;
        if let Some(path) = &self.arbor.session_path {
            match std::fs::remove_file(path) {
                Ok(()) => info!("cleared saved session"),
                Err(err) if err.kind() == std::io::ErrorKind::NotFound => (),
                Err(err) => warn!("error removing {}: {err:?}", path.display()),
            }
        }
    }

    /// Restores the saved session now (`session restore`).
    pub fn session_restore_now(&mut self) {
        let Some(path) = self.arbor.session_path.clone() else {
            return;
        };
        match load(&path) {
            Ok(file) => self.session_restore_from(file, true),
            Err(err) => warn!("error loading session from {}: {err:?}", path.display()),
        }
    }

    /// Starts restoring `file`: relaunches its apps (if `launch`) and places windows as they map.
    pub fn session_restore_from(&mut self, file: SessionFile, launch: bool) {
        let excluded = self
            .arbor
            .config
            .borrow()
            .session_restore
            .exclude_app_ids
            .clone();
        let mut file = file;
        file.windows.retain(|w| !excluded.contains(&w.app_id));
        file.background.retain(|a| !excluded.contains(&a.app_id));
        info!(
            "restoring session: {} windows, {} background apps",
            file.windows.len(),
            file.background.len()
        );
        seed_background(&file);
        if launch {
            for command in file.launch_commands() {
                spawn(gated_launch(command), None);
            }
            let data_dirs = crate::layout::icon_tile::data_dirs();
            for app in &file.background {
                let mut probe = app.clone();
                if app.command.is_empty()
                    || file.windows.iter().any(|w| w.app_id == app.app_id)
                    || autostarted(app)
                    || background_alive(&mut probe)
                {
                    continue;
                }
                let mut command = app.command.clone();
                command.extend(background_args(app, &data_dirs));
                info!("relaunching {} in the background: {command:?}", app.app_id);
                spawn(gated_launch(command), None);
            }
        }
        self.arbor.session_restore = Some(PendingRestore {
            file,
            deadline: Instant::now() + RESTORE_TIMEOUT,
            claimed: Vec::new(),
            launched: Vec::new(),
            restart: false,
        });
    }

    /// At session start: restore after a short delay (if `restore`), then autosave
    /// periodically.
    pub fn session_start(&mut self, restore: bool) {
        let off = self.arbor.config.borrow().session_restore.off || !restore;
        let started = Instant::now();
        let mut ready_since: Option<Instant> = None;
        let _ = self.arbor.event_loop.insert_source(
            Timer::from_duration(READY_POLL),
            move |_, _, state| {
                if off {
                    return TimeoutAction::Drop;
                }
                let now = Instant::now();
                if state.session_desktop_ready() {
                    let since = *ready_since.get_or_insert(now);
                    if now.duration_since(since) < READY_SETTLE {
                        return TimeoutAction::ToDuration(READY_POLL);
                    }
                } else {
                    ready_since = None;
                    if now.duration_since(started) < READY_MAX {
                        return TimeoutAction::ToDuration(READY_POLL);
                    }
                    warn!("session restore: the desktop isn't ready after {READY_MAX:?}, restoring anyway");
                }
                if let Some(path) = state.arbor.session_path.clone() {
                    if path.exists() {
                        state.session_restore_now();
                    }
                }
                TimeoutAction::Drop
            },
        );
        let _ = self.arbor.event_loop.insert_source(
            Timer::from_duration(AUTOSAVE_INTERVAL),
            |_, _, state| {
                state.session_autosave();
                TimeoutAction::ToDuration(AUTOSAVE_INTERVAL)
            },
        );
    }

    /// The desktop is up for relaunching apps: a monitor exists and a shell has a panel (any
    /// layer surface on the top or overlay layer: hearth's menu bar, another shell's bar).
    fn session_desktop_ready(&self) -> bool {
        use smithay::desktop::layer_map_for_output;
        use smithay::wayland::shell::wlr_layer::Layer;
        let mut any_output = false;
        let mut panel = false;
        for output in self.arbor.layout.outputs() {
            any_output = true;
            let map = layer_map_for_output(output);
            if map
                .layers()
                .any(|l| matches!(l.layer(), Layer::Top | Layer::Overlay))
            {
                panel = true;
            }
        }
        any_output && panel
    }

    /// A window just mapped: if it belongs to the restoring session, put it in its place.
    pub fn session_restore_place(&mut self, window: &Window) {
        let Some(pending) = &mut self.arbor.session_restore else {
            return;
        };
        if Instant::now() > pending.deadline {
            debug!("session restore timed out");
            self.arbor.session_restore = None;
            return;
        }
        let Some(toplevel) = window.toplevel() else {
            return;
        };
        let (app_id, title, has_parent) = with_toplevel_role(toplevel, |role| {
            (
                role.app_id.clone(),
                role.title.clone(),
                role.parent.is_some(),
            )
        });
        let Some(app_id) = app_id else { return };
        if has_parent {
            return;
        }
        let pid = crate::utils::get_credentials_for_surface(toplevel.wl_surface()).map(|c| c.pid);
        let Some(saved) = pending.claim(&app_id, title.as_deref(), pid, window) else {
            return;
        };
        // After an in-place restart the window gets its previous id back (IPC ids and
        // foreign-toplevel identifiers stay the same; captures naming it keep working).
        if pending.restart {
            if let Some(id) = saved.window_id {
                let id = crate::window::mapped::MappedId::from_previous(id);
                let layout = &mut self.arbor.layout;
                let mut taken = false;
                layout.with_windows(|m, _, _, _| taken |= m.id() == id);
                if !taken {
                    if let Some((mapped, _)) =
                        layout.find_window_and_output_mut(toplevel.wl_surface())
                    {
                        mapped.restore_id(id);
                    }
                }
            }
        }
        let Some(pending) = &mut self.arbor.session_restore else {
            return;
        };
        let focus = pending.file.focused == Some(saved.slot);
        // A window mapping later would take the focus from the one that had it (after an
        // in-place restart apps come back in any order): give it back.
        let refocus = (!focus)
            .then(|| {
                let slot = pending.file.focused?;
                let (_, w) = pending.claimed.iter().find(|(s, _)| *s == slot)?;
                Some(w.clone())
            })
            .flatten();
        let complete = pending.is_complete();
        self.session_place_window(window, &saved);
        if focus {
            self.arbor.layout.activate_window(window);
        } else if let Some(focused) = refocus {
            self.arbor.layout.activate_window(&focused);
        }
        if complete {
            debug!("session restore complete");
            self.arbor.session_restore = None;
        }
    }

    fn session_place_window(&mut self, window: &Window, saved: &SavedWindow) {
        let layout = &mut self.arbor.layout;

        // Workspace: by name, else output + index (clamped; the last one is the empty one).
        let target = layout
            .workspaces()
            .find(|(_, _, ws)| {
                saved.workspace.name.is_some() && ws.name() == saved.workspace.name.as_ref()
            })
            .and_then(|(mon, idx, _)| mon.map(|mon| (mon.output().clone(), idx)))
            .or_else(|| {
                let mon = layout
                    .monitors()
                    .find(|mon| Some(output_name(mon.output())) == saved.workspace.output)
                    .or_else(|| layout.active_monitor_ref())?;
                let count = layout
                    .workspaces()
                    .filter(|(m, _, _)| m.is_some_and(|m| m.output() == mon.output()))
                    .count();
                Some((
                    mon.output().clone(),
                    saved.workspace.index.min(count.saturating_sub(1)),
                ))
            });
        let current = layout
            .workspaces()
            .find(|(_, _, ws)| ws.has_window(window))
            .and_then(|(mon, idx, _)| mon.map(|mon| (mon.output().clone(), idx)));
        if let (Some((output, idx)), Some((cur_output, cur_idx))) = (target, current) {
            if output != cur_output {
                layout.move_to_output(Some(window), &output, Some(idx), ActivateWindow::No);
            } else if idx != cur_idx {
                layout.move_to_workspace(Some(window), idx, ActivateWindow::No);
            }
        }

        match saved.floating {
            Some(geo) => {
                layout.set_window_floating(Some(window), true);
                layout.set_window_width(Some(window), arbor_ipc::SizeChange::SetFixed(geo.width));
                layout.set_window_height(Some(window), arbor_ipc::SizeChange::SetFixed(geo.height));
                self.session_move_floating(window, geo);
                let restart = self
                    .arbor
                    .session_restore
                    .as_ref()
                    .is_some_and(|p| p.restart);
                if restart {
                    // The shell's bar may come back after this and shrink the working area,
                    // which moves floating windows proportionally: put them back then.
                    let areas = self.arbor.layout.working_areas();
                    let list = self.arbor.restart_floating.get_or_insert_with(|| {
                        (Instant::now() + RESTART_TIMEOUT, Vec::new(), None)
                    });
                    list.1.push((window.clone(), geo));
                    list.2 = Some(areas);
                }
            }
            None => {
                layout.set_window_floating(Some(window), false);
                self.session_apply_trees();
            }
        }

        let layout = &mut self.arbor.layout;
        if saved.fullscreen {
            layout.set_fullscreen(window, true);
        } else if saved.maximized {
            layout.set_maximized(window, true);
        }
        if saved.minimized {
            layout.minimize_window(Some(window));
        }
        self.arbor.queue_redraw_all();
    }

    /// Moves a floating window to a saved position (workspace view coordinates).
    fn session_move_floating(&mut self, window: &Window, geo: SavedGeometry) {
        let layout = &mut self.arbor.layout;
        layout.move_floating_window(
            Some(window),
            PositionChange::SetFixed(geo.x),
            PositionChange::SetFixed(geo.y),
            false,
        );
        // Positions are set relative to the working area but reported relative to the view:
        // correct by the difference once.
        let mut pos = None;
        layout.with_windows(|mapped, _, ws_id, l| {
            if mapped.window == *window {
                pos = make_ipc_window(mapped, ws_id, l)
                    .layout
                    .tile_pos_in_workspace_view;
            }
        });
        if let Some((x, y)) = pos {
            let (dx, dy) = (geo.x - x, geo.y - y);
            if dx.abs() > 0.5 || dy.abs() > 0.5 {
                layout.move_floating_window(
                    Some(window),
                    PositionChange::AdjustFixed(dx),
                    PositionChange::AdjustFixed(dy),
                    false,
                );
            }
        }
    }

    /// A layer surface changed an output's working area: during an in-place restart, put the
    /// floating windows placed so far back at their saved positions.
    pub fn restart_reapply_floating(&mut self) {
        let Some((until, list, areas)) = self.arbor.restart_floating.take() else {
            return;
        };
        if Instant::now() > until {
            return;
        }
        // Only when a working area changed (this runs on every layer surface commit).
        let now_areas = self.arbor.layout.working_areas();
        if areas.as_ref() == Some(&now_areas) {
            self.arbor.restart_floating = Some((until, list, areas));
            return;
        }
        for (window, geo) in &list {
            let mut floating = None;
            self.arbor.layout.with_windows(|mapped, _, ws_id, l| {
                if mapped.window == *window {
                    floating = Some(make_ipc_window(mapped, ws_id, l).is_floating);
                }
            });
            if floating == Some(true) {
                self.session_move_floating(window, *geo);
            }
        }
        self.arbor.restart_floating = Some((until, list, Some(now_areas)));
    }

    /// Rebuilds the saved dock trees with the windows claimed so far.
    fn session_apply_trees(&mut self) {
        let Some(pending) = &self.arbor.session_restore else {
            return;
        };
        let claimed = pending.claimed.clone();
        type Views = Vec<Option<[f64; 3]>>;
        let trees: Vec<(DockShape<Window>, Option<SavedCamera>, Views)> = pending
            .file
            .workspaces
            .iter()
            .filter_map(|ws| Some((ws.tree.as_ref()?, ws.camera.clone(), ws.views.clone())))
            .filter_map(|(tree, camera, views)| {
                let tree = tree.filter_map(&|slot| {
                    claimed
                        .iter()
                        .find(|(s, _)| s == slot)
                        .map(|(_, w)| w.clone())
                })?;
                Some((tree, camera, views))
            })
            .collect();
        for (tree, camera, views) in trees {
            let mut ids = Vec::new();
            tree.ids(&mut ids);
            let Some(first) = ids.first() else { continue };
            self.arbor.layout.apply_dock_shape_for(first, &tree);
            if let Some(camera) = camera {
                let (mode, view) = camera.get();
                self.arbor.layout.restore_camera_for(first, mode, view);
            }
            if !views.is_empty() {
                let mut saved = [None; crate::layout::camera::SAVED_VIEWS];
                for (slot, v) in saved.iter_mut().zip(views) {
                    *slot = v.map(|[x, y, zoom]| {
                        let view = CameraView {
                            offset: smithay::utils::Point::from((x, y)),
                            zoom: if zoom > 0. { zoom } else { 1. },
                        };
                        (view, CameraMode::Free, None)
                    });
                }
                self.arbor.layout.restore_saved_views_for(first, saved);
            }
        }
    }
}

/// How long windows get to come back after an in-place restart.
const RESTART_TIMEOUT: Duration = Duration::from_secs(30);
/// After an in-place restart, apps whose process died (GTK, Electron, ...) are launched again at
/// these times; apps still running reconnect by themselves (Qt with `QT_WAYLAND_RECONNECT=1`).
const RESTART_LAUNCH_CHECKS: [Duration; 2] = [Duration::from_secs(2), Duration::from_secs(8)];
/// The layout is saved this often for the compositor that replaces a crashed one.
const RESTART_SAVE_INTERVAL: Duration = Duration::from_secs(20);

/// Whether a process is running (not gone, not a zombie).
fn pid_alive(pid: i32) -> bool {
    let Ok(stat) = std::fs::read_to_string(format!("/proc/{pid}/stat")) else {
        return false;
    };
    // "pid (comm) S ...": the state follows the last ')'.
    let state = stat
        .rfind(')')
        .and_then(|i| stat[i + 1..].split_whitespace().next());
    !matches!(state, Some("Z") | Some("X") | None)
}

impl State {
    /// Saves the layout for the next compositor of the supervisor (supervisor.rs).
    pub fn restart_save(&self) {
        let Some(path) = crate::supervisor::state_path() else {
            return;
        };
        let mut file = self.session_collect_for(true);
        file.portal_sessions = self.arbor.global_shortcuts.saved_sessions();
        file.kde_shortcuts = Some(self.arbor.global_shortcuts.kde_saved());
        file.zones = Some(self.arbor.layout.zones().clone());
        match store(&path, &file) {
            Ok(()) => trace!("saved restart state ({} windows)", file.windows.len()),
            Err(err) => warn!("error saving restart state to {}: {err:?}", path.display()),
        }
    }

    /// Under the supervisor: after a restart, put back the previous compositor's windows as they
    /// reconnect and relaunch apps that died; save the layout periodically for the next restart.
    pub fn restart_start(&mut self, kind: crate::supervisor::StartKind) {
        // Say why arbor restarted (not at login, a first start): a new build swapped in, or back
        // after a crash. Through the desktop's notification server (hearth's, which outlives
        // the compositor through the supervisor's proxy).
        let (summary, body) = match kind {
            crate::supervisor::StartKind::Reload => (
                "arbor was updated",
                "A new build of the window manager is running. Your windows stayed where they were.",
            ),
            crate::supervisor::StartKind::Crash => (
                "arbor restarted after a crash",
                "The window manager stopped unexpectedly and started again; your windows were put back. Details: journalctl --user -b | grep arbor",
            ),
            crate::supervisor::StartKind::First => ("", ""),
        };
        if !summary.is_empty() {
            crate::utils::spawning::spawn(
                vec![
                    "notify-send".to_owned(),
                    "-a".to_owned(),
                    "arbor".to_owned(),
                    "-i".to_owned(),
                    "preferences-system-windows".to_owned(),
                    summary.to_owned(),
                    body.to_owned(),
                ],
                None,
            );
        }
        if kind.is_restart() {
            match crate::supervisor::state_path().map(|p| (load(&p), p)) {
                Some((Ok(mut file), _)) => {
                    info!(
                        "in-place restart ({kind:?}): putting back {} windows",
                        file.windows.len()
                    );
                    // The clipboard copy the previous compositor held for an app that quit.
                    self.restore_handed_over_selections();
                    seed_background(&file);
                    let portal_sessions = std::mem::take(&mut file.portal_sessions);
                    // Windows get their ids back as they map: new ones come after those.
                    if let Some(max) = file.windows.iter().filter_map(|w| w.window_id).max() {
                        crate::window::mapped::MappedId::reserve(max);
                    }
                    self.arbor
                        .global_shortcuts
                        .restore_sessions(portal_sessions);
                    if let Some(kde) = file.kde_shortcuts.take() {
                        self.arbor.global_shortcuts.kde_restore(kde);
                    }
                    if let Some(zones) = file.zones.take() {
                        self.arbor.layout.set_zones(zones);
                    }
                    self.arbor.session_restore = Some(PendingRestore {
                        file,
                        deadline: Instant::now() + RESTART_TIMEOUT,
                        claimed: Vec::new(),
                        launched: Vec::new(),
                        restart: true,
                    });
                    for delay in RESTART_LAUNCH_CHECKS {
                        let _ = self.arbor.event_loop.insert_source(
                            Timer::from_duration(delay),
                            |_, _, state| {
                                state.restart_launch_dead();
                                TimeoutAction::Drop
                            },
                        );
                    }
                }
                Some((Err(err), path)) => {
                    warn!("no layout to restore from {}: {err:?}", path.display());
                }
                None => (),
            }
        }

        let _ = self.arbor.event_loop.insert_source(
            Timer::from_duration(RESTART_SAVE_INTERVAL),
            |_, _, state| {
                // Not while windows are still coming back: their places would be lost.
                if state.arbor.session_restore.is_none() {
                    state.restart_save();
                }
                TimeoutAction::ToDuration(RESTART_SAVE_INTERVAL)
            },
        );
    }

    /// Launches the apps of the restoring layout whose process is gone and none of whose windows
    /// came back.
    fn restart_launch_dead(&mut self) {
        let Some(pending) = &mut self.arbor.session_restore else {
            return;
        };
        let mut launches = Vec::new();
        for win in &pending.file.windows {
            let group = win.launch_group;
            if win.command.is_empty() || pending.launched.contains(&group) {
                continue;
            }
            let group_back = pending.file.windows.iter().any(|w| {
                w.launch_group == group && pending.claimed.iter().any(|(s, _)| *s == w.slot)
            });
            if group_back || win.pid.is_some_and(pid_alive) {
                continue;
            }
            pending.launched.push(group);
            launches.push((win.app_id.clone(), win.command.clone()));
        }
        for (app_id, command) in launches {
            info!("relaunching {app_id} (it exited with the previous compositor)");
            spawn(command, None);
        }
    }

    fn restore_handed_over_selections(&mut self) {
        use smithay::wayland::selection::data_device::set_data_device_selection;
        use smithay::wayland::selection::primary_selection::set_primary_selection;
        use smithay::wayland::selection::SelectionTarget;
        let dh = self.arbor.display_handle.clone();
        let seat = self.arbor.seat.clone();
        for ty in [SelectionTarget::Clipboard, SelectionTarget::Primary] {
            let Some(data) = crate::clipboard_persist::load_handover(ty) else {
                continue;
            };
            info!("in-place restart: offering the kept {ty:?} selection again");
            match ty {
                SelectionTarget::Clipboard => {
                    set_data_device_selection(&dh, &seat, data.mime_types(), data)
                }
                SelectionTarget::Primary => {
                    set_primary_selection(&dh, &seat, data.mime_types(), data)
                }
            }
        }
    }

    /// `reload-binary`: restarts arbor in place under its supervisor, with `path` or the binary
    /// the session started with.
    pub fn reload_binary(&mut self, path: Option<PathBuf>) {
        match decide_reload_binary(
            crate::supervisor::is_supervised(),
            self.arbor.is_locked(),
            path,
            &mut self.arbor.pending_reload_binary,
        ) {
            ReloadDecision::Unsupervised => {
                warn!(
                    "reload-binary: arbor isn't running under its supervisor \
                     (it starts with `arbor --session` or `arbor --supervise`)"
                );
            }
            ReloadDecision::NotAFile(path) => {
                warn!("reload-binary: {} is not a file", path.display());
            }
            ReloadDecision::Deferred => {
                info!("reload-binary: session is locked; deferring reload until unlock");
            }
            ReloadDecision::Proceed(path) => {
                info!("reloading in place");
                // A moment later, so the reply to an IPC request still goes out.
                let _ = self.arbor.event_loop.insert_source(
                    Timer::from_duration(Duration::from_millis(100)),
                    move |_, _, state| {
                        state.restart_save();
                        crate::utils::xwayland::satellite::stop_for_restart();
                        crate::supervisor::request_reload(path.as_deref());
                        state.arbor.stop_signal.stop();
                        TimeoutAction::Drop
                    },
                );
            }
        }
    }
}

#[derive(Debug, PartialEq, Eq)]
enum ReloadDecision {
    Unsupervised,
    NotAFile(PathBuf),
    Deferred,
    Proceed(Option<PathBuf>),
}

fn decide_reload_binary(
    supervised: bool,
    locked: bool,
    path: Option<PathBuf>,
    pending: &mut Option<Option<PathBuf>>,
) -> ReloadDecision {
    if !supervised {
        return ReloadDecision::Unsupervised;
    }
    if let Some(p) = &path {
        if !p.is_file() {
            return ReloadDecision::NotAFile(path.unwrap());
        }
    }
    if locked {
        *pending = Some(path);
        return ReloadDecision::Deferred;
    }
    *pending = None;
    ReloadDecision::Proceed(path)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn exec_parsing() {
        assert_eq!(parse_exec("dolphin %u"), ["dolphin"]);
        assert_eq!(
            parse_exec(r#"env FOO=1 "/opt/My App/app" --flag %F"#),
            ["env", "FOO=1", "/opt/My App/app", "--flag"]
        );
        assert_eq!(parse_exec("echo 100%%"), ["echo", "100%"]);
        assert_eq!(
            parse_exec(r#"sh -c "echo \"hi\"""#),
            ["sh", "-c", r#"echo "hi""#]
        );
    }

    #[test]
    fn launch_commands_once_per_group() {
        let win = |slot, group, cmd: &str| SavedWindow {
            slot,
            app_id: format!("app{group}"),
            title: None,
            launch_group: group,
            command: vec![cmd.to_owned()],
            desktop_entry: None,
            workspace: SavedWorkspaceRef {
                output: None,
                index: 0,
                name: None,
            },
            floating: None,
            maximized: false,
            fullscreen: false,
            minimized: false,
            pid: None,
            window_id: None,
        };
        let file = SessionFile {
            version: SESSION_VERSION,
            windows: vec![win(0, 1, "a"), win(1, 1, "a"), win(2, 2, "b")],
            workspaces: vec![],
            focused: None,
            portal_sessions: vec![],
            kde_shortcuts: None,
            zones: None,
            background: vec![],
        };
        assert_eq!(file.launch_commands(), [vec!["a"], vec!["b"]]);

        let json = serde_json::to_string(&file).unwrap();
        let back: SessionFile = serde_json::from_str(&json).unwrap();
        assert_eq!(back, file);
    }

    #[test]
    fn old_session_files_load() {
        // Written before pids, cameras and focus were saved.
        let json = r#"{"version":1,"windows":[{"slot":0,"app_id":"a","title":null,
            "launch_group":1,"command":["a"],"desktop_entry":null,
            "workspace":{"output":null,"index":0,"name":null},"floating":null,
            "maximized":false,"fullscreen":false,"minimized":false}],
            "workspaces":[{"workspace":{"output":null,"index":0,"name":null},"tree":null}]}"#;
        let file: SessionFile = serde_json::from_str(json).unwrap();
        assert_eq!(file.windows[0].pid, None);
        assert_eq!(file.focused, None);
        assert_eq!(file.workspaces[0].camera, None);
    }

    #[test]
    fn camera_round_trip() {
        for mode in [
            CameraMode::Follow,
            CameraMode::Framed { depth: 2 },
            CameraMode::ShowAll,
            CameraMode::Free,
        ] {
            let view = CameraView {
                offset: smithay::utils::Point::from((10., -4.5)),
                zoom: 0.5,
            };
            assert_eq!(SavedCamera::new(mode, view).get(), (mode, view));
        }
    }

    #[test]
    fn pid_liveness() {
        assert!(pid_alive(std::process::id() as i32));
        assert!(!pid_alive(i32::MAX));
    }

    #[test]
    fn desktop_entry_lookup() {
        let dir = std::env::temp_dir().join(format!("arbor-session-test-{}", std::process::id()));
        let apps = dir.join("applications");
        std::fs::create_dir_all(&apps).unwrap();
        std::fs::write(
            apps.join("org.kde.dolphin.desktop"),
            "[Desktop Entry]\nName=Dolphin\nExec=dolphin %u\n[Desktop Action new]\nExec=dolphin --new-window\n",
        )
        .unwrap();
        let got = desktop_entry_for("org.kde.dolphin", std::slice::from_ref(&dir));
        assert_eq!(
            got,
            Some(("org.kde.dolphin".to_owned(), vec!["dolphin".to_owned()]))
        );
        assert_eq!(desktop_entry_for("nope", std::slice::from_ref(&dir)), None);
        std::fs::remove_dir_all(dir).unwrap();
    }

    #[test]
    fn reload_binary_deferred_while_locked_and_latest_wins() {
        let dir = std::env::temp_dir().join(format!(
            "arbor-reload-test-{}",
            std::process::id()
        ));
        std::fs::create_dir_all(&dir).unwrap();
        let bin_a = dir.join("arbor-a");
        let bin_b = dir.join("arbor-b");
        let missing = dir.join("does-not-exist");
        std::fs::write(&bin_a, b"a").unwrap();
        std::fs::write(&bin_b, b"b").unwrap();

        let mut pending: Option<Option<PathBuf>> = None;

        // Unsupervised rejects before checking lock or storing pending.
        assert_eq!(
            decide_reload_binary(false, true, Some(bin_a.clone()), &mut pending),
            ReloadDecision::Unsupervised
        );
        assert_eq!(pending, None);

        // Invalid path rejects before checking lock and does not defer.
        assert_eq!(
            decide_reload_binary(true, true, Some(missing.clone()), &mut pending),
            ReloadDecision::NotAFile(missing.clone())
        );
        assert_eq!(pending, None);

        // Valid path while locked is deferred.
        assert_eq!(
            decide_reload_binary(true, true, Some(bin_a.clone()), &mut pending),
            ReloadDecision::Deferred
        );
        assert_eq!(pending, Some(Some(bin_a.clone())));

        // An invalid path while locked does not clobber the already-deferred valid path.
        assert_eq!(
            decide_reload_binary(true, true, Some(missing.clone()), &mut pending),
            ReloadDecision::NotAFile(missing)
        );
        assert_eq!(pending, Some(Some(bin_a)));

        // A second valid reload while locked overwrites the first; latest path wins.
        assert_eq!(
            decide_reload_binary(true, true, Some(bin_b.clone()), &mut pending),
            ReloadDecision::Deferred
        );
        assert_eq!(pending, Some(Some(bin_b.clone())));

        // Taking on unlock yields the latest path and clears pending; running unlocked proceeds.
        let taken = pending.take().unwrap();
        assert_eq!(pending, None);
        assert_eq!(taken, Some(bin_b.clone()));
        assert_eq!(
            decide_reload_binary(true, false, taken, &mut pending),
            ReloadDecision::Proceed(Some(bin_b))
        );

        // Default-path (None) reload while locked is also deferred and taken cleanly.
        assert_eq!(
            decide_reload_binary(true, true, None, &mut pending),
            ReloadDecision::Deferred
        );
        assert_eq!(pending, Some(None));
        let taken_none = pending.take().unwrap();
        assert_eq!(pending, None);
        assert_eq!(
            decide_reload_binary(true, false, taken_none, &mut pending),
            ReloadDecision::Proceed(None)
        );

        std::fs::remove_dir_all(dir).unwrap();
    }
}
