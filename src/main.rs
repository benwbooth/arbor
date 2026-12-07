#[macro_use]
extern crate tracing;

use std::fs::File;
use std::io::{self, Write};
use std::os::fd::FromRawFd;
use std::path::PathBuf;
use std::sync::atomic::Ordering;
use std::{env, mem};

use arbor::arbor::State;
use arbor::cli::{Cli, CompletionShell, Sub};
#[cfg(feature = "dbus")]
use arbor::dbus;
use arbor::ipc::client::handle_msg;
use arbor::utils::spawning::{
    spawn, spawn_sh, store_and_increase_nofile_rlimit, CHILD_DISPLAY, CHILD_ENV,
    REMOVE_ENV_RUST_BACKTRACE, REMOVE_ENV_RUST_LIB_BACKTRACE,
};
use arbor::utils::{cause_panic, version, watcher, xwayland, IS_SYSTEMD_SERVICE};
use arbor_config::{Config, ConfigPath};
use arbor_ipc::socket::{COMPAT_SOCKET_PATH_ENV, SOCKET_PATH_ENV};
use calloop::EventLoop;
use clap::{CommandFactory, Parser};
use clap_complete::Shell;
use clap_complete_nushell::Nushell;
use directories::ProjectDirs;
use sd_notify::NotifyState;
use smithay::reexports::wayland_server::Display;
use tracing_subscriber::EnvFilter;

// The `arbor` library crate holds most of the code; this is the binary.
const DEFAULT_LOG_FILTER: &str = "arbor=debug,smithay::backend::renderer::gles=error";

#[cfg(feature = "profile-with-tracy-allocations")]
#[global_allocator]
static GLOBAL: tracy_client::ProfiledAllocator<std::alloc::System> =
    tracy_client::ProfiledAllocator::new(std::alloc::System, 100);

