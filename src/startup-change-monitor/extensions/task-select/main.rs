#![windows_subsystem = "windows"]
// Opens Task Scheduler or Registry Editor elevated and selects one entry.
// Started by Startup Change Monitor through the UAC prompt.
use std::{
    env,
    ffi::{OsString, c_void},
    os::windows::{
        ffi::{OsStrExt, OsStringExt},
        io::AsRawHandle,
    },
    path::PathBuf,
    process::{Command, ExitCode},
};
#[link(name = "kernel32")]
unsafe extern "system" {
    fn GetSystemWindowsDirectoryW(name: *mut u16, size: u32) -> u32;
    fn GetSystemDirectoryW(name: *mut u16, size: u32) -> u32;
    fn SetDefaultDllDirectories(flags: u32) -> i32;
}
unsafe extern "C" {
    fn allowed_path(registry: bool, text: *const u16, len: usize) -> bool;
    fn select_path(
        registry: bool,
        process: *mut c_void,
        pid: u32,
        text: *const u16,
        len: usize,
    ) -> bool;
}
fn main() -> ExitCode {
    // System DLLs only. Launch one fixed local system tool, with no path
    // strings on its command line. The input is only used for UI matching.
    if unsafe { SetDefaultDllDirectories(0x800) } == 0 {
        return ExitCode::from(4);
    }
    let mut args = env::args_os().skip(1);
    let Some(mode) = args.next() else {
        return ExitCode::from(2);
    };
    let registry = mode == "--registry";
    if !registry && mode != "--task" {
        return ExitCode::from(2);
    }
    let Some(one) = args.next() else {
        return ExitCode::from(2);
    };
    if args.next().is_some() {
        return ExitCode::from(2);
    }
    let key: Vec<u16> = one.encode_wide().collect();
    if key.is_empty()
        || key.len() > 3072
        || !unsafe { allowed_path(registry, key.as_ptr(), key.len()) }
    {
        return ExitCode::from(2);
    }
    let mut dir = [0u16; 512];
    let api = if registry {
        GetSystemWindowsDirectoryW
    } else {
        GetSystemDirectoryW
    };
    let len = unsafe { api(dir.as_mut_ptr(), dir.len() as u32) } as usize;
    if len == 0 || len >= dir.len() {
        return ExitCode::from(3);
    }
    let base = PathBuf::from(OsString::from_wide(&dir[..len]));
    if !base.is_absolute() {
        return ExitCode::from(3);
    }
    let mut command = if registry {
        let mut cmd = Command::new(base.join("regedit.exe"));
        cmd.arg("/m");
        cmd
    } else {
        let mut cmd = Command::new(base.join("mmc.exe"));
        cmd.arg(base.join("taskschd.msc"));
        cmd
    };
    let Ok(child) = command.current_dir(&base).spawn() else {
        return ExitCode::from(3);
    };
    let selected = unsafe {
        select_path(
            registry,
            child.as_raw_handle(),
            child.id(),
            key.as_ptr(),
            key.len(),
        )
    };
    if selected {
        ExitCode::SUCCESS
    } else {
        ExitCode::from(1)
    }
}
