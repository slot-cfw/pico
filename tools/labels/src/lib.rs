mod art;
mod face;
mod font;
mod picture;
mod scene;

use std::collections::BTreeMap;
use std::fs;
use std::io::ErrorKind;
use std::path::{Path, PathBuf};
use std::time::UNIX_EPOCH;

use slot_store::{Cart, Platform};

pub use art::{Fetch, FetchError};
pub use font::font;
pub use std::io::Error;

const LABELS_DIR: &str = "_slot/labels";
const ART_DIR: &str = "_slot/art";
const INDEX_FILE: &str = "index.txt";
const FACE_VERSION: u32 = 2;
const ART_VERSION: u32 = 1;

#[derive(Default)]
pub struct Summary {
    pub written: usize,
    pub current: usize,
    pub art: usize,
    pub offline: bool,
    pub failed: Vec<PathBuf>,
}

struct Card<'a> {
    root: &'a Path,
    all: bool,
    known: BTreeMap<String, String>,
    summary: Summary,
}

pub fn convert(root: &Path, all: bool, fetch: Option<Fetch>) -> Result<Summary, Error> {
    let carts = slot_store::scan(root).map_err(Error::other)?;
    let index_path = root.join(LABELS_DIR).join(INDEX_FILE);
    let known = read_index(&index_path);
    let before = known.clone();
    let mut card = Card {
        root,
        all,
        known,
        summary: Summary::default(),
    };
    let art_index = fetch
        .and_then(|f| f("index.json").ok())
        .and_then(|json| art::Index::parse(&json));
    card.summary.offline = fetch.is_some() && art_index.is_none();
    for cart in carts.iter().filter(|c| c.platform != Platform::Gbav) {
        card.face(cart);
        if let (Some(fetch), Some(index)) = (fetch, &art_index) {
            card.art(cart, index, fetch);
        }
    }
    if card.known != before {
        let text: String = card
            .known
            .iter()
            .map(|(name, mark)| format!("{name}\t{mark}\n"))
            .collect();
        write_safely(&index_path, text.as_bytes())?;
    }
    Ok(card.summary)
}

impl Card<'_> {
    fn is_current(&self, key: &str, mark: &str) -> bool {
        !self.all && self.known.get(key).map(String::as_str) == Some(mark)
    }

    fn face(&mut self, cart: &Cart) {
        let name = name_of(cart);
        let path = self.root.join(LABELS_DIR).join(format!("{name}.slf"));
        let mark = fingerprint(cart);
        if path.is_file() && self.is_current(&name, &mark) {
            self.summary.current += 1;
            return;
        }
        match write_safely(&path, &face::encode(cart)) {
            Ok(()) => {
                self.known.insert(name, mark);
                self.summary.written += 1;
            }
            Err(_) => self.summary.failed.push(path),
        }
    }

    fn crc(&mut self, cart: &Cart) -> Option<u32> {
        let key = format!("crc:{}", name_of(cart));
        let stamp = stamp(&cart.rom);
        let found = self.known.get(&key).and_then(|v| v.split_once('|'));
        if let Some((crc, _)) = found.filter(|(_, s)| *s == stamp) {
            return u32::from_str_radix(crc, 16).ok();
        }
        let crc = art::crc_of(&cart.rom)?;
        self.known.insert(key, format!("{crc:08X}|{stamp}"));
        Some(crc)
    }

    fn art(&mut self, cart: &Cart, index: &art::Index, fetch: Fetch) {
        let name = name_of(cart);
        let key = format!("art:{name}");
        let path = self.root.join(ART_DIR).join(format!("{name}.sla"));
        let Some(crc) = self.crc(cart) else {
            return;
        };
        let entry = index.get(crc);
        let part = |p: &Option<String>| p.clone().unwrap_or_default();
        let mark = format!("{ART_VERSION}|{}|{}", part(&entry.boxed), part(&entry.logo));
        let expected = entry.boxed.is_some() || entry.logo.is_some();
        if path.is_file() == expected && self.is_current(&key, &mark) {
            return;
        }
        match art::build(&entry, fetch) {
            Ok(Some(data)) => match write_safely(&path, &data) {
                Ok(()) => {
                    self.known.insert(key, mark);
                    self.summary.art += 1;
                }
                Err(_) => self.summary.failed.push(path),
            },
            Ok(None) => {
                let _ = fs::remove_file(&path);
                self.known.insert(key, mark);
            }
            Err(_) => self.summary.offline = true,
        }
    }
}

pub fn write_assets(dir: &Path) -> Result<(), Error> {
    fs::create_dir_all(dir)?;
    for (name, px) in [("tiny", 9.0), ("small", 12.0), ("large", 16.0)] {
        fs::write(dir.join(format!("font_{name}.bin")), font(px))?;
    }
    for (name, data) in scene::assets() {
        fs::write(dir.join(name), data)?;
    }
    for (name, platform) in [
        ("nds", Platform::Nds),
        ("gba", Platform::Gba),
        ("gbc", Platform::Gbc),
        ("gb", Platform::Gb),
    ] {
        let data = face::encode_plain(platform);
        fs::write(dir.join(format!("plain_{name}.bin")), data)?;
    }
    Ok(())
}

pub fn write_menu(dir: &Path) -> Result<(), Error> {
    const CAPITALS: &str = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    const SMALL_LETTERS: &str = "abcdefghijklmnopqrstuvwxyz.:'";
    fs::create_dir_all(dir)?;
    let tiny = format!("{CAPITALS}{SMALL_LETTERS}");
    fs::write(dir.join("menu_tiny.bin"), font::font_with(9.0, &tiny))?;
    fs::write(dir.join("menu_small.bin"), font::font_with(12.0, CAPITALS))?;
    fs::write(dir.join("menu_wood.bin"), scene::wood())
}

fn name_of(cart: &Cart) -> String {
    format!("{}/{}", cart.platform.dir_name(), cart.stem)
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
    format!("{FACE_VERSION}|{}|{label}|{shell}|{tags}", stamp(&cart.rom))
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