fn main() -> Result<(), Box<dyn std::error::Error>> {
    // Set backtrace defaults if not set.
    if env::var_os("RUST_BACKTRACE").is_none() {
        env::set_var("RUST_BACKTRACE", "1");
        REMOVE_ENV_RUST_BACKTRACE.store(true, Ordering::Relaxed);
    }
    if env::var_os("RUST_LIB_BACKTRACE").is_none() {
        env::set_var("RUST_LIB_BACKTRACE", "0");
        REMOVE_ENV_RUST_LIB_BACKTRACE.store(true, Ordering::Relaxed);
    }

    let directives = env::var("RUST_LOG").unwrap_or_else(|_| DEFAULT_LOG_FILTER.to_owned());
    let env_filter = EnvFilter::builder().parse_lossy(directives);
    tracing_subscriber::fmt()
        .compact()
        .with_writer(io::stderr)
        .with_env_filter(env_filter)
        .with_ansi_sanitization(false)
        .init();

    if env::var_os("NOTIFY_SOCKET").is_some() {
        IS_SYSTEMD_SERVICE.store(true, Ordering::Relaxed);

        #[cfg(not(feature = "systemd"))]
        warn!(
            "running as a systemd service, but systemd support is compiled out. \
             Are you sure you did not forget to set `--features systemd`?"
        );
    }

    let cli = Cli::parse();

    if cli.session {
        // If we're starting as a session, assume that the intention is to start on a TTY unless
        // this is a WSL environment. Remove DISPLAY, WAYLAND_DISPLAY or WAYLAND_SOCKET from our
        // environment if they are set, since they will cause the winit backend to be selected
        // instead.
        if env::var_os("WSL_DISTRO_NAME").is_none() {
            if env::var_os("DISPLAY").is_some() {
                warn!("running as a session but DISPLAY is set, removing it");
                env::remove_var("DISPLAY");
            }
            if env::var_os("WAYLAND_DISPLAY").is_some() {
                warn!("running as a session but WAYLAND_DISPLAY is set, removing it");
                env::remove_var("WAYLAND_DISPLAY");
            }
            if env::var_os("WAYLAND_SOCKET").is_some() {
                warn!("running as a session but WAYLAND_SOCKET is set, removing it");
                env::remove_var("WAYLAND_SOCKET");
            }
        }

        // Set the current desktop. "arbor" comes first, so xdg-desktop-portal uses
        // arbor-portals.conf and autostart entries can opt out with NotShowIn=arbor; "KDE" second,
        // because some apps only enable features for desktops they know (Zoom's Wayland screen
        // sharing looks for "KDE", "GNOME", "Hyprland", ... in this variable). See ARBOR.md.
        env::set_var("XDG_CURRENT_DESKTOP", arbor::utils::XDG_CURRENT_DESKTOP);
        // Ensure the session type is set to Wayland for xdg-autostart and Qt apps.
        env::set_var("XDG_SESSION_TYPE", "wayland");
    }

    // Started by the supervisor? (supervisor.rs)
    arbor::supervisor::take_from_env();
    let start_kind = arbor::supervisor::start_kind();

    if cli.subcommand.is_none()
        && (cli.session || cli.supervise)
        && !arbor::supervisor::is_supervised()
        && env::var_os("ARBOR_NO_SUPERVISOR").is_none_or(|x| x != "1")
    {
        // Become the supervisor; the compositor runs as our child, with the same arguments.
        let satellite = match config_path(cli.config.clone()).load().config {
            Ok(config) => {
                (!config.xwayland_satellite.off).then(|| config.xwayland_satellite.path.clone())
            }
            Err(_) => Some(arbor_config::XwaylandSatellite::default().path),
        };
        let args = env::args_os().skip(1).collect();
        // The supervisor's Wayland proxy keeps a duplicate of every fd apps send (to replay
        // them across swaps): at the default soft limit of 1024 it ran out after a day and
        // dropped hearth's connection every few seconds (`dup: Too many open files`,
        // 2026-11-27). The compositor child gets the original limit back (pre_exec), so it
        // records the right one to restore for apps.
        store_and_increase_nofile_rlimit();
        let code = arbor::supervisor::run(args, satellite)?;
        std::process::exit(code);
    }

    // Handle subcommands.
    if let Some(subcommand) = cli.subcommand {
        match subcommand {
            Sub::Validate { config } => {
                tracy_client::Client::start();

                config_path(config).load().config?;
                info!("config is valid");
                return Ok(());
            }
            Sub::Msg { msg, json } => {
                handle_msg(msg, json)?;
                return Ok(());
            }
            Sub::Panic => cause_panic(),
            Sub::Completions { shell } => {
                match shell {
                    CompletionShell::Nushell => {
                        clap_complete::generate(
                            Nushell,
                            &mut Cli::command(),
                            "arbor",
                            &mut io::stdout(),
                        );
                    }
                    other => {
                        let generator = Shell::try_from(other).unwrap();
                        clap_complete::generate(
                            generator,
                            &mut Cli::command(),
                            "arbor",
                            &mut io::stdout(),
                        );
                    }
                }
                return Ok(());
            }
        }
    }

    // Needs to be done before starting Tracy, so that it applies to Tracy's threads.
    arbor::utils::signals::block_early().unwrap();

    // Avoid starting Tracy for the `arbor msg` code path since starting/stopping Tracy is a bit
    // slow.
    tracy_client::Client::start();

    info!("starting version {}", &version());

    // Load the config.
    let config_path = config_path(cli.config);
    env::remove_var("ARBOR_CONFIG");
    let (config_created_at, config_load_result) = config_path.load_or_create();
    let config_errored = config_load_result.config.is_err();
    let mut config = config_load_result.config.unwrap_or_else(|err| {
        warn!("{err:?}");
        Config::load_default()
    });
    let config_includes = config_load_result.includes;

    let spawn_at_startup = mem::take(&mut config.spawn_at_startup);
    let spawn_sh_at_startup = mem::take(&mut config.spawn_sh_at_startup);
    *CHILD_ENV.write().unwrap() = mem::take(&mut config.environment);

    store_and_increase_nofile_rlimit();

    // Create the main event loop.
    let mut event_loop = EventLoop::<State>::try_new().unwrap();

    // Handle Ctrl+C and other signals.
    arbor::utils::signals::listen(&event_loop.handle());

    // Create the compositor.
    let display = Display::new().unwrap();

    // Increase the buffer size so that it's harder to crash a frozen client with a 1000 Hz mouse.
    set_default_max_buffer_size(&display, 1024 * 1024);

    let mut state = State::new(
        config,
        event_loop.handle(),
        event_loop.get_signal(),
        display,
        false,
        true,
        cli.session,
    )
    .unwrap();

    // Set WAYLAND_DISPLAY for children.
    let socket_name = state.arbor.socket_name.as_deref().unwrap();
    env::set_var("WAYLAND_DISPLAY", socket_name);
    info!(
        "listening on Wayland socket: {}",
        socket_name.to_string_lossy()
    );

    // Set ARBOR_SOCKET for children, and NIRI_SOCKET to the same path for tools written for niri.
    if let Some(ipc) = &state.arbor.ipc_server {
        let socket_path = ipc.socket_path.as_deref().unwrap();
        env::set_var(SOCKET_PATH_ENV, socket_path);
        env::set_var(COMPAT_SOCKET_PATH_ENV, socket_path);
        info!("IPC listening on: {}", socket_path.to_string_lossy());
    }

    // Setup xwayland-satellite integration.
    xwayland::satellite::setup(&mut state);
    if let Some(satellite) = &state.arbor.satellite {
        let name = satellite.display_name();
        *CHILD_DISPLAY.write().unwrap() = Some(name.to_owned());
        env::set_var("DISPLAY", name);
        info!("listening on X11 socket: {name}");
    } else if let Some(name) = arbor::supervisor::x11_by_supervisor() {
        // The supervisor runs xwayland-satellite (it outlives this compositor).
        *CHILD_DISPLAY.write().unwrap() = Some(name.clone());
        env::set_var("DISPLAY", &name);
        info!("X11 display {name} (xwayland-satellite run by the supervisor)");
    } else {
        // Avoid spawning children in the host X11.
        env::remove_var("DISPLAY");
    }

    if cli.session
        && arbor::supervisor::is_supervised()
        && env::var_os("QT_WAYLAND_RECONNECT").is_none()
    {
        // arbor can restart in place (supervisor.rs): Qt apps reconnect instead of exiting.
        env::set_var("QT_WAYLAND_RECONNECT", "1");
    }
    if arbor::supervisor::is_proxied() {
        // Apps' Wayland connections outlive this compositor (wl_proxy): shells that watch
        // arbor's IPC (hearth) reconnect to it instead of starting over.
        env::set_var("ARBOR_WAYLAND_PROXY", "1");
    }

    if cli.session {
        // We're starting as a session. Import our variables. After an in-place restart they are
        // the same, but import them again: anything run since (a nested compositor's client
        // calling `systemctl --user import-environment`) may have overwritten the user manager's
        // WAYLAND_DISPLAY, and services started from it (portals) then can't open a display.
        // Services are already running then, so don't hold up the restart for it.
        if start_kind.is_restart() {
            std::thread::spawn(import_environment);
        } else {
            import_environment();
        }

        // Inhibit power key handling so we can suspend on it.
        #[cfg(feature = "dbus")]
        if !state.arbor.config.borrow().input.disable_power_key_handling {
            if let Err(err) = state.arbor.inhibit_power_key() {
                warn!("error inhibiting power key: {err:?}");
            }
        }
    }

    #[cfg(feature = "dbus")]
    dbus::DBusServers::start(&mut state, cli.session);

    #[cfg(feature = "dbus")]
    if cli.session {
        state.arbor.a11y.start();
    }

    if arbor::supervisor::is_supervised() {
        // The supervisor tells systemd (only it may, as the service's main process).
        arbor::supervisor::notify_ready();
    } else if env::var_os("ARBOR_DISABLE_SYSTEM_MANAGER_NOTIFY").is_none_or(|x| x != "1") {
        // Notify systemd we're ready.
        if let Err(err) = sd_notify::notify(&[NotifyState::Ready]) {
            warn!("error notifying systemd: {err:?}");
        };

        // Send ready notification to the NOTIFY_FD file descriptor.
        if let Err(err) = notify_fd() {
            warn!("error notifying fd: {err:?}");
        }
    }

    watcher::setup(&mut state, &config_path, config_includes);

    // Spawn commands from cli and auto-start; not again after an in-place restart, where they
    // are still running.
    if !start_kind.is_restart() {
        spawn(cli.command, None);

        for elem in spawn_at_startup {
            spawn(elem.command, None);
        }
        for elem in spawn_sh_at_startup {
            spawn_sh(elem.command, None);
        }
    }

    // Show the config error notification right away if needed.
    if config_errored {
        state.arbor.config_error_notification.show();
        state.ipc_config_loaded(true);
    } else if let Some(path) = config_created_at {
        state.arbor.config_error_notification.show_created(path);
    }

    if cli.session {
        // After an in-place restart the apps are still running: no relaunch of the saved session.
        state.session_start(!start_kind.is_restart());
    }
    if arbor::supervisor::is_supervised() {
        // Put back the windows of the previous compositor (reload, crash) as they reconnect, and
        // keep a copy of the layout for the next one in case this one crashes.
        state.restart_start(start_kind);
    }

    // arbor: realtime scheduling for this (the main) thread, via rtkit (utils/realtime.rs).
    if cli.session {
        arbor::utils::realtime::make_main_thread_realtime();
    }

    // Run the compositor.
    event_loop
        .run(None, &mut state, |state| state.refresh_and_flush_clients())
        .unwrap();

    // Remember where every window is (window_memory.rs).
    state.window_memory_record_all();
    state.arbor.window_memory.flush();

    // Save the running apps for the next start (session-restore).
    if cli.session {
        state.session_autosave();
    }

    if arbor::supervisor::reload_requested() {
        // The supervisor starts the new binary on the same sockets. Exiting right away (no
        // destructors) keeps the gap short.
        info!("exiting for an in-place reload");
        std::process::exit(arbor::supervisor::RELOAD_EXIT_CODE);
    }

    Ok(())
}

