use std::collections::HashMap;
use std::fs::File;
use std::io::{Cursor, Read};
use std::path::Path;

use image_webp::WebPDecoder;
use serde_json::Value;

use crate::picture::Picture;
use crate::scene::{table_at, SCREEN_H, SCREEN_W, SLOT_H};

const MARGIN: u32 = 15;
const GAP: u32 = 8;
const BOX_H: u32 = 138;
const BOX_MOST_W: u32 = 146;
const LOGO_MOST_W: u32 = 107;
const LOGO_MOST_H: u32 = 54;
const LOGO_ALONE_H: u32 = 80;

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
    let boxed = picture(entry.boxed.as_deref(), fetch)?;
    let logo = picture(entry.logo.as_deref(), fetch)?;
    Ok((boxed.is_some() || logo.is_some()).then(|| encode(boxed, logo)))
}

fn picture(path: Option<&str>, fetch: Fetch) -> Result<Option<Picture>, FetchError> {
    let Some(path) = path else {
        return Ok(None);
    };
    let path = path.strip_suffix(".png").unwrap_or(path);
    match fetch(&format!("{path}.webp")) {
        Ok(bytes) => Ok(decode(&bytes).and_then(|p| p.trimmed())),
        Err(FetchError::Missing) => Ok(None),
        Err(FetchError::Offline) => Err(FetchError::Offline),
    }
}

fn decode(bytes: &[u8]) -> Option<Picture> {
    let mut decoder = WebPDecoder::new(Cursor::new(bytes)).ok()?;
    let (w, h) = decoder.dimensions();
    let mut data = vec![0; decoder.output_buffer_size()?];
    decoder.read_image(&mut data).ok()?;
    let rgba = match decoder.has_alpha() {
        true => data,
        false => data
            .chunks_exact(3)
            .flat_map(|p| [p[0], p[1], p[2], 255])
            .collect(),
    };
    Some(Picture { w, h, rgba })
}

fn fit(picture: &Picture, w: u32, h: u32) -> Picture {
    let scale = (w as f32 / picture.w as f32).min(h as f32 / picture.h as f32);
    let along = |n: u32| ((n as f32 * scale).round() as u32).max(1);
    picture.scaled(along(picture.w), along(picture.h))
}

fn encode(boxed: Option<Picture>, logo: Option<Picture>) -> Vec<u8> {
    let area = SCREEN_H - SLOT_H;
    let boxed = boxed.map(|b| fit(&b, BOX_MOST_W, BOX_H));
    let column = boxed.as_ref().map_or(MARGIN, |b| MARGIN + b.w + GAP);
    let room = SCREEN_W - GAP - column;
    let logo = logo.map(|l| match boxed.is_some() {
        true => fit(&l, room.min(LOGO_MOST_W), LOGO_MOST_H),
        false => fit(&l, room, LOGO_ALONE_H),
    });
    let mut header = Vec::new();
    let mut pixels = Vec::new();
    for (picture, x) in [
        (&boxed, MARGIN),
        (
            &logo,
            logo.as_ref().map_or(0, |l| column + (room - l.w) / 2),
        ),
    ] {
        let Some(p) = picture else {
            header.extend([0; 4]);
            continue;
        };
        let y = (area - p.h) / 2;
        header.extend([x, y, p.w, p.h]);
        pixels.extend(p.pack(0.02, |dx, dy| table_at(x + dx, y + dy)));
    }
    header.extend([column, room]);
    let mut out = b"SLA1".to_vec();
    for value in header {
        out.extend((value as u16).to_le_bytes());
    }
    out.extend(pixels);
    out
}
