// Watches two locations that only administrators can read, and reports the
// changes to Startup Change Monitor. It exits when the mod stops.
#![windows_subsystem = "windows"]
#[cfg(not(target_arch = "x86_64"))]
compile_error!("Use a native x64 build for the two 64-bit system locations.");

mod channel;
mod registry;
mod tasks;

use channel::{Frame, Monitor};
use registry::Registry;
use std::{process::ExitCode, ptr::null_mut};
use tasks::Tasks;
use windows_sys::Win32::{Foundation::*, Security::*, System::Threading::*};

const IFEO: u32 = 1;
const TASKS: u32 = 2;
const TASK_PARENT: u32 = 4; // Internal wait slot only, never sent in a mask.

struct Handle(HANDLE);
impl Handle {
    fn new(raw: HANDLE) -> Option<Self> {
        if raw.is_null() || raw == INVALID_HANDLE_VALUE {
            None
        } else {
            Some(Self(raw))
        }
    }
}
impl Drop for Handle {
    fn drop(&mut self) {
        unsafe {
            CloseHandle(self.0);
        }
    }
}

fn elevated() -> bool {
    let mut token = null_mut();
    unsafe {
        if OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &mut token) == 0 {
            return false;
        }
        let Some(token) = Handle::new(token) else {
            return false;
        };
        let mut state = TOKEN_ELEVATION { TokenIsElevated: 0 };
        let mut size = 0;
        GetTokenInformation(
            token.0,
            TokenElevation,
            std::ptr::from_mut(&mut state).cast(),
            size_of::<TOKEN_ELEVATION>() as u32,
            &mut size,
        ) != 0
            && state.TokenIsElevated != 0
    }
}

// Each source arms its notification before taking its first baseline and
// before each new read. A failed read never becomes a partial snapshot.
trait Source: Sized {
    type State: Default;
    fn handle(&self) -> HANDLE;
    fn first(&self) -> Result<Self::State, ()> {
        self.refresh()
    }
    fn refresh(&self) -> Result<Self::State, ()>;
    fn gone(&self) -> bool;
    fn diff(
        old: &Self::State,
        now: &Self::State,
        report: impl FnMut(u32, &str) -> Result<(), ()>,
    ) -> Result<(), ()>;
}

struct Watch<S: Source> {
    source: S,
    prior: S::State,
}
impl<S: Source> Watch<S> {
    fn start(source: S) -> Option<Self> {
        let prior = source.first().ok()?;
        Some(Self { source, prior })
    }
    fn process(
        slot: &mut Option<Self>,
        kind: u32,
        mask: &mut u32,
        mut send: impl FnMut(Frame) -> Result<(), ()>,
    ) -> Result<(), ()> {
        let watch = slot.as_mut().ok_or(())?;
        let report = |action, name: &str| send(Frame::make(*mask, kind, action, name)?);
        match watch.source.refresh() {
            Ok(now) => {
                S::diff(&watch.prior, &now, report)?;
                watch.prior = now;
            }
            Err(()) => Self::retire(slot, kind, mask, send)?,
        }
        Ok(())
    }
    fn retire(
        slot: &mut Option<Self>,
        kind: u32,
        mask: &mut u32,
        mut send: impl FnMut(Frame) -> Result<(), ()>,
    ) -> Result<(), ()> {
        let watch = slot.take().ok_or(())?;
        if watch.source.gone() {
            S::diff(&watch.prior, &Default::default(), |action, name| {
                send(Frame::make(*mask, kind, action, name)?)
            })?;
        }
        *mask &= !kind;
        send(Frame::status(*mask))
    }
}

fn monitor(peer: Monitor) -> Result<(), ()> {
    let mut reg = Registry::open().and_then(Watch::start);
    let mut dir = Tasks::open().and_then(Watch::start);
    let mut mask = ((reg.is_some() as u32) * IFEO) | ((dir.is_some() as u32) * TASKS);
    peer.send(Frame::status(mask))?;
    while mask != 0 {
        let mut handles = [
            peer.stop.0,
            peer.process.0,
            null_mut(),
            null_mut(),
            null_mut(),
        ];
        let mut kinds = [0u32; 5];
        let mut count = 2;
        if let Some(w) = &reg {
            handles[count] = w.source.handle();
            kinds[count] = IFEO;
            count += 1;
        }
        if let Some(w) = &dir {
            handles[count] = w.source.parent_handle();
            kinds[count] = TASK_PARENT;
            count += 1;
            handles[count] = w.source.handle();
            kinds[count] = TASKS;
            count += 1;
        }
        let event = unsafe { WaitForMultipleObjects(count as u32, handles.as_ptr(), 0, INFINITE) };
        if event >= count as u32 {
            return Err(());
        }
        match kinds[event as usize] {
            0 => return Ok(()),
            IFEO => Watch::process(&mut reg, IFEO, &mut mask, |f| peer.send(f))?,
            TASKS => Watch::process(&mut dir, TASKS, &mut mask, |f| peer.send(f))?,
            TASK_PARENT => {
                if !dir.as_ref().ok_or(())?.source.parent_still_valid() {
                    Watch::retire(&mut dir, TASKS, &mut mask, |f| peer.send(f))?;
                }
            }
            _ => return Err(()),
        }
    }
    Err(())
}

fn main() -> ExitCode {
    if std::env::args_os().len() != 1 || !elevated() {
        return ExitCode::from(2);
    }
    let Some(peer) = Monitor::connect() else {
        return ExitCode::from(3);
    };
    if monitor(peer).is_ok() {
        ExitCode::SUCCESS
    } else {
        ExitCode::FAILURE
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    struct Fake {
        bad_first: bool,
        missing: bool,
    }
    impl Source for Fake {
        type State = u8;
        fn handle(&self) -> HANDLE {
            unreachable!()
        }
        fn first(&self) -> Result<u8, ()> {
            if self.bad_first { Err(()) } else { Ok(1) }
        }
        fn refresh(&self) -> Result<u8, ()> {
            Err(())
        }
        fn gone(&self) -> bool {
            self.missing
        }
        fn diff(
            old: &u8,
            now: &u8,
            mut report: impl FnMut(u32, &str) -> Result<(), ()>,
        ) -> Result<(), ()> {
            if old != now {
                report(2, "")?
            }
            Ok(())
        }
    }
    #[test]
    fn startup_and_loss_of_access_are_not_removals() {
        assert!(
            Watch::start(Fake {
                bad_first: true,
                missing: false
            })
            .is_none()
        );
        for missing in [false, true] {
            let mut watch = Watch::start(Fake {
                bad_first: false,
                missing,
            });
            let mut mask = 3;
            let mut frames = Vec::new();
            Watch::process(&mut watch, IFEO, &mut mask, |f| {
                frames.push(f);
                Ok(())
            })
            .unwrap();
            assert_eq!(mask, TASKS);
            assert!(watch.is_none());
            assert_eq!(frames.len(), if missing { 2 } else { 1 });
        }
    }
    #[test]
    fn channel_loss_aborts_diff() {
        let mut watch = Watch::start(Fake {
            bad_first: false,
            missing: true,
        });
        let mut mask = 3;
        let mut sent = 0;
        assert!(
            Watch::process(&mut watch, IFEO, &mut mask, |_| {
                sent += 1;
                Err(())
            })
            .is_err()
        );
        assert_eq!(sent, 1);
    }
}
