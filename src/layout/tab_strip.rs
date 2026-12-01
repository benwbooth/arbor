//! arbor: the tab strip of a tab group: one tab per window with its title, the shown one
//! highlighted, along the top of the group (like browser or macOS window tabs). Click a tab to
//! show it. Replaces niri's thin tab indicator in the dock tree, which sat outside the group
//! and had no titles (with no gaps between windows it was off screen).

use std::cell::RefCell;

use std::f64::consts::PI;

use arbor_config::{Color, CornerRadius, TitleBars};
use pangocairo::cairo::{self, ImageSurface};
use pangocairo::pango::{Alignment, EllipsizeMode, FontDescription};
use smithay::backend::allocator::Fourcc;
use smithay::backend::renderer::element::Kind;
use smithay::backend::renderer::gles::GlesTexture;
use smithay::utils::{Logical, Point, Size, Transform};

use crate::render_helpers::memory::MemoryBuffer;
use crate::render_helpers::primary_gpu_texture::PrimaryGpuTextureRenderElement;
use crate::render_helpers::renderer::ArborRenderer;
use crate::render_helpers::texture::{TextureBuffer, TextureRenderElement};
use crate::utils::to_physical_precise_round;

/// Height of the strip, logical px.
pub const TAB_STRIP_HEIGHT: f64 = 30.;

const FONT: &str = "Inter, sans 12";

#[derive(Debug, Clone, PartialEq)]
struct Key {
    size: Size<i32, smithay::utils::Physical>,
    scale: f64,
    titles: Vec<String>,
    active: usize,
    is_active: bool,
    config: TitleBars,
    radius: CornerRadius,
}

/// A tab strip's cached rendering.
#[derive(Default)]
pub struct TabStrip {
    key: Option<Key>,
    buffer: Option<MemoryBuffer>,
    texture: RefCell<Option<TextureBuffer<GlesTexture>>>,
}

impl std::fmt::Debug for TabStrip {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        f.debug_struct("TabStrip")
            .field("key", &self.key)
            .finish_non_exhaustive()
    }
}

/// The tab under `x` (relative to the strip's left edge) for a strip `width` wide.
pub fn hit(width: f64, count: usize, x: f64) -> Option<usize> {
    if count == 0 || width <= 0. || x < 0. || x >= width {
        return None;
    }
    Some(((x / width * count as f64) as usize).min(count - 1))
}

impl TabStrip {
    /// Re-renders the strip if anything it shows changed.
    pub fn update(
        &mut self,
        width: f64,
        scale: f64,
        titles: Vec<String>,
        active: usize,
        is_active: bool,
        config: TitleBars,
        radius: CornerRadius,
    ) {
        let size = Size::from((
            to_physical_precise_round::<i32>(scale, width),
            to_physical_precise_round::<i32>(scale, TAB_STRIP_HEIGHT),
        ));
        let key = Key {
            size,
            scale,
            titles,
            active,
            is_active,
            config,
            radius,
        };
        if self.key.as_ref() == Some(&key) {
            return;
        }
        self.buffer = if size.w > 0 && size.h > 0 && !key.titles.is_empty() {
            match draw(&key) {
                Ok(buffer) => Some(buffer),
                Err(err) => {
                    warn!("error drawing tab strip: {err:?}");
                    None
                }
            }
        } else {
            None
        };
        self.texture.borrow_mut().take();
        self.key = Some(key);
    }

    pub fn render<R: ArborRenderer>(
        &self,
        renderer: &mut R,
        location: Point<f64, Logical>,
    ) -> Option<PrimaryGpuTextureRenderElement> {
        let buffer = self.buffer.as_ref()?;
        let mut texture = self.texture.borrow_mut();
        if texture.is_none() {
            match TextureBuffer::from_memory_buffer(renderer.as_gles_renderer(), buffer) {
                Ok(buffer) => *texture = Some(buffer),
                Err(err) => {
                    warn!("error uploading tab strip texture: {err:?}");
                    return None;
                }
            }
        }
        let elem = TextureRenderElement::from_texture_buffer(
            texture.clone()?,
            location,
            1.,
            None,
            None,
            Kind::Unspecified,
        );
        Some(PrimaryGpuTextureRenderElement(elem))
    }
}

