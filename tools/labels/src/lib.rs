mod face;
mod font;

use std::collections::BTreeMap;
use std::fs;
use std::io::{Error, ErrorKind};
use std::path::{Path, PathBuf};
use std::time::UNIX_EPOCH;

use slot_store::{Cart, Platform};

pub use font::font;

const LABELS_DIR: &str = "_slot/labels";
const INDEX_FILE: &str = "index.txt";
const VERSION: u32 = 1;

pub struct Summary {
    pub written: usize,
    pub current: usize,
    pub failed: Vec<PathBuf>,
}

pub fn convert(root: &Path, all: bool) -> Result<Summary, Error> {
    let carts = slot_store::scan(root).map_err(Error::other)?;
    let labels = root.join(LABELS_DIR);
    let index_path = labels.join(INDEX_FILE);
    let mut index = read_index(&index_path);
    let mut summary = Summary {
        written: 0,
        current: 0,
        failed: Vec::new(),
    };
    for cart in carts.iter().filter(|c| c.platform != Platform::Gbav) {
        let name = format!("{}/{}", cart.platform.dir_name(), cart.stem);
        let path = labels.join(format!("{name}.slf"));
        let mark = fingerprint(cart);
        if !all && path.is_file() && index.get(&name) == Some(&mark) {
            summary.current += 1;
            continue;
        }
        match write_safely(&path, &face::encode(cart)) {
            Ok(()) => {
                index.insert(name, mark);
                summary.written += 1;
            }
            Err(_) => summary.failed.push(path),
        }
    }
    if summary.written > 0 {
        let text: String = index
            .iter()
            .map(|(name, mark)| format!("{name}\t{mark}\n"))
            .collect();
        write_safely(&index_path, text.as_bytes())?;
    }
    Ok(summary)
}

pub fn write_assets(dir: &Path) -> Result<(), Error> {
    fs::create_dir_all(dir)?;
    fs::write(dir.join("font_small.bin"), font(12.0))?;
    fs::write(dir.join("font_large.bin"), font(16.0))?;
    for (name, platform) in [
        ("nds", Platform::Nds),
        ("gba", Platform::Gba),
        ("gbc", Platform::Gbc),
        ("gb", Platform::Gb),
    ] {
        fs::write(
            dir.join(format!("plain_{name}.bin")),
            face::encode_plain(platform),
        )?;
    }
    Ok(())
}

fn read_index(path: &Path) -> BTreeMap<String, String> {
    fs::read_to_string(path)
        .unwrap_or_default()
        .lines()
        .filter_map(|line| line.split_once('\t'))
        .map(|(name, mark)| (name.to_string(), mark.to_string()))
        .collect()
}

fn fingerprint(cart: &Cart) -> String {
    let label = cart.label.as_deref().map(stamp).unwrap_or_default();
    let shell = cart.shell.map(|s| s.to_value()).unwrap_or_default();
    let tags = cart.tags.join(",");
    format!("{VERSION}|{}|{label}|{shell}|{tags}", stamp(&cart.rom))
}

fn stamp(path: &Path) -> String {
    let Ok(info) = fs::metadata(path) else {
        return String::new();
    };
    let time = info
        .modified()
        .ok()
        .and_then(|t| t.duration_since(UNIX_EPOCH).ok())
        .map_or(0, |d| d.as_nanos());
    format!("{}@{time}", info.len())
}

fn write_safely(path: &Path, data: &[u8]) -> Result<(), Error> {
    let folder = path.parent().ok_or(ErrorKind::InvalidInput)?;
    fs::create_dir_all(folder)?;
    let mut fresh = path.as_os_str().to_owned();
    fresh.push(".new");
    let result = fs::write(&fresh, data).and_then(|()| fs::rename(&fresh, path));
    if result.is_err() {
        let _ = fs::remove_file(&fresh);
    }
    result
}
