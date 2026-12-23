use slot_ui::{ds_slot_back, ds_slot_front, slot_back, slot_front};

use crate::picture::Picture;
use crate::table::{table, table_at, EDGE, SCREEN_H, SCREEN_W, SLOT_H, WIDE};

const SOURCE_SLOT: (u32, u32) = (720, 58);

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
