const BAYER: [[f32; 4]; 4] = [
    [0.0, 8.0, 2.0, 10.0],
    [12.0, 4.0, 14.0, 6.0],
    [3.0, 11.0, 1.0, 9.0],
    [15.0, 7.0, 13.0, 5.0],
];

pub struct Picture {
    pub w: u32,
    pub h: u32,
    pub rgba: Vec<u8>,
}

impl Picture {
    pub fn scaled(&self, w: u32, h: u32) -> Picture {
        let mut rgba = Vec::with_capacity((w * h * 4) as usize);
        for y in 0..h {
            for x in 0..w {
                rgba.extend(self.average((x, w), (y, h)));
            }
        }
        Picture { w, h, rgba }
    }

    pub fn crop(&self, x: u32, w: u32) -> Picture {
        let mut rgba = Vec::with_capacity((w * self.h * 4) as usize);
        for y in 0..self.h {
            let at = ((y * self.w + x) * 4) as usize;
            rgba.extend(&self.rgba[at..at + (w * 4) as usize]);
        }
        Picture { w, h: self.h, rgba }
    }

    pub fn trimmed(&self) -> Option<Picture> {
        let seen = |x: u32, y: u32| self.rgba[((y * self.w + x) * 4 + 3) as usize] > 8;
        let rows: Vec<u32> = (0..self.h)
            .filter(|&y| (0..self.w).any(|x| seen(x, y)))
            .collect();
        let columns: Vec<u32> = (0..self.w)
            .filter(|&x| (0..self.h).any(|y| seen(x, y)))
            .collect();
        let (top, bottom) = (*rows.first()?, *rows.last()?);
        let (left, right) = (*columns.first()?, *columns.last()?);
        let wide = self.crop(left, right - left + 1);
        let row = (wide.w * 4) as usize;
        Some(Picture {
            w: wide.w,
            h: bottom - top + 1,
            rgba: wide.rgba[top as usize * row..(bottom as usize + 1) * row].to_vec(),
        })
    }

    pub fn lay_over(&mut self, over: &Picture) {
        for (d, s) in self.rgba.chunks_exact_mut(4).zip(over.rgba.chunks_exact(4)) {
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

    pub fn pack(&self, least: f32, under: impl Fn(u32, u32) -> [f32; 3]) -> Vec<u8> {
        let mut out = Vec::with_capacity((self.w * self.h * 2) as usize);
        for y in 0..self.h {
            for x in 0..self.w {
                let at = ((y * self.w + x) * 4) as usize;
                let px = &self.rgba[at..at + 4];
                let alpha = f32::from(px[3]) / 255.0;
                let mut pixel = 0u16;
                if alpha >= least {
                    let lift = (BAYER[(y % 4) as usize][(x % 4) as usize] + 0.5) / 16.0;
                    let ground = under(x, y);
                    pixel = 0x8000;
                    for c in 0..3 {
                        let value = f32::from(px[c]) * alpha + ground[c] * (1.0 - alpha);
                        let level = (value * 31.0 / 255.0 + lift).floor().clamp(0.0, 31.0);
                        pixel |= (level as u16) << (5 * c);
                    }
                }
                out.extend(pixel.to_le_bytes());
            }
        }
        out
    }

    fn average(&self, x: (u32, u32), y: (u32, u32)) -> [u8; 4] {
        let mut colour = [0.0; 3];
        let (mut alpha, mut area) = (0.0, 0.0);
        for (row, tall) in spans(y, self.h) {
            for (column, wide) in spans(x, self.w) {
                let at = ((row * self.w + column) * 4) as usize;
                let px = &self.rgba[at..at + 4];
                let cover = wide * tall * f32::from(px[3]) / 255.0;
                for c in 0..3 {
                    colour[c] += f32::from(px[c]) * cover;
                }
                alpha += cover;
                area += wide * tall;
            }
        }
        if alpha <= 0.0 {
            return [0; 4];
        }
        let [r, g, b] = colour.map(|c| (c / alpha).round() as u8);
        [r, g, b, (alpha / area * 255.0).round() as u8]
    }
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
