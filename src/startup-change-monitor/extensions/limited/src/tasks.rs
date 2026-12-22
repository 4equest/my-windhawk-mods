use crate::{Handle, Source, channel::valid_path};
use std::{
    collections::BTreeMap,
    ffi::OsString,
    fs,
    os::windows::{
        ffi::{OsStrExt, OsStringExt},
        fs::MetadataExt,
    },
    path::{Path, PathBuf},
};
use windows_sys::Win32::{
    Foundation::*, Storage::FileSystem::*, System::SystemInformation::GetSystemDirectoryW,
};

const PARTS: [&str; 4] = [
    "Tasks",
    "Microsoft",
    "Windows",
    "RemoteApp and Desktop Connections Update",
];
const LIMIT: usize = 16384;
type Snapshot = BTreeMap<String, u64>;

fn flags_ok(attributes: u32) -> bool {
    attributes & FILE_ATTRIBUTE_REPARSE_POINT == 0
}

// Check every component from System32 down, before arming and before a read.
// Only an absent *last* directory can establish deletion of the watched root.
#[derive(PartialEq)]
enum Root {
    Present,
    Gone,
    Unavailable,
}
fn root_state(system: &Path) -> Root {
    let mut path = system.to_path_buf();
    for i in 0..=PARTS.len() {
        if i != 0 {
            path.push(PARTS[i - 1]);
        }
        match fs::symlink_metadata(&path) {
            Ok(md) if md.is_dir() && flags_ok(md.file_attributes()) => {}
            Err(e) if i == PARTS.len() && matches!(e.raw_os_error(), Some(2 | 3)) => {
                return Root::Gone;
            }
            _ => return Root::Unavailable,
        }
    }
    Root::Present
}

fn entry_path(prefix: &str, name: &str, depth: u8, count: &mut usize) -> Result<String, ()> {
    if depth > 24 || *count >= LIMIT || name.contains('\\') {
        return Err(());
    }
    *count += 1;
    let path = if prefix.is_empty() {
        name.to_owned()
    } else {
        format!("{prefix}\\{name}")
    };
    valid_path(&path).then_some(path).ok_or(())
}

fn list(
    dir: &Path,
    prefix: &str,
    depth: u8,
    count: &mut usize,
    out: &mut Snapshot,
) -> Result<(), ()> {
    if depth > 24 {
        return Err(());
    }
    let md = fs::symlink_metadata(dir).map_err(|_| ())?;
    if !md.is_dir() || !flags_ok(md.file_attributes()) {
        return Err(());
    }
    for item in fs::read_dir(dir).map_err(|_| ())? {
        let item = item.map_err(|_| ())?;
        let md = item.metadata().map_err(|_| ())?; // DirEntry metadata does not follow a link
        if !flags_ok(md.file_attributes()) {
            continue;
        }
        let name = item.file_name().into_string().map_err(|_| ())?;
        if name.eq_ignore_ascii_case("desktop.ini") {
            continue;
        }
        let rel = entry_path(prefix, &name, depth, count)?;
        if md.is_dir() {
            list(&item.path(), &rel, depth + 1, count, out)?;
        } else if out.insert(rel, md.last_write_time()).is_some() {
            return Err(());
        }
    }
    Ok(())
}

struct Change(HANDLE);
impl Drop for Change {
    fn drop(&mut self) {
        unsafe {
            FindCloseChangeNotification(self.0);
        }
    }
}
impl Change {
    fn new(path: &Path, tree: bool, filter: FILE_NOTIFY_CHANGE) -> Option<Self> {
        let wide: Vec<_> = path.as_os_str().encode_wide().chain([0]).collect();
        let raw = unsafe { FindFirstChangeNotificationW(wide.as_ptr(), tree as i32, filter) };
        if raw.is_null() || raw == INVALID_HANDLE_VALUE {
            None
        } else {
            Some(Self(raw))
        }
    }
    fn rearm(&self) -> bool {
        unsafe { FindNextChangeNotification(self.0) != 0 }
    }
}

