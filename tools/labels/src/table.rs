use std::sync::OnceLock;

use slot_ui::SLOT_WALLPAPER_PNG;

use crate::picture::Picture;

pub const SCALE: f32 = 0.4;
pub const SCREEN_W: u32 = 256;
pub const SCREEN_H: u32 = 192;
pub const SLOT_H: u32 = 23;
pub const WIDE: u32 = 288;
pub const EDGE: u32 = (WIDE - SCREEN_W) / 2;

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