fn import_environment() {
    let variables = [
        "WAYLAND_DISPLAY",
        "DISPLAY",
        "XDG_CURRENT_DESKTOP",
        "XDG_SESSION_TYPE",
        "QT_WAYLAND_RECONNECT",
        "ARBOR_WAYLAND_PROXY",
        SOCKET_PATH_ENV,
        COMPAT_SOCKET_PATH_ENV,
    ]
    .join(" ");

    // Over D-Bus, in process: systemd's user manager (SetEnvironment, what
    // `systemctl --user import-environment` does) and the bus's activation
    // environment (`dbus-update-activation-environment`). Unset names are
    // skipped, as there. Waited for: services must not start without them.
    let vars: Vec<(String, String)> = variables
        .split(' ')
        .filter_map(|n| env::var(n).ok().map(|v| (n.to_owned(), v)))
        .collect();
    #[cfg(feature = "dbus")]
    {
        let conn = match zbus::blocking::Connection::session() {
            Ok(c) => c,
            Err(err) => {
                warn!("error connecting to the session bus to import the environment: {err:?}");
                return;
            }
        };
        if cfg!(feature = "systemd") {
            let assigns: Vec<String> = vars.iter().map(|(k, v)| format!("{k}={v}")).collect();
            if let Err(err) = conn.call_method(
                Some("org.freedesktop.systemd1"),
                "/org/freedesktop/systemd1",
                Some("org.freedesktop.systemd1.Manager"),
                "SetEnvironment",
                &(assigns,),
            ) {
                warn!("error importing the environment into systemd: {err:?}");
            }
        }
        let map: std::collections::HashMap<&str, &str> =
            vars.iter().map(|(k, v)| (k.as_str(), v.as_str())).collect();
        if let Err(err) = conn.call_method(
            Some("org.freedesktop.DBus"),
            "/org/freedesktop/DBus",
            Some("org.freedesktop.DBus"),
            "UpdateActivationEnvironment",
            &(map,),
        ) {
            warn!("error updating the D-Bus activation environment: {err:?}");
        }
    }
    #[cfg(not(feature = "dbus"))]
    let _ = vars;
}