#[derive(PartialEq, Eq)]
struct DirectoryId(u32, u32, u32);

fn identity(path: &Path) -> Option<DirectoryId> {
    let wide: Vec<_> = path.as_os_str().encode_wide().chain([0]).collect();
    let handle = Handle::new(unsafe {
        CreateFileW(
            wide.as_ptr(),
            FILE_READ_ATTRIBUTES,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            std::ptr::null(),
            OPEN_EXISTING,
            FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_BACKUP_SEMANTICS,
            std::ptr::null_mut(),
        )
    })?;
    let mut info = BY_HANDLE_FILE_INFORMATION::default();
    if unsafe { GetFileInformationByHandle(handle.0, &mut info) } == 0
        || !flags_ok(info.dwFileAttributes)
        || info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY == 0
    {
        return None;
    }
    Some(DirectoryId(
        info.dwVolumeSerialNumber,
        info.nFileIndexHigh,
        info.nFileIndexLow,
    ))
}

pub struct Tasks {
    event: Change,
    parent: Change,
    id: DirectoryId,
    system: PathBuf,
    root: PathBuf,
}

impl Tasks {
    pub fn open() -> Option<Self> {
        let mut path = [0u16; 32768];
        let n = unsafe { GetSystemDirectoryW(path.as_mut_ptr(), path.len() as u32) } as usize;
        if n == 0 || n >= path.len() {
            return None;
        }
        let system = PathBuf::from(OsString::from_wide(&path[..n]));
        if !system.is_absolute() || root_state(&system) != Root::Present {
            return None;
        }
        let mut root = system.clone();
        root.extend(PARTS);
        // Notifications attached to the original directory survive a rename.
        // Watch only name changes at its immediate parent. Never list siblings.
        let parent = Change::new(root.parent()?, false, FILE_NOTIFY_CHANGE_DIR_NAME)?;
        let id = identity(&root)?;
        let filter = FILE_NOTIFY_CHANGE_FILE_NAME
            | FILE_NOTIFY_CHANGE_DIR_NAME
            | FILE_NOTIFY_CHANGE_LAST_WRITE
            | FILE_NOTIFY_CHANGE_SECURITY;
        let event = Change::new(&root, true, filter)?;
        Some(Self {
            event,
            parent,
            id,
            system,
            root,
        })
    }
    fn matches_root(&self) -> bool {
        root_state(&self.system) == Root::Present && identity(&self.root).as_ref() == Some(&self.id)
    }
    pub fn parent_handle(&self) -> HANDLE {
        self.parent.0
    }
    pub fn parent_still_valid(&self) -> bool {
        self.parent.rearm() && self.matches_root()
    }
}