fn set_color(cr: &cairo::Context, color: Color, alpha: f64) {
    let [r, g, b, a] = color.to_array_unpremul();
    cr.set_source_rgba(r.into(), g.into(), b.into(), f64::from(a) * alpha);
}

fn draw(key: &Key) -> anyhow::Result<MemoryBuffer> {
    let _span = tracy_client::span!("tab_strip::draw");

    let s = key.scale;
    let (w, h) = (key.size.w, key.size.h);
    let (wf, hf) = (f64::from(w), f64::from(h));
    let surface = ImageSurface::create(cairo::Format::ARgb32, w, h)?;
    let cr = cairo::Context::new(&surface)?;
    let config = &key.config;

    // The window's rounded top corners belong to the strip (the title bar under it is
    // square): clip everything to them.
    let rtl = (f64::from(key.radius.top_left) * s).min(hf).min(wf / 2.);
    let rtr = (f64::from(key.radius.top_right) * s).min(hf).min(wf / 2.);
    cr.new_path();
    cr.move_to(0., hf);
    cr.line_to(0., rtl);
    if rtl > 0. {
        cr.arc(rtl, rtl, rtl, PI, 1.5 * PI);
    }
    cr.line_to(wf - rtr, 0.);
    if rtr > 0. {
        cr.arc(wf - rtr, rtr, rtr, 1.5 * PI, 2. * PI);
    }
    cr.line_to(wf, hf);
    cr.close_path();
    cr.clip();

    // The strip: the inactive title bar colour.
    set_color(&cr, config.inactive_color, 1.);
    cr.rectangle(0., 0., wf, hf);
    cr.fill()?;

    let n = key.titles.len();
    let tab_w = wf / n as f64;
    let mut font = FontDescription::from_string(FONT);
    font.set_absolute_size(to_physical_precise_round(s, font.size()));

    for (idx, title) in key.titles.iter().enumerate() {
        let x0 = (tab_w * idx as f64).round();
        let x1 = (tab_w * (idx + 1) as f64).round();
        let shown = idx == key.active;
        if shown {
            // The shown tab: the active title bar colour, with an accent line on top.
            set_color(&cr, config.active_color, 1.);
            cr.rectangle(x0, 0., x1 - x0, hf);
            cr.fill()?;
            if key.is_active {
                cr.set_source_rgba(0.24, 0.68, 0.91, 1.);
                cr.rectangle(x0, 0., x1 - x0, (2. * s).round());
                cr.fill()?;
            }
        } else if idx > 0 && idx != key.active + 1 {
            // A thin separator between two unshown tabs.
            set_color(&cr, config.inactive_text_color, 0.35);
            let sx = x0.round() + 0.5;
            cr.set_line_width(1.);
            cr.move_to(sx, (7. * s).round());
            cr.line_to(sx, hf - (7. * s).round());
            cr.stroke()?;
        }

        let pad = (12. * s).round();
        let text_w = x1 - x0 - pad * 2.;
        if text_w > 4. && !title.is_empty() {
            let layout = pangocairo::functions::create_layout(&cr);
            layout.context().set_round_glyph_positions(false);
            layout.set_font_description(Some(&font));
            layout.set_alignment(Alignment::Center);
            layout.set_ellipsize(EllipsizeMode::End);
            layout.set_width((text_w * f64::from(pangocairo::pango::SCALE)) as i32);
            layout.set_single_paragraph_mode(true);
            layout.set_text(title);
            let (_, text_h) = layout.pixel_size();
            cr.move_to(x0 + pad, ((hf - f64::from(text_h)) / 2.).round());
            let color = if shown {
                config.active_text_color
            } else {
                config.inactive_text_color
            };
            set_color(&cr, color, 1.);
            pangocairo::functions::show_layout(&cr, &layout);
        }
    }

    drop(cr);
    let data = surface.take_data().unwrap();
    Ok(MemoryBuffer::new(
        data.to_vec(),
        Fourcc::Argb8888,
        (w, h),
        s,
        Transform::Normal,
    ))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn hit_divides_the_width() {
        assert_eq!(hit(300., 3, 10.), Some(0));
        assert_eq!(hit(300., 3, 150.), Some(1));
        assert_eq!(hit(300., 3, 299.), Some(2));
        assert_eq!(hit(300., 3, 300.), None);
        assert_eq!(hit(300., 3, -1.), None);
        assert_eq!(hit(300., 0, 10.), None);
    }
}