fn env_config_path() -> Option<PathBuf> {
    env::var_os("ARBOR_CONFIG")
        .filter(|x| !x.is_empty())
        .map(PathBuf::from)
}

fn default_config_path() -> Option<PathBuf> {
    let Some(dirs) = ProjectDirs::from("", "", "arbor") else {
        warn!("error retrieving home directory");
        return None;
    };

    let mut path = dirs.config_dir().to_owned();
    path.push("config.kdl");
    Some(path)
}

fn system_config_path() -> PathBuf {
    PathBuf::from("/etc/arbor/config.kdl")
}

fn config_path(cli_path: Option<PathBuf>) -> ConfigPath {
    if let Some(explicit) = cli_path.or_else(env_config_path) {
        return ConfigPath::Explicit(explicit);
    }

    let system_path = system_config_path();

    if let Some(user_path) = default_config_path() {
        ConfigPath::Regular {
            user_path,
            system_path,
        }
    } else {
        // Couldn't find the home directory, or whatever.
        ConfigPath::Explicit(system_path)
    }
}

fn notify_fd() -> anyhow::Result<()> {
    let fd = match env::var("NOTIFY_FD") {
        Ok(notify_fd) => notify_fd.parse()?,
        Err(env::VarError::NotPresent) => return Ok(()),
        Err(err) => return Err(err.into()),
    };
    env::remove_var("NOTIFY_FD");
    let mut notif = unsafe { File::from_raw_fd(fd) };
    notif.write_all(b"READY=1\n")?;
    Ok(())
}

