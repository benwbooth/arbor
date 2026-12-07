//! arbor: realtime scheduling for the compositor's main thread (it reads input and draws every
//! frame), as KWin does, so a fully loaded CPU can't delay a frame: realtime threads run before
//! every normal one, sched_ext schedulers (scx_bpfland) included.
//!
//! SCHED_RR | SCHED_RESET_ON_FORK at a low priority (2), set by arbor itself: PipeWire's audio
//! threads (up to 20) still come first, and threads and processes arbor starts are normal again.
//! It needs RLIMIT_RTPRIO >= 2 (NixOS: LimitRTPRIO on user@.service); without it arbor stays at
//! normal scheduling and says so.
//!
//! Not through rtkit (2026-12-07): rtkit only grants realtime with a hard RLIMIT_RTTIME of at
//! most 200 ms, and the kernel SIGKILLs the process at the hard limit. The limits are only
//! checked on the way back to user space, so a long stretch inside the kernel (amdgpu
//! re-training the DisplayPort link when the monitor woke, a slow atomic commit) came back past
//! both at once and arbor was killed before it could react: four kills on Dec 7, the last two in
//! a row on monitor wake, black screen, reboot.
//!
//! So: soft limit 150 ms, no hard limit. Past the soft limit the kernel sends SIGXCPU and the
//! handler drops the main thread to normal scheduling; the process is never killed. A watcher
//! thread puts realtime back after a quiet spell (5 s, doubling for repeats up to a minute), so
//! one slow monitor wake doesn't cost realtime for the rest of the session.
//!
//! Off with ARBOR_NO_REALTIME=1, and never on the headless backend (test rigs).

use std::sync::atomic::{AtomicBool, AtomicI32, Ordering};
use std::time::{Duration, Instant};

const PRIORITY: i32 = 2;
const RTTIME_SOFT_US: libc::rlim_t = 150_000;

static MAIN_TID: AtomicI32 = AtomicI32::new(0);
static DEMOTED: AtomicBool = AtomicBool::new(false);

extern "C" fn on_sigxcpu(_: libc::c_int) {
    // Async-signal-safe: a syscall and atomics only.
    let tid = MAIN_TID.load(Ordering::Relaxed);
    if tid > 0 {
        let param = libc::sched_param { sched_priority: 0 };
        unsafe {
            libc::sched_setscheduler(tid, libc::SCHED_OTHER | libc::SCHED_RESET_ON_FORK, &param);
        }
    }
    DEMOTED.store(true, Ordering::Relaxed);
}

/// Whether the SIGXCPU safety net has the main thread at normal scheduling right now.
pub fn demoted() -> bool {
    DEMOTED.load(Ordering::Relaxed)
}

/// Sets the soft RLIMIT_RTTIME back to 150 ms (the kernel raises it by a second at every
/// SIGXCPU) with no hard limit, then makes `tid` SCHED_RR.
fn promote(tid: i32) -> std::io::Result<()> {
    unsafe {
        let limit = libc::rlimit {
            rlim_cur: RTTIME_SOFT_US,
            rlim_max: libc::RLIM_INFINITY,
        };
        if libc::setrlimit(libc::RLIMIT_RTTIME, &limit) != 0 {
            return Err(std::io::Error::last_os_error());
        }
        let param = libc::sched_param { sched_priority: PRIORITY };
        if libc::sched_setscheduler(tid, libc::SCHED_RR | libc::SCHED_RESET_ON_FORK, &param) != 0 {
            return Err(std::io::Error::last_os_error());
        }
    }
    Ok(())
}

/// Makes the calling thread (call it on the main thread) realtime, and starts the watcher that
/// restores it after the safety net drops it. Failures are logged and leave normal scheduling.
pub fn make_main_thread_realtime() {
    if std::env::var_os("ARBOR_NO_REALTIME").is_some_and(|v| v != "0")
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
    }

    if let Err(err) = promote(tid) {
        warn!(
            "realtime: staying at normal scheduling ({err}); it needs RLIMIT_RTPRIO >= {PRIORITY} \
             (LimitRTPRIO on user@.service)"
        );
        return;
    }
    info!("realtime: main thread {tid} is SCHED_RR priority {PRIORITY}, soft RLIMIT_RTTIME 150 ms");

    let res = std::thread::Builder::new()
        .name("realtime-watch".into())
        .spawn(move || watch(tid));
    if let Err(err) = res {
        warn!("realtime: can't start the watcher, a demotion will last until restart: {err}");
    }
}

/// Puts realtime back after the SIGXCPU handler dropped it: after 5 s, doubling (up to a minute)
/// when it happens again within a minute of coming back.
fn watch(tid: i32) {
    let mut wait = Duration::from_secs(5);
    let mut back_at: Option<Instant> = None;
    loop {
        std::thread::sleep(Duration::from_secs(1));
        if !DEMOTED.load(Ordering::Relaxed) {
            continue;
        }
        if back_at.is_some_and(|t| t.elapsed() < Duration::from_secs(60)) {
            wait = (wait * 2).min(Duration::from_secs(60));
        } else {
            wait = Duration::from_secs(5);
        }
        warn!(
            "realtime: main thread ran 150 ms without a break, at normal scheduling for {} s",
            wait.as_secs()
        );
        std::thread::sleep(wait);
        // Cleared first: a SIGXCPU right after promote() must leave it set.
        DEMOTED.store(false, Ordering::Relaxed);
        match promote(tid) {
            Ok(()) => {
                back_at = Some(Instant::now());
                info!("realtime: main thread back to SCHED_RR");
            }
            Err(err) => {
                DEMOTED.store(true, Ordering::Relaxed);
                warn!("realtime: can't go back to realtime, staying at normal scheduling: {err}");
                return;
            }
        }
    }
}
