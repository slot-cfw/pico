use std::collections::BTreeMap;
use std::sync::OnceLock;

use slot_ui::{ds_slot_back, ds_slot_front, slot_back, slot_front, SLOT_WALLPAPER_PNG};

use crate::picture::Picture;

pub const SCALE: f32 = 0.4;
pub const SCREEN_W: u32 = 256;
pub const SCREEN_H: u32 = 192;
pub const SLOT_H: u32 = 23;
const WIDE: u32 = 288;
const EDGE: u32 = (WIDE - SCREEN_W) / 2;
const SOURCE_SLOT: (u32, u32) = (720, 58);

pub fn table() -> &'static Picture {
    static TABLE: OnceLock<Picture> = OnceLock::new();
    TABLE.get_or_init(|| {
        let (rgba, w, h) =
            slot_ui::decode_png_bytes(SLOT_WALLPAPER_PNG).expect("slot's table decodes");
        Picture { w, h, rgba }
            .scaled(WIDE, SCREEN_H)
            .crop(EDGE, SCREEN_W)
    })
}

pub fn table_at(x: u32, y: u32) -> [f32; 3] {
    let table = table();
    let at = ((y.min(SCREEN_H - 1) * SCREEN_W + x.min(SCREEN_W - 1)) * 4) as usize;
    [0, 1, 2].map(|c| f32::from(table.rgba[at + c]))
}

pub fn table_mean() -> [f32; 3] {
    static MEAN: OnceLock<[f32; 3]> = OnceLock::new();
    *MEAN.get_or_init(|| {
        let shelf = &table().rgba[(40 * SCREEN_W * 4) as usize..(150 * SCREEN_W * 4) as usize];
        let count = (shelf.len() / 4) as f32;
        [0, 1, 2].map(|c| {
            shelf
                .iter()
                .skip(c)
                .step_by(4)
                .map(|v| f32::from(*v))
                .sum::<f32>()
                / count
        })
    })
}

fn image(picture: &Picture, pixels: Vec<u8>) -> Vec<u8> {
    let mut out = b"SLI1".to_vec();
    out.extend((picture.w as u16).to_le_bytes());
    out.extend((picture.h as u16).to_le_bytes());
    out.extend(pixels);
    out
}

fn slot(rgba: &[u8]) -> Picture {
    Picture {
        w: SOURCE_SLOT.0,
        h: SOURCE_SLOT.1,
        rgba: rgba.to_vec(),
    }
    .scaled(WIDE, SLOT_H)
    .crop(EDGE, SCREEN_W)
}

pub fn assets() -> Vec<(&'static str, Vec<u8>)> {
    let mut out = vec![(
        "table.bin",
        image(table(), table().pack(0.0, |_, _| [0.0; 3])),
    )];
    for (names, back, front) in [
        (
            ["slot_gba_back.bin", "slot_gba_front.bin"],
            slot_back(),
            slot_front(),
        ),
        (
            ["slot_ds_back.bin", "slot_ds_front.bin"],
            ds_slot_back(),
            ds_slot_front(),
        ),
    ] {
        let (back, front) = (slot(back), slot(front));
        let mut under = table().rgba[((SCREEN_H - SLOT_H) * SCREEN_W * 4) as usize..].to_vec();
        let mut ground = Picture {
            w: SCREEN_W,
            h: SLOT_H,
            rgba: std::mem::take(&mut under),
        };
        out.push((
            names[0],
            image(
                &back,
                back.pack(0.02, |x, y| table_at(x, y + SCREEN_H - SLOT_H)),
            ),
        ));
        ground.lay_over(&back);
        let behind = |x: u32, y: u32| {
            let at = ((y * SCREEN_W + x) * 4) as usize;
            [0, 1, 2].map(|c| f32::from(ground.rgba[at + c]))
        };
        out.push((names[1], image(&front, front.pack(0.5, behind))));
    }
    out
}

pub fn wood() -> Vec<u8> {
    const TOP: u32 = 84;
    const ROWS: u32 = 64;
    let shades: Vec<[i32; 3]> = (0..ROWS * SCREEN_W)
        .map(|i| {
            table_at(i % SCREEN_W, TOP + i / SCREEN_W)
                .map(|c| (c * 31.0 / 255.0).round() as i32 * 9 / 32)
        })
        .collect();
    let mut counts = BTreeMap::new();
    for shade in &shades {
        *counts.entry(*shade).or_insert(0u32) += 1;
    }
    let mut palette: Vec<_> = counts.into_iter().collect();
    palette.sort_by_key(|(shade, count)| (std::cmp::Reverse(*count), *shade));
    palette.truncate(16);
    let nearest = |shade: &[i32; 3]| {
        let far = |other: &[i32; 3]| (0..3).map(|c| (shade[c] - other[c]).pow(2)).sum::<i32>();
        (0..palette.len())
            .min_by_key(|i| far(&palette[*i].0))
            .unwrap_or(0) as u8
    };
    let mut out = Vec::new();
    for i in 0..16 {
        let [r, g, b] = palette.get(i).map_or([0; 3], |(shade, _)| *shade);
        out.extend(((r | g << 5 | b << 10) as u16).to_le_bytes());
    }
    for pair in shades.chunks(2) {
        out.push(nearest(&pair[0]) | nearest(&pair[1]) << 4);
    }
    out
}
