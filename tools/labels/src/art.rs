use std::collections::HashMap;
use std::fs::File;
use std::io::Read;
use std::path::Path;

use serde_json::Value;

use crate::poster;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FetchError {
    Missing,
    Offline,
}

pub type Fetch<'a> = &'a dyn Fn(&str) -> Result<Vec<u8>, FetchError>;

#[derive(Clone, Default)]
pub struct Entry {
    pub boxed: Option<String>,
    pub logo: Option<String>,
}

pub struct Index(HashMap<u32, Entry>);

impl Index {
    pub fn parse(json: &[u8]) -> Option<Index> {
        let Value::Object(map) = serde_json::from_slice(json).ok()? else {
            return None;
        };
        let code = |key: &str| u32::from_str_radix(key, 16).ok().filter(|_| key.len() == 8);
        let mut found = HashMap::new();
        for (key, raw) in &map {
            let path = |kind: &str| raw[kind].as_str().map(str::to_string);
            let entry = Entry {
                boxed: path("box-3D"),
                logo: path("wheel"),
            };
            let more = raw["crcs"].as_array().into_iter().flatten();
            for crc in std::iter::once(key.as_str())
                .chain(more.filter_map(Value::as_str))
                .filter_map(code)
            {
                found.insert(crc, entry.clone());
            }
        }
        Some(Index(found))
    }

    pub fn get(&self, crc: u32) -> Entry {
        self.0.get(&crc).cloned().unwrap_or_default()
    }
}

pub fn crc_of(rom: &Path) -> Option<u32> {
    let mut file = File::open(rom).ok()?;
    let mut hash = crc32fast::Hasher::new();
    let mut piece = vec![0; 1 << 20];
    loop {
        match file.read(&mut piece).ok()? {
            0 => return Some(hash.finalize()),
            n => hash.update(&piece[..n]),
        }
    }
}

pub fn build(entry: &Entry, fetch: Fetch) -> Result<Option<Vec<u8>>, FetchError> {
    let boxed = download(entry.boxed.as_deref(), fetch)?;
    let logo = download(entry.logo.as_deref(), fetch)?;
    Ok(poster::build(boxed.as_deref(), logo.as_deref()))
}

fn download(path: Option<&str>, fetch: Fetch) -> Result<Option<Vec<u8>>, FetchError> {
    let Some(path) = path else {
        return Ok(None);
    };
    let path = path.strip_suffix(".png").unwrap_or(path);
    match fetch(&format!("{path}.webp")) {
        Ok(bytes) => Ok(Some(bytes)),
        Err(FetchError::Missing) => Ok(None),
        Err(FetchError::Offline) => Err(FetchError::Offline),
    }
}