impl Source for Tasks {
    type State = Snapshot;
    fn handle(&self) -> HANDLE {
        self.event.0
    }
    fn first(&self) -> Result<Snapshot, ()> {
        if !self.matches_root() {
            return Err(());
        }
        let mut state = Snapshot::new();
        list(&self.root, "", 0, &mut 0, &mut state)?;
        self.matches_root().then_some(state).ok_or(())
    }
    fn refresh(&self) -> Result<Snapshot, ()> {
        if !self.event.rearm() {
            return Err(());
        }
        self.first()
    }
    fn gone(&self) -> bool {
        root_state(&self.system) == Root::Gone
    }
    fn diff(
        old: &Snapshot,
        now: &Snapshot,
        mut report: impl FnMut(u32, &str) -> Result<(), ()>,
    ) -> Result<(), ()> {
        for (name, revision) in now {
            match old.get(name) {
                None => report(0, name)?,
                Some(n) if n != revision => report(1, name)?,
                _ => {}
            }
        }
        for name in old.keys() {
            if !now.contains_key(name) {
                report(2, name)?;
            }
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn changes_contain_relative_names_and_actions_only() {
        let a = Snapshot::from([("A".into(), 1), ("B".into(), 1), ("C".into(), 1)]);
        let b = Snapshot::from([("A".into(), 1), ("B".into(), 2), ("D\\x".into(), 5)]);
        let mut changes = Vec::new();
        Tasks::diff(&a, &b, |action, name| {
            changes.push((action, name.to_owned()));
            Ok(())
        })
        .unwrap();
        assert_eq!(
            changes,
            [(1, "B".into()), (0, "D\\x".into()), (2, "C".into())]
        );
    }
    #[test]
    fn parent_signal_detects_a_replaced_or_missing_folder() {
        use windows_sys::Win32::System::Threading::WaitForSingleObject;
        let base = std::env::current_exe()
            .unwrap()
            .parent()
            .unwrap()
            .canonicalize()
            .unwrap();
        let system = base.join(format!("limited-folder-test-{}", std::process::id()));
        fs::create_dir(&system).unwrap();
        let mut root = system.clone();
        for part in PARTS {
            root.push(part);
            fs::create_dir(&root).unwrap();
        }
        let parent = root.parent().unwrap();
        let watch = Tasks {
            event: Change::new(&root, true, FILE_NOTIFY_CHANGE_FILE_NAME).unwrap(),
            parent: Change::new(parent, false, FILE_NOTIFY_CHANGE_DIR_NAME).unwrap(),
            id: identity(&root).unwrap(),
            root: root.clone(),
            system: system.clone(),
        };
        assert!(watch.first().unwrap().is_empty());
        let file = root.join("Fake");
        fs::write(&file, []).unwrap();
        assert_eq!(
            unsafe { WaitForSingleObject(watch.handle(), 2000) },
            WAIT_OBJECT_0
        );
        assert!(watch.refresh().unwrap().contains_key("Fake"));
        fs::remove_file(file).unwrap();
        let other = parent.join("sibling");
        fs::create_dir(&other).unwrap();
        assert_eq!(
            unsafe { WaitForSingleObject(watch.parent_handle(), 2000) },
            WAIT_OBJECT_0
        );
        assert!(watch.parent_still_valid());
        fs::remove_dir(&other).unwrap();
        assert_eq!(
            unsafe { WaitForSingleObject(watch.parent_handle(), 2000) },
            WAIT_OBJECT_0
        );
        assert!(watch.parent_still_valid());
        assert_eq!(
            root.canonicalize().unwrap(),
            system.canonicalize().unwrap().join(PARTS.join("\\"))
        );
        fs::rename(&root, &other).unwrap();
        fs::create_dir(&root).unwrap();
        assert_eq!(
            unsafe { WaitForSingleObject(watch.parent_handle(), 2000) },
            WAIT_OBJECT_0
        );
        assert!(!watch.parent_still_valid());
        assert!(!watch.gone());
        assert!(watch.first().is_err());
        fs::remove_dir(&root).unwrap();
        assert!(watch.gone());
        drop(watch);
        fs::remove_dir(&other).unwrap();
        for _ in 1..PARTS.len() {
            root.pop();
            fs::remove_dir(&root).unwrap();
        }
        fs::remove_dir(&system).unwrap();
    }
    #[test]
    fn subtrees_have_limits() {
        assert!(!flags_ok(
            FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT
        ));
        assert!(!flags_ok(FILE_ATTRIBUTE_REPARSE_POINT));
        assert!(flags_ok(FILE_ATTRIBUTE_DIRECTORY));
        assert!(entry_path("a", "..", 0, &mut 0).is_err());
        assert!(entry_path("a", "foo\\bar", 0, &mut 0).is_err());
        assert!(entry_path("a", "foo", 25, &mut 0).is_err());
        let mut count = LIMIT - 1;
        assert_eq!(entry_path("a", "b", 24, &mut count).unwrap(), "a\\b");
        assert!(entry_path("a", "c", 24, &mut count).is_err());
    }
}
