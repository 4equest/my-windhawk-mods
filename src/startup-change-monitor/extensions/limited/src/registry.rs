use crate::{Handle, Source};
use sha2::{Digest, Sha256};
use std::ptr::{null, null_mut};
use windows_sys::{
    Win32::{
        Foundation::*,
        System::{Registry::*, Threading::CreateEventW},
    },
    core::w,
};
use zeroize::Zeroizing;

const SUBKEY: *const u16 = w!(
    "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Image File Execution Options\\DefenderAgentScan.exe"
);
const NAMES: [*const u16; 3] = [w!("Debugger"), w!("VerifierDlls"), w!("GlobalFlag")];
const MAX_BYTES: usize = 1024 * 1024;

pub type Snapshot = [Option<[u8; 32]>; 3];

fn digest(kind: u32, data: &[u8]) -> [u8; 32] {
    Sha256::new()
        .chain_update(kind.to_le_bytes())
        .chain_update(data)
        .finalize()
        .into()
}

fn open_key() -> Result<Key, WIN32_ERROR> {
    let mut raw = null_mut();
    let rc = unsafe {
        RegOpenKeyExW(
            HKEY_LOCAL_MACHINE,
            SUBKEY,
            0,
            KEY_QUERY_VALUE | KEY_NOTIFY | KEY_WOW64_64KEY,
            &mut raw,
        )
    };
    if rc == ERROR_SUCCESS {
        Ok(Key(raw))
    } else {
        Err(rc)
    }
}
struct Key(HKEY);
impl Drop for Key {
    fn drop(&mut self) {
        unsafe {
            RegCloseKey(self.0);
        }
    }
}

pub struct Registry {
    // Drop the key before the notification event.
    key: Key,
    event: Handle,
}

impl Registry {
    pub fn open() -> Option<Self> {
        let key = open_key().ok()?;
        let event = Handle::new(unsafe { CreateEventW(null(), 0, 0, null()) })?;
        Some(Self { key, event })
    }
    fn read(&self) -> Result<Snapshot, ()> {
        // Single bounded read per name. Even zero-length values count.
        let mut snapshot = [None; 3];
        let mut scratch = Zeroizing::new(vec![0u8; MAX_BYTES]);
        for (slot, name) in snapshot.iter_mut().zip(NAMES) {
            let mut kind = 0;
            let mut len = scratch.len() as u32;
            match unsafe {
                RegQueryValueExW(
                    self.key.0,
                    name,
                    null(),
                    &mut kind,
                    scratch.as_mut_ptr(),
                    &mut len,
                )
            } {
                ERROR_FILE_NOT_FOUND => {}
                ERROR_SUCCESS if (len as usize) <= scratch.len() => {
                    *slot = Some(digest(kind, &scratch[..len as usize]));
                }
                _ => return Err(()),
            }
        }
        Ok(snapshot)
    }
}

impl Source for Registry {
    type State = Snapshot;
    fn handle(&self) -> HANDLE {
        self.event.0
    }
    fn refresh(&self) -> Result<Snapshot, ()> {
        if unsafe {
            RegNotifyChangeKeyValue(self.key.0, 0, REG_NOTIFY_CHANGE_LAST_SET, self.event.0, 1)
        } != ERROR_SUCCESS
        {
            return Err(());
        }
        self.read()
    }
    fn gone(&self) -> bool {
        matches!(open_key(), Err(ERROR_FILE_NOT_FOUND | ERROR_PATH_NOT_FOUND))
    }
    fn diff(
        old: &Snapshot,
        now: &Snapshot,
        mut report: impl FnMut(u32, &str) -> Result<(), ()>,
    ) -> Result<(), ()> {
        if old != now {
            let action = if old.iter().all(Option::is_none) {
                0
            } else if now.iter().all(Option::is_none) {
                2
            } else {
                1
            };
            report(action, "")?;
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn one_item_even_with_multiple_names() {
        let empty = [None; 3];
        let a = [Some(digest(1, b"")), None, None];
        let b = [Some(digest(1, b"")), Some(digest(1, b"x")), None];
        let c = [Some(digest(1, b"")), Some(digest(1, b"y")), None];
        let d = [Some(digest(1, b"")), Some(digest(2, b"y")), None];
        let mut changes = Vec::new();
        for (before, after) in [
            (empty, a),
            (a, b),
            (b, b),
            (b, c),
            (c, d),
            (d, a),
            (a, empty),
            (empty, empty),
        ] {
            Registry::diff(&before, &after, |act, name| {
                assert!(name.is_empty());
                changes.push(act);
                Ok(())
            })
            .unwrap();
        }
        assert_eq!(changes, [0, 1, 1, 1, 1, 2]);
    }
}
