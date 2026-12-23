use std::path::PathBuf;

use crate::picture::Picture;
use crate::table::{table_mean, SCALE};
use slot_store::{Cart, Platform};
use slot_ui::{
    cart_backing, cart_face, cart_face_with, cart_interior, gb_shell_of, label_size,
    shows_interior, CartFace, GbShell, DS_LABEL_X, DS_LABEL_Y, GBC_LABEL_X, GBC_LABEL_Y,
    GB_LABEL_X, GB_LABEL_Y, LABEL_X, LABEL_Y,
};

const PAPER: [u8; 4] = [0xe6, 0xe2, 0xd8, 0xff];
const SIDE: f32 = 0.78;

type Rect = (u32, u32, u32, u32);

pub fn encode(cart: &Cart) -> Vec<u8> {
    let face = picture(cart_face(cart));
    if cart.platform == Platform::Nds || !shows_interior(cart) {
        return pack(&face, label_rect(cart));
    }
    let mut layers = picture(cart_interior(cart));
    layers.lay_over(&picture(cart_backing(gb_shell_of(cart))));
    layers.lay_over(&face);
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
    pack(
        &picture(cart_face_with(&cart, Some(paper))),
        label_rect(&cart),
    )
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

fn picture(face: CartFace) -> Picture {
    Picture {
        w: face.w,
        h: face.h,
        rgba: face.rgba,
    }
}

fn pack(face: &Picture, label: Rect) -> Vec<u8> {
    let size = |scale: f32| {
        let along = |n: u32| (n as f32 * scale).round() as u32;
        (along(face.w), along(face.h))
    };
    let (side, middle) = (size(SCALE * SIDE), size(SCALE));
    let mut header = vec![side.0, side.1, middle.0, middle.1];
    for size in [side, middle] {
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
    let mut out = b"SLF2".to_vec();
    for value in header {
        out.extend((value as u16).to_le_bytes());
    }
    for (w, h) in [side, middle] {
        out.extend(face.scaled(w, h).pack(0.5, |_, _| table_mean()));
    }
    out
}
