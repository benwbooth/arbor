//! arbor: realtime scheduling for the compositor's main thread (it reads input and draws every
//! frame), as KWin and Mutter do, so a fully loaded CPU can't delay a frame: realtime threads
//! run before every normal one, sched_ext schedulers (scx_bpfland) included.
//!
//! Asked of rtkit (org.freedesktop.RealtimeKit1 on the system bus), at a low priority (2) so
//! PipeWire's audio threads, which rtkit makes realtime at up to 20, still come first. rtkit sets
//! SCHED_RR | SCHED_RESET_ON_FORK, so threads and processes arbor starts are normal again.
//!
//! Safety net: RLIMIT_RTTIME. rtkit only grants realtime when the hard limit is at most its
//! RTTimeUSecMax (200 ms of CPU without blocking). The soft limit (150 ms) sends SIGXCPU first,
//! and the handler drops the thread back to normal scheduling instead of the default (the
//! process ends), so a long stretch of work (a big relayout, a stuck loop) costs realtime, not
//! the session.
//!
//! OFF BY DEFAULT since 2026-12-07: opt in with ARBOR_REALTIME=1 (never on the headless backend).
//! The safety net doesn't hold when the stretch is inside the kernel: the soft and hard limits
//! are only checked on the way back to user space, so a long ioctl (amdgpu re-training the
//! DisplayPort link when the monitor wakes, a slow atomic commit) comes back past both at once
//! and the kernel SIGKILLs arbor before the SIGXCPU handler runs. Four kills on Dec 7, the last
//! two in a row on monitor wake, black screen, reboot. rtkit caps the hard limit at 200 ms, so
//! it can't simply be raised.

use std::sync::atomic::{AtomicBool, AtomicI32, Ordering};

const PRIORITY: u32 = 2;
const RTTIME_SOFT_US: libc::rlim_t = 150_000;
const RTTIME_HARD_US: libc::rlim_t = 200_000;

static MAIN_TID: AtomicI32 = AtomicI32::new(0);
static DEMOTED: AtomicBool = AtomicBool::new(false);

extern "C" fn on_sigxcpu(_: libc::c_int) {
    // Async-signal-safe: a syscall and atomics only.
    let tid = MAIN_TID.load(Ordering::Relaxed);
    if tid > 0 {
        let param = libc::sched_param { sched_priority: 0 };
        unsafe {
            libc::sched_setscheduler(tid, libc::SCHED_OTHER, &param);
        }
    }
    DEMOTED.store(true, Ordering::Relaxed);
}

/// Whether the SIGXCPU safety net dropped the main thread back to normal scheduling.
pub fn demoted() -> bool {
    DEMOTED.load(Ordering::Relaxed)
}

/// Asks rtkit to make the calling thread (call it on the main thread) realtime. The D-Bus call
/// runs on its own thread; failures are logged and leave normal scheduling.
pub fn make_main_thread_realtime() {
    if !std::env::var_os("ARBOR_REALTIME").is_some_and(|v| v != "0")
        || std::env::var("ARBOR_BACKEND").is_ok_and(|b| b == "headless")
    {
        return;
    }
    let tid = unsafe { libc::syscall(libc::SYS_gettid) } as i32;
    MAIN_TID.store(tid, Ordering::Relaxed);

    unsafe {
        let mut action: libc::sigaction = std::mem::zeroed();
        action.sa_sigaction = on_sigxcpu as *const () as usize;
        libc::sigemptyset(&mut action.sa_mask);
        if libc::sigaction(libc::SIGXCPU, &action, std::ptr::null_mut()) != 0 {
            warn!("realtime: can't handle SIGXCPU, staying at normal scheduling");
            return;
        }
        let limit = libc::rlimit {
            rlim_cur: RTTIME_SOFT_US,
            rlim_max: RTTIME_HARD_US,
        };
        if libc::setrlimit(libc::RLIMIT_RTTIME, &limit) != 0 {
            warn!("realtime: can't set RLIMIT_RTTIME, staying at normal scheduling");
            return;
        }
    }

    #[cfg(feature = "dbus")]
    {
        let res = std::thread::Builder::new()
            .name("rtkit".into())
            .spawn(move || {
                let res = zbus::blocking::Connection::system().and_then(|conn| {
                    conn.call_method(
                        Some("org.freedesktop.RealtimeKit1"),
                        "/org/freedesktop/RealtimeKit1",
                        Some("org.freedesktop.RealtimeKit1"),
                        "MakeThreadRealtime",
                        &(tid as u64, PRIORITY),
                    )
                    .map(|_| ())
                });
                match res {
                    Ok(()) => info!("realtime: main thread {tid} is SCHED_RR priority {PRIORITY} (rtkit)"),
                    Err(err) => warn!("realtime: rtkit refused, staying at normal scheduling: {err}"),
                }
            });
        if let Err(err) = res {
            warn!("realtime: can't start the rtkit thread: {err}");
        }
    }
}
