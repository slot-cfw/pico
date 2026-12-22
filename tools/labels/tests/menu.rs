use std::collections::BTreeSet;
use std::fs;

fn letters(font: &[u8]) -> BTreeSet<char> {
    let count = u16::from_le_bytes([font[8], font[9]]) as usize;
    (0..count)
        .map(|i| u16::from_le_bytes([font[12 + i * 12], font[13 + i * 12]]))
        .map(|code| char::from_u32(u32::from(code)).unwrap())
        .collect()
}

#[test]
fn menu_files_hold_only_what_the_menu_needs() {
    let dir = std::env::temp_dir().join(format!("labels-menu-{}", std::process::id()));
    labels::write_menu(&dir).unwrap();
    let read = |name: &str| fs::read(dir.join(name)).unwrap();
    let (tiny, small, wood) = (
        read("menu_tiny.bin"),
        read("menu_small.bin"),
        read("menu_wood.bin"),
    );
    fs::remove_dir_all(&dir).unwrap();
    for letter in "CONFIRM TO OVERWRITE STATE EXIT GAME CAN'T 1234".chars() {
        assert!(letters(&small).contains(&letter), "{letter}");
    }
    for letter in "JAN FEB SEP 0123456789: Do not turn the console off.".chars() {
        assert!(letters(&tiny).contains(&letter), "{letter}");
    }
    assert!(!letters(&small).contains(&'~') && !letters(&tiny).contains(&'~'));
    assert_eq!(wood.len(), 32 + 256 * 64 / 2);
    let size = tiny.len() + small.len() + wood.len();
    assert!(size < 16 * 1024, "{size}");
}

#[test]
fn dark_wood_has_no_tint_that_stands_out() {
    let dir = std::env::temp_dir().join(format!("labels-wood-{}", std::process::id()));
    labels::write_menu(&dir).unwrap();
    let wood = fs::read(dir.join("menu_wood.bin")).unwrap();
    fs::remove_dir_all(&dir).unwrap();
    let mut shades = BTreeSet::new();
    for pixel in wood[32..].iter().flat_map(|b| [b & 15, b >> 4]) {
        let at = usize::from(pixel) * 2;
        let color = u16::from_le_bytes([wood[at], wood[at + 1]]);
        let (r, g, b) = (color & 31, color >> 5 & 31, color >> 10 & 31);
        assert!(r == g && g == b, "{r} {g} {b}");
        shades.insert(r);
    }
    assert!(shades.len() > 2, "{shades:?}");
}
