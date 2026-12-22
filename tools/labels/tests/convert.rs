use std::collections::BTreeMap;
use std::fs;
use std::path::{Path, PathBuf};
use std::time::SystemTime;

use labels::{convert, font, write_assets};
use tempfile::TempDir;

const SIZES: [(&str, &str, [u16; 4]); 4] = [
    ("NDS", "nds", [68, 72, 121, 128]),
    ("GBA", "gba", [96, 57, 208, 122]),
    ("GBC", "gbc", [67, 72, 119, 128]),
    ("GB", "gb", [67, 72, 119, 128]),
];

fn put(root: &Path, name: &str, data: &[u8]) {
    let path = root.join(name);
    fs::create_dir_all(path.parent().unwrap()).unwrap();
    fs::write(path, data).unwrap();
}

fn picture(colour: [u8; 3]) -> Vec<u8> {
    let mut out = Vec::new();
    let mut encoder = png::Encoder::new(&mut out, 40, 30);
    encoder.set_color(png::ColorType::Rgb);
    encoder.set_depth(png::BitDepth::Eight);
    let mut writer = encoder.write_header().unwrap();
    writer.write_image_data(&colour.repeat(40 * 30)).unwrap();
    writer.finish().unwrap();
    out
}

fn card() -> TempDir {
    let card = tempfile::tempdir().unwrap();
    for (folder, extension, _) in SIZES {
        put(
            card.path(),
            &format!("Games/{folder}/Game.{extension}"),
            &[0; 1024],
        );
    }
    card
}

fn face(card: &TempDir, folder: &str) -> Vec<u8> {
    fs::read(card.path().join(format!("_slot/labels/{folder}/Game.slf"))).unwrap()
}

fn half(data: &[u8], index: usize) -> u16 {
    u16::from_le_bytes([data[index], data[index + 1]])
}

fn header(data: &[u8]) -> Vec<u16> {
    (0..12).map(|i| half(data, 4 + i * 2)).collect()
}

fn large_pixel(data: &[u8], x: u16, y: u16) -> [u16; 3] {
    let h = header(data);
    let small = usize::from(h[0]) * usize::from(h[1]);
    let at = small + usize::from(y) * usize::from(h[2]) + usize::from(x);
    let px = half(data, 28 + at * 2);
    assert_eq!(px >> 15, 1);
    [px & 31, px >> 5 & 31, px >> 10 & 31]
}

fn label_centre(data: &[u8]) -> [u16; 3] {
    let h = header(data);
    large_pixel(data, h[8] + h[10] / 2, h[9] + h[11] / 2)
}

fn snapshot(dir: &Path, out: &mut BTreeMap<PathBuf, (Vec<u8>, SystemTime)>) {
    for entry in fs::read_dir(dir).unwrap() {
        let path = entry.unwrap().path();
        if path.ends_with("_slot") {
            continue;
        }
        if path.is_dir() {
            snapshot(&path, out);
        } else {
            let time = fs::metadata(&path).unwrap().modified().unwrap();
            out.insert(path.clone(), (fs::read(&path).unwrap(), time));
        }
    }
}

#[test]
fn sizes_match_the_table() {
    let card = card();
    let summary = convert(card.path(), false).unwrap();
    assert_eq!(summary.written, 4);
    assert!(summary.failed.is_empty());
    for (folder, _, size) in SIZES {
        let data = face(&card, folder);
        assert_eq!(&data[..4], b"SLF1");
        let h = header(&data);
        assert_eq!(h[..4], size, "{folder}");
        let pixels = usize::from(h[0]) * usize::from(h[1]) + usize::from(h[2]) * usize::from(h[3]);
        assert_eq!(data.len(), 28 + 2 * pixels);
        assert!(h[4] + h[6] <= h[0] && h[5] + h[7] <= h[1]);
        assert!(h[8] + h[10] <= h[2] && h[9] + h[11] <= h[3]);
    }
}

#[test]
fn label_colors_reach_the_face() {
    let card = card();
    for (folder, _, _) in SIZES {
        put(
            card.path(),
            &format!("Labels/{folder}/game.png"),
            &picture([255, 0, 0]),
        );
    }
    convert(card.path(), false).unwrap();
    for (folder, _, _) in SIZES {
        assert_eq!(label_centre(&face(&card, folder)), [31, 0, 0], "{folder}");
    }
}

#[test]
fn corners_are_see_through() {
    let card = card();
    convert(card.path(), false).unwrap();
    for (folder, _, _) in SIZES {
        assert_eq!(half(&face(&card, folder), 28) >> 15, 0, "{folder}");
    }
}

