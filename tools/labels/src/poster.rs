use std::io::Cursor;

use image_webp::WebPDecoder;

use crate::picture::Picture;
use crate::table::{table_at, SCREEN_H, SCREEN_W, SLOT_H};

const MARGIN: u32 = 15;
const GAP: u32 = 8;
const BOX_H: u32 = 138;
const BOX_MOST_W: u32 = 146;
const LOGO_MOST_W: u32 = 107;
const LOGO_MOST_H: u32 = 54;
const LOGO_ALONE_H: u32 = 80;

pub fn build(boxed: Option<&[u8]>, logo: Option<&[u8]>) -> Option<Vec<u8>> {
    let read = |bytes: Option<&[u8]>| bytes.and_then(decode).and_then(|p| p.trimmed());
    let (boxed, logo) = (read(boxed), read(logo));
    (boxed.is_some() || logo.is_some()).then(|| encode(boxed, logo))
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