// The wayland-server crate has set_default_max_buffer_size() under a libwayland_1_23 feature, but
// this hard-requires libwayland-server >= 1.23 which is not present on e.g. Ubuntu 24.04. Since
// calling this is an optional enhancement, do it optionally at runtime.
fn set_default_max_buffer_size(display: &Display<State>, size: usize) {
    use std::ffi::c_void;

    unsafe {
        // RTLD_NOLOAD ensures we only get a handle to the libwayland-server that wayland-rs has
        // already loaded into this process, rather than potentially pulling in a different copy.
        let lib = libc::dlopen(
            c"libwayland-server.so.0".as_ptr(),
            libc::RTLD_LAZY | libc::RTLD_NOLOAD,
        );
        if lib.is_null() {
            // It's not really expected that this can happen, maybe if some distro changes the
            // library name?
            warn!("cannot set default max buffer size: libwayland-server.so.0 is not loaded");
            return;
        }

        let sym = libc::dlsym(lib, c"wl_display_set_default_max_buffer_size".as_ptr());
        if sym.is_null() {
            // Expected on libwayland-server < 1.23.
            trace!("wl_display_set_default_max_buffer_size is missing; skipping");
        } else {
            let func: unsafe extern "C" fn(*mut c_void, libc::size_t) = std::mem::transmute(sym);
            let display_ptr = display.handle().backend_handle().display_ptr();
            func(display_ptr.cast(), size);
        }

        libc::dlclose(lib);
    }
}
