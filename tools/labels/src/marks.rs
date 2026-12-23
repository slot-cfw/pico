const FACE_VERSION: u32 = 3;
const ART_VERSION: u32 = 1;

pub fn stamp(len: u64, nanos: u128) -> String {
    format!("{len}@{nanos}")
}

pub fn face(rom: &str, label: &str, shell: &str, tags: &[String]) -> String {
    format!("{FACE_VERSION}|{rom}|{label}|{shell}|{}", tags.join(","))
}

pub fn art(boxed: &str, logo: &str) -> String {
    format!("{ART_VERSION}|{boxed}|{logo}")
}
