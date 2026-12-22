use std::path::PathBuf;

use slot_store::{Cart, Platform};
use slot_ui::{
    cart_backing, cart_face, cart_face_with, cart_interior, gb_shell_of, label_size,
    shows_interior, CartFace, GbShell, DS_LABEL_X, DS_LABEL_Y, GBC_LABEL_X, GBC_LABEL_Y,
    GB_LABEL_X, GB_LABEL_Y, LABEL_X, LABEL_Y,
};

const BACKGROUND: [f32; 3] = [0x1a as f32, 0x1a as f32, 0x1d as f32];
const PAPER: [u8; 4] = [0xe6, 0xe2, 0xd8, 0xff];
const SMALL: (u32, u32) = (96, 72);
const LARGE: (u32, u32) = (208, 128);
const BAYER: [[f32; 4]; 4] = [
    [0.0, 8.0, 2.0, 10.0],
    [12.0, 4.0, 14.0, 6.0],
    [3.0, 11.0, 1.0, 9.0],
    [15.0, 7.0, 13.0, 5.0],
];

type Rect = (u32, u32, u32, u32);

pub fn encode(cart: &Cart) -> Vec<u8> {
    let face = cart_face(cart);
    if cart.platform == Platform::Nds || !shows_interior(cart) {
        return pack(&face, label_rect(cart));
    }
    let mut layers = cart_interior(cart);
    lay_over(&mut layers.rgba, &cart_backing(gb_shell_of(cart)).rgba);
    lay_over(&mut layers.rgba, &face.rgba);
    pack(&layers, label_rect(cart))
}

pub fn encode_plain(platform: Platform) -> Vec<u8> {
    let cart = Cart {
        platform,
        stem: String::new(),
        rom: PathBuf::new(),
        label: None,
        title: String::new(),
        code: String::new(),
        shell: None,
        tags: Vec::new(),
    };
    let (w, h) = label_size(&cart);
    let paper = PAPER.repeat((w * h) as usize);
    pack(&cart_face_with(&cart, Some(paper)), label_rect(&cart))
}

fn label_rect(cart: &Cart) -> Rect {
    let (w, h) = label_size(cart);
    let (x, y) = match (cart.platform, gb_shell_of(cart)) {
        (Platform::Nds, _) => (DS_LABEL_X, DS_LABEL_Y),
        (_, None) => (LABEL_X, LABEL_Y),
        (_, Some(GbShell::Notched)) => (GB_LABEL_X, GB_LABEL_Y),
        (_, Some(GbShell::Rounded)) => (GBC_LABEL_X, GBC_LABEL_Y),
    };
    (x, y, w, h)
}

fn lay_over(under: &mut [u8], over: &[u8]) {
    for (d, s) in under.chunks_exact_mut(4).zip(over.chunks_exact(4)) {
        let top = f32::from(s[3]) / 255.0;
        let rest = f32::from(d[3]) / 255.0 * (1.0 - top);
        let alpha = top + rest;
        if alpha == 0.0 {
            continue;
        }
        for c in 0..3 {
            d[c] = ((f32::from(s[c]) * top + f32::from(d[c]) * rest) / alpha).round() as u8;
        }
        d[3] = (alpha * 255.0).round() as u8;
    }
}

fn fit(w: u32, h: u32, room: (u32, u32)) -> (u32, u32) {
    let scale = (room.0 as f32 / w as f32).min(room.1 as f32 / h as f32);
    let size = |n: u32, most: u32| ((n as f32 * scale).round() as u32).min(most);
    (size(w, room.0), size(h, room.1))
}

fn pack(face: &CartFace, label: Rect) -> Vec<u8> {
    let small = fit(face.w, face.h, SMALL);
    let large = fit(face.w, face.h, LARGE);
    let mut header = vec![small.0, small.1, large.0, large.1];
    for size in [small, large] {
        let across = |n: u32| (n * size.0 + face.w / 2) / face.w;
        let down = |n: u32| (n * size.1 + face.h / 2) / face.h;
        let (x, y) = (across(label.0), down(label.1));
        header.extend([
            x,
            y,
            across(label.0 + label.2) - x,
            down(label.1 + label.3) - y,
        ]);
    }
    let mut out = b"SLF1".to_vec();
    for value in header {
        out.extend((value as u16).to_le_bytes());
    }
    for size in [small, large] {
        for pixel in shrink(face, size) {
            out.extend(pixel.to_le_bytes());
        }
    }
    out
}

fn shrink(face: &CartFace, (w, h): (u32, u32)) -> Vec<u16> {
    let mut out = Vec::with_capacity((w * h) as usize);
    for y in 0..h {
        for x in 0..w {
            let (colour, alpha) = average(face, (x, w), (y, h));
            if alpha < 0.5 {
                out.push(0);
                continue;
            }
            let lift = (BAYER[(y % 4) as usize][(x % 4) as usize] + 0.5) / 16.0;
            let mut pixel = 0x8000;
            for c in 0..3 {
                let value = colour[c] + BACKGROUND[c] * (1.0 - alpha);
                let level = (value * 31.0 / 255.0 + lift).floor().clamp(0.0, 31.0) as u16;
                pixel |= level << (5 * c);
            }
            out.push(pixel);
        }
    }
    out
}

fn average(face: &CartFace, x: (u32, u32), y: (u32, u32)) -> ([f32; 3], f32) {
    let mut colour = [0.0; 3];
    let mut alpha = 0.0;
    let mut area = 0.0;
    for (row, tall) in spans(y, face.h) {
        for (column, wide) in spans(x, face.w) {
            let at = ((row * face.w + column) * 4) as usize;
            let px = &face.rgba[at..at + 4];
            let weight = wide * tall;
            let cover = weight * f32::from(px[3]) / 255.0;
            for c in 0..3 {
                colour[c] += f32::from(px[c]) * cover;
            }
            alpha += cover;
            area += weight;
        }
    }
    (colour.map(|c| c / area), alpha / area)
}

fn spans((at, count): (u32, u32), size: u32) -> impl Iterator<Item = (u32, f32)> {
    let step = size as f32 / count as f32;
    let start = at as f32 * step;
    let end = (start + step).min(size as f32);
    (start as u32..(end.ceil() as u32).min(size)).map(move |i| {
        let covered = end.min(i as f32 + 1.0) - start.max(i as f32);
        (i, covered.max(0.0))
    })
}
