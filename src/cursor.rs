use std::cell::RefCell;
use std::collections::HashMap;
use std::env;
use std::fs::File;
use std::io::Read;
use std::rc::Rc;

use anyhow::{anyhow, Context};
use smithay::backend::allocator::Fourcc;
use smithay::backend::renderer::element::memory::MemoryRenderBuffer;
use smithay::input::pointer::{CursorIcon, CursorImageStatus, CursorImageSurfaceData};
use smithay::reexports::wayland_server::protocol::wl_surface::WlSurface;
use smithay::utils::{IsAlive, Logical, Physical, Point, Transform};
use smithay::wayland::compositor::with_states;
use xcursor::parser::{parse_xcursor, Image};
use xcursor::CursorTheme;

/// Fallback xcursor themes tried when the requested theme is missing or incomplete.
const FALLBACK_THEMES: &[&str] = &["Adwaita", "default", "macOS", "breeze_cursors"];

/// Some default looking `left_ptr` icon.
static FALLBACK_CURSOR_DATA: &[u8] = include_bytes!("../resources/cursor.rgba");

type XCursorCache = HashMap<(CursorIcon, i32), Option<Rc<XCursor>>>;

pub struct CursorManager {
    theme_name: String,
    theme: CursorTheme,
    fallback_themes: Vec<CursorTheme>,
    size: u8,
    current_cursor: CursorImageStatus,
    named_cursor_cache: RefCell<XCursorCache>,
}

impl CursorManager {
    pub fn new(theme: &str, size: u8) -> Self {
        let (resolved_name, theme) = Self::resolve_theme(theme);
        Self::ensure_env(&resolved_name, size);
        let fallback_themes = Self::load_fallback_themes(&resolved_name);

        Self {
            theme_name: resolved_name,
            theme,
            fallback_themes,
            size,
            current_cursor: CursorImageStatus::default_named(),
            named_cursor_cache: Default::default(),
        }
    }

    /// Reload the cursor theme.
    pub fn reload(&mut self, theme: &str, size: u8) {
        let (resolved_name, theme) = Self::resolve_theme(theme);
        Self::ensure_env(&resolved_name, size);
        self.fallback_themes = Self::load_fallback_themes(&resolved_name);
        self.theme_name = resolved_name;
        self.theme = theme;
        self.size = size;
        self.named_cursor_cache.get_mut().clear();
    }

    /// The resolved active xcursor theme name.
    pub fn theme_name(&self) -> &str {
        &self.theme_name
    }

    fn theme_has_icon(theme: &CursorTheme, icon: CursorIcon) -> bool {
        theme.load_icon(icon.name()).is_some()
            || icon
                .alt_names()
                .iter()
                .any(|name| theme.load_icon(name).is_some())
    }

    /// Resolve `requested` to a working `CursorTheme`.
    ///
    /// If `requested` cannot locate `CursorIcon::Default` (for example when the configured theme
    /// is not installed), warn once and fall back to the first installed theme in
    /// `FALLBACK_THEMES`. If no fallback theme exists on the system, return `requested` as-is.
    fn resolve_theme(requested: &str) -> (String, CursorTheme) {
        let primary = CursorTheme::load(requested);
        if Self::theme_has_icon(&primary, CursorIcon::Default) {
            return (requested.to_string(), primary);
        }

        for &fallback in FALLBACK_THEMES {
            if fallback == requested {
                continue;
            }
            let candidate = CursorTheme::load(fallback);
            if Self::theme_has_icon(&candidate, CursorIcon::Default) {
                warn!(
                    "xcursor theme \"{requested}\" could not resolve default cursor; falling back to \"{fallback}\""
                );
                return (fallback.to_string(), candidate);
            }
        }

        warn!(
            "xcursor theme \"{requested}\" could not resolve default cursor and no fallback theme was found"
        );
        (requested.to_string(), primary)
    }

    /// Pre-load installed fallback themes (excluding `active_theme`) for per-icon fallback when
    /// the active theme is incomplete.
    fn load_fallback_themes(active_theme: &str) -> Vec<CursorTheme> {
        FALLBACK_THEMES
            .iter()
            .copied()
            .filter(|&name| name != active_theme)
            .map(CursorTheme::load)
            .filter(|theme| Self::theme_has_icon(theme, CursorIcon::Default))
            .collect()
    }

