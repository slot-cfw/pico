use std::collections::BTreeSet;

use fontdue::{Font, FontSettings};

const OPEN_SANS: &[u8] = include_bytes!("../../../../slot/crates/slot-ui/assets/label.ttf");

pub fn font(px: f32) -> Vec<u8> {
    let codes = (0x20..0x7f)
        .chain(0xa0..=0x24f)
        .chain(0x370..=0x4ff)
        .chain([0x2019, 0x2026, 0x25a1]);
    font_of(px, codes)
}

pub fn font_with(px: f32, letters: &str) -> Vec<u8> {
    let codes: BTreeSet<u32> = letters.chars().map(u32::from).collect();
    font_of(px, codes.into_iter())
}

fn font_of(px: f32, codes: impl Iterator<Item = u32>) -> Vec<u8> {
    let font = Font::from_bytes(OPEN_SANS, FontSettings::default()).expect("label.ttf is a font");
    let line = font
        .horizontal_line_metrics(px)
        .expect("label.ttf has line metrics");
    let baseline = line.ascent.round() as i32;
    let height = baseline + (-line.descent).ceil() as i32;
    let mut records = Vec::new();
    let mut coverage: Vec<u8> = Vec::new();
    let mut count = 0u16;
    for code in codes {
        let letter = char::from_u32(code).expect("codes are letters");
        let (width, rows, left, top, advance, pixels) = if code == 0x25a1 {
            stand_in(px)
        } else if font.lookup_glyph_index(letter) == 0 {
            continue;
        } else {
            let (m, pixels) = font.rasterize(letter, px);
            let top = baseline - (m.ymin + m.height as i32);
            (
                m.width,
                m.height,
                m.xmin,
                top,
                m.advance_width.round() as u8,
                pixels,
            )
        };
        records.extend((code as u16).to_le_bytes());
        records.extend([
            width as u8,
            rows as u8,
            left as i8 as u8,
            top as i8 as u8,
            advance,
            0,
        ]);
        records.extend((coverage.len() as u32).to_le_bytes());
        for pair in pixels.chunks(2) {
            let level =
                |i: usize| pair.get(i).map_or(0, |p| (u16::from(*p) * 15 + 127) / 255) as u8;
            coverage.push(level(0) | level(1) << 4);
        }
        count += 1;
    }
    let mut out = b"SLT1".to_vec();
    for value in [height as u16, baseline as u16, count, 0] {
        out.extend(value.to_le_bytes());
    }
    out.extend(records);
    out.extend(coverage);
    out
}

fn stand_in(px: f32) -> (usize, usize, i32, i32, u8, Vec<u8>) {
    let side = (px * 0.6).round() as usize;
    let edge = |i: usize| i == 0 || i == side - 1;
    let pixels = (0..side * side)
        .map(|i| {
            if edge(i % side) || edge(i / side) {
                255
            } else {
                0
            }
        })
        .collect();
    let top = (px * 1.07).round() as i32 - side as i32;
    (side, side, 1, top, side as u8 + 2, pixels)
}
