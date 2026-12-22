use crate::{Handle, TASKS};
use std::ptr::{null, null_mut};
use windows_sys::{
    Win32::{
        Foundation::{HWND, WAIT_TIMEOUT},
        Storage::FileSystem::{FILE_FLAG_FIRST_PIPE_INSTANCE, PIPE_ACCESS_OUTBOUND, WriteFile},
        System::{DataExchange::COPYDATASTRUCT, Pipes::*, Threading::*},
        UI::WindowsAndMessaging::*,
    },
    core::w,
};

#[repr(C)]
pub struct Frame {
    pid: u32,
    mask: u32,
    kind: u32,
    action: u32,
    task: [u16; 520],
}
const _: () = assert!(size_of::<Frame>() == 1056);

pub fn valid_path(path: &str) -> bool {
    path.encode_utf16().count() < 520
        && path.split('\\').all(|part| {
            !part.is_empty()
                && part.encode_utf16().count() <= 255
                && !part.ends_with(['.', ' '])
                && !part.chars().any(|c| {
                    c < ' '
                        || "<>:\"/|?*".contains(c)
                        || matches!(c,'\u{202a}'..='\u{202e}'|'\u{2066}'..='\u{2069}')
                })
        })
}

impl Frame {
    pub fn make(mask: u32, kind: u32, action: u32, task: &str) -> Result<Self, ()> {
        if mask > 3
            || kind > TASKS
            || action > 2
            || (kind == 0 && action != 0)
            || (kind != 0 && mask & kind == 0)
            || if kind == TASKS {
                !valid_path(task)
            } else {
                !task.is_empty()
            }
        {
            return Err(());
        }
        let mut frame = Self {
            pid: std::process::id(),
            mask,
            kind,
            action,
            task: [0; 520],
        };
        for (dst, ch) in frame.task.iter_mut().zip(task.encode_utf16()) {
            *dst = ch
        }
        Ok(frame)
    }
    pub fn status(mask: u32) -> Self {
        Self::make(mask, 0, 0, "").unwrap()
    }
}

fn owner(hwnd: HWND) -> Option<u32> {
    let mut pid = 0;
    if !hwnd.is_null() {
        unsafe {
            GetWindowThreadProcessId(hwnd, &mut pid);
        }
    }
    (pid != 0).then_some(pid)
}

// Set WINDHAWK_EXE when building if Windhawk is installed elsewhere.
const WINDHAWK_EXE: &str = match option_env!("WINDHAWK_EXE") {
    Some(path) => path,
    None => r"C:\Program Files\Windhawk\windhawk.exe",
};

fn is_windhawk(process: &Handle) -> bool {
    let mut path = [0u16; 1024];
    let mut size = path.len() as u32;
    let ok = unsafe { QueryFullProcessImageNameW(process.0, 0, path.as_mut_ptr(), &mut size) };
    ok != 0 && String::from_utf16_lossy(&path[..size as usize]).eq_ignore_ascii_case(WINDHAWK_EXE)
}

// The window of the mod, in its own windhawk.exe process.
fn find_monitor() -> Option<(HWND, u32, Handle)> {
    let mut h = null_mut();
    for _ in 0..64 {
        h = unsafe { FindWindowExW(null_mut(), h, w!("StartupChangeMonitor"), null()) };
        if h.is_null() {
            break;
        }
        let Some(pid) = owner(h) else { continue };
        let access = PROCESS_SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION;
        let Some(process) = Handle::new(unsafe { OpenProcess(access, 0, pid) }) else {
            continue;
        };
        if is_windhawk(&process) && owner(h) == Some(pid) {
            return Some((h, pid, process));
        }
    }
    None
}

pub struct Monitor {
    pub process: Handle,
    pub stop: Handle,
    pipe: Handle,
    hwnd: HWND,
    pid: u32,
}

fn open_pipe() -> Option<Handle> {
    let name: Vec<u16> = format!("\\\\.\\pipe\\StartupChangeMonitor-{}\0", std::process::id())
        .encode_utf16()
        .collect();
    Handle::new(unsafe {
        CreateNamedPipeW(
            name.as_ptr(),
            PIPE_ACCESS_OUTBOUND | FILE_FLAG_FIRST_PIPE_INSTANCE,
            PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_NOWAIT | PIPE_REJECT_REMOTE_CLIENTS,
            1,
            4096,
            0,
            0,
            null(),
        )
    })
}

fn verified(pipe: &Handle, pid: u32) -> bool {
    let mut client = 0;
    unsafe { GetNamedPipeClientProcessId(pipe.0, &mut client) != 0 && client == pid && pid != 0 }
}

fn write_frame(pipe: &Handle, frame: &Frame) -> Result<(), ()> {
    let mut n = 0;
    let size = size_of::<Frame>() as u32;
    let ok = unsafe {
        WriteFile(
            pipe.0,
            std::ptr::from_ref(frame).cast(),
            size,
            &mut n,
            null_mut(),
        )
    };
    (ok != 0 && n == size).then_some(()).ok_or(())
}