    /// Checks if the cursor WlSurface is alive, and if not, cleans it up.
    pub fn check_cursor_image_surface_alive(&mut self) {
        if let CursorImageStatus::Surface(surface) = &self.current_cursor {
            if !surface.alive() {
                self.current_cursor = CursorImageStatus::default_named();
            }
        }
    }

    /// Get the current rendering cursor.
    pub fn get_render_cursor(&self, scale: i32) -> RenderCursor {
        match self.current_cursor.clone() {
            CursorImageStatus::Hidden => RenderCursor::Hidden,
            CursorImageStatus::Surface(surface) => {
                let hotspot = with_states(&surface, |states| {
                    states
                        .data_map
                        .get::<CursorImageSurfaceData>()
                        .unwrap()
                        .lock()
                        .unwrap()
                        .hotspot
                });

                RenderCursor::Surface { hotspot, surface }
            }
            CursorImageStatus::Named(icon) => self.get_render_cursor_named(icon, scale),
        }
    }

    fn get_render_cursor_named(&self, icon: CursorIcon, scale: i32) -> RenderCursor {
        self.get_cursor_with_name(icon, scale)
            .map(|cursor| RenderCursor::Named {
                icon,
                scale,
                cursor,
            })
            .unwrap_or_else(|| RenderCursor::Named {
                icon: Default::default(),
                scale,
                cursor: self.get_default_cursor(scale),
            })
    }

    pub fn is_current_cursor_animated(&self, scale: i32) -> bool {
        match &self.current_cursor {
            CursorImageStatus::Hidden => false,
            CursorImageStatus::Surface(_) => false,
            CursorImageStatus::Named(icon) => self
                .get_cursor_with_name(*icon, scale)
                .unwrap_or_else(|| self.get_default_cursor(scale))
                .is_animated_cursor(),
        }
    }

    /// Get named cursor for the given `icon` and `scale`.
    pub fn get_cursor_with_name(&self, icon: CursorIcon, scale: i32) -> Option<Rc<XCursor>> {
        self.named_cursor_cache
            .borrow_mut()
            .entry((icon, scale))
            .or_insert_with_key(|(icon, scale)| {
                let size = self.size as i32 * scale;
                let mut cursor = Self::load_icon_from_theme(&self.theme, *icon, size);

                // If the active theme is incomplete and missing this specific icon, try fallback
                // themes before giving up so resize/pointer/text cursors don't degrade to an arrow.
                if cursor.is_err() {
                    for fallback in &self.fallback_themes {
                        if let Ok(loaded) = Self::load_icon_from_theme(fallback, *icon, size) {
                            debug!(
                                "xcursor {}@{size} missing from theme \"{}\"; loaded from fallback theme",
                                icon.name(),
                                self.theme_name
                            );
                            cursor = Ok(loaded);
                            break;
                        }
                    }
                }

                if let Err(err) = &cursor {
                    warn!("error loading xcursor {}@{size}: {err:?}", icon.name());
                }

                // The default cursor must always have a fallback.
                if *icon == CursorIcon::Default && cursor.is_err() {
                    cursor = Ok(Self::fallback_cursor());
                }

                cursor.ok().map(Rc::new)
            })
            .clone()
    }

    /// Try loading `icon` (primary name, then alternative names) from a single `CursorTheme`.
    fn load_icon_from_theme(
        theme: &CursorTheme,
        icon: CursorIcon,
        size: i32,
    ) -> anyhow::Result<XCursor> {
        let mut cursor = Self::load_xcursor(theme, icon.name(), size);

        // Check alternative names to account for non-compliant themes.
        if cursor.is_err() {
            for name in icon.alt_names() {
                let alt = Self::load_xcursor(theme, name, size);
                if alt.is_ok() {
                    cursor = alt;
                    break;
                }
            }
        }

        cursor
    }