#[test]
fn shell_color_is_used() {
    let card = card();
    put(
        card.path(),
        "Labels/cart_shell.txt",
        b"Game = auto 00ff00 solid\n",
    );
    convert(card.path(), false).unwrap();
    let data = face(&card, "GBA");
    let [r, g, b] = large_pixel(&data, 12, header(&data)[3] / 2);
    assert!(g > r + 8 && g > b + 8, "{r} {g} {b}");
}

#[test]
fn second_run_writes_only_what_changed() {
    let card = card();
    put(card.path(), "Labels/GB/Game.png", &picture([0, 0, 255]));
    convert(card.path(), false).unwrap();
    let again = convert(card.path(), false).unwrap();
    assert_eq!((again.written, again.current), (0, 4));

    put(card.path(), "Labels/GB/Game.png", &picture([255, 0, 0]));
    fs::File::options()
        .write(true)
        .open(card.path().join("Labels/GB/Game.png"))
        .unwrap()
        .set_modified(SystemTime::UNIX_EPOCH)
        .unwrap();
    assert_eq!(convert(card.path(), false).unwrap().written, 1);
    assert_eq!(label_centre(&face(&card, "GB")), [31, 0, 0]);

    fs::remove_file(card.path().join("Labels/GB/Game.png")).unwrap();
    assert_eq!(convert(card.path(), false).unwrap().written, 1);
    assert_ne!(label_centre(&face(&card, "GB")), [31, 0, 0]);

    fs::remove_file(card.path().join("_slot/labels/GBA/Game.slf")).unwrap();
    assert_eq!(convert(card.path(), false).unwrap().written, 1);
    assert_eq!(convert(card.path(), true).unwrap().written, 4);
}

#[test]
fn only_writes_to_our_folder() {
    let card = card();
    put(card.path(), "Labels/GB/Game.png", &picture([0, 0, 255]));
    let (mut before, mut after) = (BTreeMap::new(), BTreeMap::new());
    snapshot(card.path(), &mut before);
    convert(card.path(), false).unwrap();
    snapshot(card.path(), &mut after);
    assert!(before == after);
}

#[test]
fn one_bad_label_does_not_stop_the_rest() {
    let card = card();
    put(card.path(), "Labels/GBA/Game.png", b"not a picture");
    let summary = convert(card.path(), false).unwrap();
    assert_eq!(summary.written, 4);
    assert_eq!(header(&face(&card, "GBA"))[2], 208);
}

#[test]
fn one_blocked_face_does_not_stop_the_rest() {
    let card = card();
    fs::create_dir_all(card.path().join("_slot/labels/GBA/Game.slf/in the way")).unwrap();
    let summary = convert(card.path(), false).unwrap();
    assert_eq!(summary.written, 3);
    assert_eq!(summary.failed.len(), 1);
}

#[test]
fn font_is_sorted_and_complete() {
    for px in [12.0, 16.0] {
        let data = font(px);
        assert_eq!(&data[..4], b"SLT1");
        let count = usize::from(half(&data, 8));
        let codes: Vec<u16> = (0..count).map(|i| half(&data, 12 + i * 12)).collect();
        assert!(codes.windows(2).all(|w| w[0] < w[1]));
        for code in [0x20, 0x41, 0xe9, 0x2019, 0x2026, 0x25a1] {
            assert!(codes.contains(&code), "{code:x}");
        }
        let pixels = 12 + count * 12;
        for i in 0..count {
            let at = 12 + i * 12;
            let size = (usize::from(data[at + 2]) * usize::from(data[at + 3])).div_ceil(2);
            let offset = u32::from_le_bytes(data[at + 8..at + 12].try_into().unwrap()) as usize;
            assert!(pixels + offset + size <= data.len());
        }
    }
}

#[test]
fn assets_fit_their_budget() {
    let dir = tempfile::tempdir().unwrap();
    write_assets(dir.path()).unwrap();
    let mut names = Vec::new();
    let mut total = 0;
    for entry in fs::read_dir(dir.path()).unwrap() {
        let entry = entry.unwrap();
        names.push(entry.file_name().into_string().unwrap());
        total += entry.metadata().unwrap().len();
    }
    names.sort();
    assert_eq!(
        names,
        [
            "font_large.bin",
            "font_small.bin",
            "plain_gb.bin",
            "plain_gba.bin",
            "plain_gbc.bin",
            "plain_nds.bin"
        ]
    );
    assert!(total < 400 * 1024, "{total}");
}