impl Monitor {
    pub fn connect() -> Option<Self> {
        let (hwnd, pid, process) = find_monitor()?;
        let name: Vec<u16> = format!(
            "Local\\StartupChangeMonitorStop-{pid}-{}\0",
            hwnd as usize as u32
        )
        .encode_utf16()
        .collect();
        let stop =
            Handle::new(unsafe { OpenEventW(SYNCHRONIZATION_SYNCHRONIZE, 0, name.as_ptr()) })?;
        let peer = Self {
            process,
            stop,
            pipe: open_pipe()?,
            hwnd,
            pid,
        };
        // The mod opens the first instance synchronously in the handshake.
        // No client-supplied data or commands are accepted by this process.
        peer.wake(0x53434D30).ok()?;
        verified(&peer.pipe, pid).then_some(peer)
    }
    fn live(&self) -> bool {
        unsafe {
            WaitForSingleObject(self.stop.0, 0) == WAIT_TIMEOUT
                && WaitForSingleObject(self.process.0, 0) == WAIT_TIMEOUT
                && owner(self.hwnd) == Some(self.pid)
        }
    }
    pub fn send(&self, frame: Frame) -> Result<(), ()> {
        if !self.live() || !verified(&self.pipe, self.pid) {
            return Err(());
        }
        write_frame(&self.pipe, &frame)?;
        self.wake(0x53434D31)
    }
    fn wake(&self, tag: usize) -> Result<(), ()> {
        if !self.live() {
            return Err(());
        }
        let mut pid = std::process::id();
        let data = COPYDATASTRUCT {
            dwData: tag,
            cbData: size_of::<u32>() as u32,
            lpData: std::ptr::from_mut(&mut pid).cast(),
        };
        let mut result = 0;
        let ok = unsafe {
            SendMessageTimeoutW(
                self.hwnd,
                WM_COPYDATA,
                0,
                std::ptr::from_ref(&data) as isize,
                SMTO_BLOCK | SMTO_ABORTIFHUNG,
                2000,
                &mut result,
            )
        };
        (ok != 0 && result == 1).then_some(()).ok_or(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::IFEO;
    #[test]
    fn exact_packet_and_zero_fill() {
        assert_eq!(std::mem::offset_of!(Frame, task), 16);
        for mask in 0..=3 {
            let status = Frame::status(mask);
            assert_eq!(
                (status.pid, status.mask, status.kind, status.action),
                (std::process::id(), mask, 0, 0)
            );
            assert_eq!(status.task, [0; 520]);
        }
        let frame = Frame::make(3, TASKS, 2, "階層\\通知🙂").unwrap();
        let name: Vec<_> = "階層\\通知🙂".encode_utf16().collect();
        assert_eq!(&frame.task[..name.len()], &name);
        assert!(frame.task[name.len()..].iter().all(|&unit| unit == 0));
        assert_eq!(Frame::make(1, IFEO, 1, "").unwrap().task, [0; 520]);
    }
    #[test]
    fn outbound_pipe_has_one_verified_peer_and_a_single_complete_message() {
        use windows_sys::Win32::{Foundation::GENERIC_READ, Storage::FileSystem::*};
        let pid = std::process::id();
        let name: Vec<u16> = format!("\\\\.\\pipe\\StartupChangeMonitor-{pid}\0")
            .encode_utf16()
            .collect();
        let server = open_pipe().unwrap();
        assert!(open_pipe().is_none());
        let reader = Handle::new(unsafe {
            CreateFileW(
                name.as_ptr(),
                GENERIC_READ,
                0,
                null(),
                OPEN_EXISTING,
                SECURITY_SQOS_PRESENT | SECURITY_ANONYMOUS,
                null_mut(),
            )
        })
        .unwrap();
        assert!(!verified(&server, pid.wrapping_add(1)));
        assert!(verified(&server, pid));
        let mut peer = 0;
        assert_ne!(
            unsafe { GetNamedPipeServerProcessId(reader.0, &mut peer) },
            0
        );
        assert_eq!(peer, pid);
        let packet = Frame::make(3, TASKS, 0, "Fake\\Entry").unwrap();
        write_frame(&server, &packet).unwrap();
        let mut n = 0;
        assert_ne!(
            unsafe { PeekNamedPipe(reader.0, null_mut(), 0, null_mut(), &mut n, null_mut()) },
            0
        );
        assert_eq!(n, 1056);
        let mut got = Frame::status(0);
        assert_ne!(
            unsafe {
                ReadFile(
                    reader.0,
                    std::ptr::from_mut(&mut got).cast(),
                    1056,
                    &mut n,
                    null_mut(),
                )
            },
            0
        );
        assert_eq!(n, 1056);
        assert_eq!(
            (got.pid, got.mask, got.kind, got.action, got.task),
            (pid, 3, TASKS, 0, packet.task)
        );
        drop(reader);
        assert!(write_frame(&server, &packet).is_err());
    }

    #[test]
    fn paths_and_mask_must_match_receiver() {
        for path in [
            "",
            "..",
            "\\x",
            "x\\",
            "x\\..\\x",
            "a\\\\b",
            "a.",
            "a ",
            "a\t",
            "a:b",
            "a/b",
            "a\u{2066}",
            "a\u{202a}",
            "a\0",
        ] {
            assert!(!valid_path(path));
        }
        let exact = format!("{}\\{}\\1234567", "x".repeat(255), "y".repeat(255));
        assert!(valid_path(&exact));
        assert!(!valid_path(&(exact + "8")));
        assert!(!valid_path(&"a".repeat(256)));
        for bad in [
            (1, 2, 0, "a"),
            (2, 1, 2, ""),
            (1, 1, 3, ""),
            (3, 0, 1, ""),
            (4, 0, 0, ""),
            (3, 1, 0, "name"),
            (3, 2, 1, ""),
        ] {
            assert!(Frame::make(bad.0, bad.1, bad.2, bad.3).is_err());
        }
    }
}