    /// Get default cursor.
    pub fn get_default_cursor(&self, scale: i32) -> Rc<XCursor> {
        // The default cursor always has a fallback.
        self.get_cursor_with_name(CursorIcon::Default, scale)
            .unwrap()
    }

    /// Currently used cursor_image as a cursor provider.
    pub fn cursor_image(&self) -> &CursorImageStatus {
        &self.current_cursor
    }

    /// Set new cursor image provider.
    pub fn set_cursor_image(&mut self, cursor: CursorImageStatus) {
        self.current_cursor = cursor;
    }

    /// Load the cursor with the given `name` from the file system picking the closest
    /// one to the given `size`.
    fn load_xcursor(theme: &CursorTheme, name: &str, size: i32) -> anyhow::Result<XCursor> {
        let _span = tracy_client::span!("load_xcursor");

        let path = theme
            .load_icon(name)
            .ok_or_else(|| anyhow!("cursor icon \"{name}\" not found in theme"))?;

        let mut file = File::open(path).context("error opening cursor icon file")?;
        let mut buf = vec![];
        file.read_to_end(&mut buf)
            .context("error reading cursor icon file")?;

        let mut images = parse_xcursor(&buf).context("error parsing cursor icon file")?;

        let (width, height) = images
            .iter()
            .min_by_key(|image| (size - image.size as i32).abs())
            .map(|image| (image.width, image.height))
            .ok_or_else(|| anyhow!("cursor icon file contains no images"))?;

        images.retain(move |image| image.width == width && image.height == height);

        let animation_duration = images.iter().fold(0, |acc, image| acc + image.delay);

        Ok(XCursor {
            images,
            animation_duration,
        })
    }

    /// Set the common XCURSOR env variables.
    fn ensure_env(theme: &str, size: u8) {
        env::set_var("XCURSOR_THEME", theme);
        env::set_var("XCURSOR_SIZE", size.to_string());
    }

    fn fallback_cursor() -> XCursor {
        let images = vec![Image {
            size: 32,
            width: 64,
            height: 64,
            xhot: 1,
            yhot: 1,
            delay: 0,
            pixels_rgba: Vec::from(FALLBACK_CURSOR_DATA),
            pixels_argb: vec![],
        }];

        XCursor {
            images,
            animation_duration: 0,
        }
    }
}

/// The cursor prepared for renderer.
pub enum RenderCursor {
    Hidden,
    Surface {
        hotspot: Point<i32, Logical>,
        surface: WlSurface,
    },
    Named {
        icon: CursorIcon,
        scale: i32,
        cursor: Rc<XCursor>,
    },
}

type TextureCache = HashMap<(CursorIcon, i32), Vec<MemoryRenderBuffer>>;

#[derive(Default)]
pub struct CursorTextureCache {
    cache: RefCell<TextureCache>,
}

impl CursorTextureCache {
    pub fn clear(&mut self) {
        self.cache.get_mut().clear();
    }

    pub fn get(
        &self,
        icon: CursorIcon,
        scale: i32,
        cursor: &XCursor,
        idx: usize,
    ) -> MemoryRenderBuffer {
        self.cache
            .borrow_mut()
            .entry((icon, scale))
            .or_insert_with(|| {
                cursor
                    .frames()
                    .iter()
                    .map(|frame| {
                        MemoryRenderBuffer::from_slice(
                            &frame.pixels_rgba,
                            Fourcc::Argb8888,
                            (frame.width as i32, frame.height as i32),
                            scale,
                            Transform::Normal,
                            None,
                        )
                    })
                    .collect()
            })[idx]
            .clone()
    }
}

// The XCursorBuffer implementation is inspired by `wayland-rs`, thus provided under MIT license.

/// The state of the `NamedCursor`.
pub struct XCursor {
    /// The image for the underlying named cursor.
    images: Vec<Image>,
    /// The total duration of the animation.
    animation_duration: u32,
}

impl XCursor {
    /// Given a time, calculate which frame to show, and how much time remains until the next frame.
    ///
    /// Time will wrap, so if for instance the cursor has an animation lasting 100ms,
    /// then calling this function with 5ms and 105ms as input gives the same output.
    pub fn frame(&self, mut millis: u32) -> (usize, &Image) {
        if self.animation_duration == 0 {
            return (0, &self.images[0]);
        }

        millis %= self.animation_duration;

        let mut res = 0;
        for (i, img) in self.images.iter().enumerate() {
            if millis < img.delay {
                res = i;
                break;
            }
            millis -= img.delay;
        }

        (res, &self.images[res])
    }

    /// Get the frames for the given `XCursor`.
    pub fn frames(&self) -> &[Image] {
        &self.images
    }

    /// Check whether the cursor is animated.
    pub fn is_animated_cursor(&self) -> bool {
        self.images.len() > 1
    }

    /// Get hotspot for the given `image`.
    pub fn hotspot(image: &Image) -> Point<i32, Physical> {
        (image.xhot as i32, image.yhot as i32).into()
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::fs;
    use std::path::{Path, PathBuf};
    use std::sync::{Mutex, MutexGuard};

    static ENV_LOCK: Mutex<()> = Mutex::new(());

    /// Serializes tests that read/write `XCURSOR_*` environment variables and restores them on
    /// drop.
    struct EnvGuard {
        _lock: MutexGuard<'static, ()>,
        saved: Vec<(&'static str, Option<String>)>,
    }

    impl EnvGuard {
        fn lock() -> Self {
            let lock = ENV_LOCK.lock().unwrap_or_else(|e| e.into_inner());
            let keys = ["XCURSOR_PATH", "XCURSOR_THEME", "XCURSOR_SIZE"];
            let saved = keys.into_iter().map(|k| (k, env::var(k).ok())).collect();
            Self { _lock: lock, saved }
        }

        fn set_xcursor_path(&self, path: &Path) {
            env::set_var("XCURSOR_PATH", path);
        }
    }

    impl Drop for EnvGuard {
        fn drop(&mut self) {
            for (k, v) in &self.saved {
                match v {
                    Some(val) => env::set_var(k, val),
                    None => env::remove_var(k),
                }
            }
        }
    }

    struct TempDir {
        path: PathBuf,
    }

    impl TempDir {
        fn new(label: &str) -> Self {
            let mut path = env::temp_dir();
            path.push(format!(
                "arbor-cursor-test-{label}-{}-{}",
                std::process::id(),
                fastrand::u64(..)
            ));
            fs::create_dir_all(&path).expect("create temp dir");
            Self { path }
        }

        fn path(&self) -> &Path {
            &self.path
        }
    }

    impl Drop for TempDir {
        fn drop(&mut self) {
            let _ = fs::remove_dir_all(&self.path);
        }
    }

    /// Encode a minimal valid single-frame XCursor file with the given dimensions and hotspot.
    fn make_xcursor_bytes(size: u32, width: u32, height: u32, xhot: u32, yhot: u32) -> Vec<u8> {
        let mut buf = Vec::new();
        // Header (16 bytes): magic, header size, version, ntoc
        buf.extend_from_slice(b"Xcur");
        buf.extend_from_slice(&16u32.to_le_bytes());
        buf.extend_from_slice(&0x0001_0000u32.to_le_bytes());
        buf.extend_from_slice(&1u32.to_le_bytes());
        // TOC entry (12 bytes): type=IMAGE (0xfffd0002), subtype=size, pos=28
        buf.extend_from_slice(&0xfffd_0002u32.to_le_bytes());
        buf.extend_from_slice(&size.to_le_bytes());
        buf.extend_from_slice(&28u32.to_le_bytes());
        // Image chunk header (36 bytes)
        buf.extend_from_slice(&0x24u32.to_le_bytes());
        buf.extend_from_slice(&0xfffd_0002u32.to_le_bytes());
        buf.extend_from_slice(&size.to_le_bytes());
        buf.extend_from_slice(&1u32.to_le_bytes());
        buf.extend_from_slice(&width.to_le_bytes());
        buf.extend_from_slice(&height.to_le_bytes());
        buf.extend_from_slice(&xhot.to_le_bytes());
        buf.extend_from_slice(&yhot.to_le_bytes());
        buf.extend_from_slice(&0u32.to_le_bytes()); // delay
        // RGBA pixel data
        buf.resize(buf.len() + (4 * width * height) as usize, 0xff);
        buf
    }

    fn write_cursor(root: &Path, theme: &str, name: &str, xhot: u32, yhot: u32) {
        let cursors_dir = root.join(theme).join("cursors");
        fs::create_dir_all(&cursors_dir).expect("create cursors dir");
        let bytes = make_xcursor_bytes(24, 16, 16, xhot, yhot);
        fs::write(cursors_dir.join(name), bytes).expect("write xcursor file");
    }

    fn host_has_fallback_theme() -> bool {
        FALLBACK_THEMES.iter().any(|&name| {
            let theme = CursorTheme::load(name);
            CursorManager::theme_has_icon(&theme, CursorIcon::Default)
        })
    }

    const EXPECTED_ICONS: &[CursorIcon] = &[
        CursorIcon::ColResize,
        CursorIcon::EwResize,
        CursorIcon::RowResize,
        CursorIcon::NsResize,
        CursorIcon::Pointer,
        CursorIcon::Default,
    ];

    fn populate_synthetic_adwaita(root: &Path) {
        for (idx, icon) in EXPECTED_ICONS.iter().enumerate() {
            let hot = (idx as u32) + 1;
            write_cursor(root, "Adwaita", icon.name(), hot, hot);
        }
    }

    #[test]
    fn nonexistent_theme_falls_back_to_installed_theme() {
        let guard = EnvGuard::lock();
        let _temp = if host_has_fallback_theme() {
            None
        } else {
            let temp = TempDir::new("host-fallback");
            populate_synthetic_adwaita(temp.path());
            guard.set_xcursor_path(temp.path());
            Some(temp)
        };

        let mut manager = CursorManager::new("nonexistent_theme_test_xyz", 24);

        assert_ne!(manager.theme_name(), "nonexistent_theme_test_xyz");
        assert!(FALLBACK_THEMES.contains(&manager.theme_name()));
        assert_eq!(
            env::var("XCURSOR_THEME").as_deref(),
            Ok(manager.theme_name())
        );
        assert_eq!(env::var("XCURSOR_SIZE").as_deref(), Ok("24"));

        for &icon in EXPECTED_ICONS {
            let loaded = manager.get_cursor_with_name(icon, 1);
            assert!(
                loaded.is_some(),
                "expected fallback theme {:?} to resolve {:?}",
                manager.theme_name(),
                icon
            );

            manager.set_cursor_image(CursorImageStatus::Named(icon));
            match manager.get_render_cursor(1) {
                RenderCursor::Named {
                    icon: rendered_icon,
                    ..
                } => assert_eq!(
                    rendered_icon, icon,
                    "render cursor should not degrade {:?} to default",
                    icon
                ),
                _ => panic!("expected RenderCursor::Named for {icon:?}"),
            }
        }
    }

    #[test]
    fn reload_nonexistent_theme_falls_back() {
        let guard = EnvGuard::lock();
        let _temp = if host_has_fallback_theme() {
            None
        } else {
            let temp = TempDir::new("reload-fallback");
            populate_synthetic_adwaita(temp.path());
            guard.set_xcursor_path(temp.path());
            Some(temp)
        };

        let mut manager = CursorManager::new("Adwaita", 24);
        manager.reload("nonexistent_theme_test_xyz", 32);

        assert_ne!(manager.theme_name(), "nonexistent_theme_test_xyz");
        assert!(FALLBACK_THEMES.contains(&manager.theme_name()));
        assert_eq!(
            env::var("XCURSOR_THEME").as_deref(),
            Ok(manager.theme_name())
        );
        assert_eq!(env::var("XCURSOR_SIZE").as_deref(), Ok("32"));

        for &icon in EXPECTED_ICONS {
            assert!(
                manager.get_cursor_with_name(icon, 1).is_some(),
                "expected reload fallback theme {:?} to resolve {:?}",
                manager.theme_name(),
                icon
            );
        }
    }

    #[test]
    fn incomplete_theme_falls_back_per_icon() {
        let guard = EnvGuard::lock();
        let temp = TempDir::new("incomplete-theme");
        guard.set_xcursor_path(temp.path());

        // Active theme only provides `default`, missing resize/pointer icons.
        write_cursor(temp.path(), "partial_theme", "default", 2, 3);
        // Fallback theme provides the full set with distinct hotspots.
        write_cursor(temp.path(), "Adwaita", "default", 5, 6);
        write_cursor(temp.path(), "Adwaita", "col-resize", 7, 8);
        write_cursor(temp.path(), "Adwaita", "ew-resize", 9, 10);
        write_cursor(temp.path(), "Adwaita", "row-resize", 11, 12);
        write_cursor(temp.path(), "Adwaita", "ns-resize", 13, 14);
        write_cursor(temp.path(), "Adwaita", "pointer", 4, 5);

        let manager = CursorManager::new("partial_theme", 24);

        // Theme itself stays `partial_theme` because it resolves `default`.
        assert_eq!(manager.theme_name(), "partial_theme");
        assert_eq!(env::var("XCURSOR_THEME").as_deref(), Ok("partial_theme"));

        // `default` comes from `partial_theme`.
        let default_cursor = manager
            .get_cursor_with_name(CursorIcon::Default, 1)
            .expect("default cursor");
        assert_eq!(default_cursor.frames()[0].xhot, 2);
        assert_eq!(default_cursor.frames()[0].yhot, 3);

        // Missing icons fall back to `Adwaita` instead of returning None / degrading to arrow.
        let col_resize = manager
            .get_cursor_with_name(CursorIcon::ColResize, 1)
            .expect("col-resize from fallback");
        assert_eq!(col_resize.frames()[0].xhot, 7);
        assert_eq!(col_resize.frames()[0].yhot, 8);

        let ew_resize = manager
            .get_cursor_with_name(CursorIcon::EwResize, 1)
            .expect("ew-resize from fallback");
        assert_eq!(ew_resize.frames()[0].xhot, 9);
        assert_eq!(ew_resize.frames()[0].yhot, 10);

        for &icon in &[
            CursorIcon::RowResize,
            CursorIcon::NsResize,
            CursorIcon::Pointer,
        ] {
            assert!(
                manager.get_cursor_with_name(icon, 1).is_some(),
                "expected per-icon fallback for {icon:?}"
            );
        }
    }

    #[test]
    fn no_themes_installed_uses_builtin_default_fallback() {
        let guard = EnvGuard::lock();
        let temp = TempDir::new("empty-xcursor-path");
        guard.set_xcursor_path(temp.path());

        let manager = CursorManager::new("nonexistent_theme_test_xyz", 24);
        assert_eq!(manager.theme_name(), "nonexistent_theme_test_xyz");
        assert_eq!(
            env::var("XCURSOR_THEME").as_deref(),
            Ok("nonexistent_theme_test_xyz")
        );

        let default_cursor = manager
            .get_cursor_with_name(CursorIcon::Default, 1)
            .expect("default cursor always has builtin fallback");
        assert_eq!(default_cursor.frames()[0].width, 64);
        assert_eq!(default_cursor.frames()[0].height, 64);

        assert!(manager.get_cursor_with_name(CursorIcon::ColResize, 1).is_none());
    }

    #[test]
    fn reload_clears_cache_and_switches_themes() {
        let guard = EnvGuard::lock();
        let temp = TempDir::new("reload-switch");
        guard.set_xcursor_path(temp.path());

        write_cursor(temp.path(), "theme_a", "default", 1, 2);
        write_cursor(temp.path(), "theme_b", "default", 4, 5);

        let mut manager = CursorManager::new("theme_a", 24);
        let first = manager.get_default_cursor(1);
        assert_eq!((first.frames()[0].xhot, first.frames()[0].yhot), (1, 2));

        manager.reload("theme_b", 32);
        assert_eq!(manager.theme_name(), "theme_b");
        assert_eq!(env::var("XCURSOR_THEME").as_deref(), Ok("theme_b"));
        assert_eq!(env::var("XCURSOR_SIZE").as_deref(), Ok("32"));

        let second = manager.get_default_cursor(1);
        assert_eq!((second.frames()[0].xhot, second.frames()[0].yhot), (4, 5));
    }
}
