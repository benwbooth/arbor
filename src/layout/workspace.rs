use std::cmp::max;
use std::rc::Rc;

use arbor_config::utils::MergeWith as _;
use arbor_config::{CornerRadius, OutputName, PresetSize, Workspace as WorkspaceConfig};
use arbor_ipc::{PositionChange, SizeChange, WindowLayout};
use smithay::backend::renderer::element::Kind;
use smithay::backend::renderer::gles::GlesRenderer;
use smithay::desktop::{layer_map_for_output, Window};
use smithay::output::Output;
use smithay::reexports::wayland_protocols::xdg::shell::server::xdg_toplevel;
use smithay::reexports::wayland_server::protocol::wl_surface::WlSurface;
use smithay::utils::{Logical, Point, Rectangle, Serial, Size, Transform};
use smithay::wayland::compositor::with_states;
use smithay::wayland::shell::xdg::SurfaceCachedState;

#[path = "workspace_dock.rs"]
mod dock_ops;
#[path = "docking_ops.rs"]
mod docking_ops;

use super::dock::{
    DockInsert, DockSide, DockSpace, DockSpaceRenderElement, DockTarget, MovedTile,
};
use super::floating::{FloatingSpace, FloatingSpaceRenderElement};
use super::shadow::Shadow;
use super::sizing::{ColumnWidth, ScrollDirection};
use super::tile::{Tile, TileRenderSnapshot};
use super::{
    ActivateWindow, HitType, InsertPosition, InteractiveResizeData, LayoutElement, Options,
    RemovedTile, SizeFrac,
};
use crate::animation::Clock;
use crate::arbor_render_elements;
use crate::render_helpers::renderer::ArborRenderer;
use crate::render_helpers::shadow::ShadowRenderElement;
use crate::render_helpers::solid_color::{SolidColorBuffer, SolidColorRenderElement};
use crate::render_helpers::xray::{Xray, XrayPos};
use crate::render_helpers::RenderCtx;
use crate::utils::id::IdCounter;
use crate::utils::transaction::{Transaction, TransactionBlocker};
use crate::utils::{
    ensure_min_max_size, ensure_min_max_size_maybe_zero, output_size, send_scale_transform,
    ResizeEdge,
};
use crate::window::ResolvedWindowRules;

/// arbor: how close (gap or overlap, logical px) a dragged window's edge must come to another
/// floating window's edge to dock beside it.
const ADJACENT_SNAP: f64 = 48.;

#[derive(Debug)]
pub struct Workspace<W: LayoutElement> {
    /// The tiling layout: the dock tree.
    dock: DockSpace<W>,

    /// The floating layout.
    floating: FloatingSpace<W>,

    /// Whether the floating layout is active instead of the scrolling layout.
    floating_is_active: FloatingActive,

    /// arbor: the Desktop (floating windows) is hidden by `toggle-desktop`.
    desktop_hidden: bool,

    /// The original output of this workspace.
    ///
    /// Most of the time this will be the workspace's current output, however, after an output
    /// disconnection, it may remain pointing to the disconnected output.
    pub(super) original_output: OutputId,

    /// Current output of this workspace.
    output: Option<Output>,

    /// Latest known output scale for this workspace.
    ///
    /// This should be set from the current workspace output, or, if all outputs have been
    /// disconnected, preserved until a new output is connected.
    scale: smithay::output::Scale,

    /// Latest known output transform for this workspace.
    ///
    /// This should be set from the current workspace output, or, if all outputs have been
    /// disconnected, preserved until a new output is connected.
    transform: Transform,

    /// Latest known view size for this workspace.
    ///
    /// This should be computed from the current workspace output size, or, if all outputs have
    /// been disconnected, preserved until a new output is connected.
    view_size: Size<f64, Logical>,

    /// Latest known working area for this workspace.
    ///
    /// Not rounded to physical pixels.
    ///
    /// This is similar to view size, but takes into account things like layer shell exclusive
    /// zones.
    working_area: Rectangle<f64, Logical>,

    /// This workspace's shadow in the overview.
    shadow: Shadow,

    /// This workspace's background.
    background_buffer: SolidColorBuffer,

    /// Clock for driving animations.
    pub(super) clock: Clock,

    /// Configurable properties of the layout as received from the parent monitor.
    pub(super) base_options: Rc<Options>,

    /// Configurable properties of the layout with logical sizes adjusted for the current `scale`.
    pub(super) options: Rc<Options>,

    /// Optional name of this workspace.
    pub(super) name: Option<String>,

    /// Layout config overrides for this workspace.
    layout_config: Option<arbor_config::LayoutPart>,

    /// Unique ID of this workspace.
    id: WorkspaceId,
}

#[derive(Debug, Clone)]
pub struct OutputId(String);

impl OutputId {
    pub fn matches(&self, output: &Output) -> bool {
        let output_name = output.user_data().get::<OutputName>().unwrap();
        output_name.matches(&self.0)
    }
}

static WORKSPACE_ID_COUNTER: IdCounter = IdCounter::new();

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct WorkspaceId(u64);

impl WorkspaceId {
    fn next() -> WorkspaceId {
        WorkspaceId(WORKSPACE_ID_COUNTER.next())
    }

    pub fn get(self) -> u64 {
        self.0
    }

    pub fn specific(id: u64) -> Self {
        Self(id)
    }
}

arbor_render_elements! {
    WorkspaceRenderElement<R> => {
        Scrolling = DockSpaceRenderElement<R>,
        Floating = FloatingSpaceRenderElement<R>,
    }
}

#[derive(Debug)]
pub(super) struct InteractiveResize<W: LayoutElement> {
    pub window: W::Id,
    pub original_window_size: Size<f64, Logical>,
    pub data: InteractiveResizeData,
}

/// Resolved width or height in logical pixels.
#[derive(Debug, Clone, Copy)]
pub enum ResolvedSize {
    /// Size of the tile including borders.
    Tile(f64),
    /// Size of the window excluding borders.
    Window(f64),
}

/// Whether the floating space is active.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum FloatingActive {
    /// The scrolling space is active.
    No,
    /// The scrolling space is active, but the floating space should render on top, even if the
    /// active scrolling window is fullscreen.
    ///
    /// This is necessary for focus-follows-mouse that activates but doesn't raise the window to
    /// avoid being annoying.
    NoButRaised,
    /// The floating space is active.
    Yes,
}

/// Where to put a newly added window.
#[derive(Debug, Default, Clone, Copy, PartialEq, Eq)]
pub enum WorkspaceAddWindowTarget<'a, W: LayoutElement> {
    /// No particular preference.
    #[default]
    Auto,
    /// As a new column at this index.
    NewColumnAt(usize),
    /// Next to this existing window.
    NextTo(&'a W::Id),
}

impl OutputId {
    pub fn new(output: &Output) -> Self {
        let output_name = output.user_data().get::<OutputName>().unwrap();
        Self(output_name.format_make_model_serial_or_connector())
    }
}

impl FloatingActive {
    fn get(self) -> bool {
        self == Self::Yes
    }
}

impl<W: LayoutElement> Workspace<W> {
    pub fn new(output: Output, clock: Clock, options: Rc<Options>) -> Self {
        Self::new_with_config(output, None, clock, options)
    }

    pub fn new_with_config(
        output: Output,
        mut config: Option<WorkspaceConfig>,
        clock: Clock,
        base_options: Rc<Options>,
    ) -> Self {
        let original_output = config
            .as_ref()
            .and_then(|c| c.open_on_output.clone())
            .map(OutputId)
            .unwrap_or(OutputId::new(&output));

        let layout_config = config.as_mut().and_then(|c| c.layout.take().map(|x| x.0));

        let scale = output.current_scale();
        let options = Rc::new(
            Options::clone(&base_options)
                .with_merged_layout(layout_config.as_ref())
                .adjusted_for_scale(scale.fractional_scale()),
        );

        let view_size = output_size(&output);
        let working_area = compute_working_area(&output);

        let dock = DockSpace::new(
            view_size,
            working_area,
            scale.fractional_scale(),
            clock.clone(),
            options.clone(),
        );

        let floating = FloatingSpace::new(
            view_size,
            working_area,
            scale.fractional_scale(),
            clock.clone(),
            options.clone(),
        );

        let shadow_config =
            compute_workspace_shadow_config(options.overview.workspace_shadow, view_size);

        Self {
            dock,
            floating,
            floating_is_active: FloatingActive::No,
            desktop_hidden: false,
            original_output,
            scale,
            transform: output.current_transform(),
            view_size,
            working_area,
            shadow: Shadow::new(shadow_config),
            background_buffer: SolidColorBuffer::new(view_size, options.layout.background_color),
            output: Some(output),
            clock,
            base_options,
            options,
            name: config.map(|c| c.name.0),
            layout_config,
            id: WorkspaceId::next(),
        }
    }

    pub fn new_with_config_no_outputs(
        mut config: Option<WorkspaceConfig>,
        clock: Clock,
        base_options: Rc<Options>,
    ) -> Self {
        let original_output = OutputId(
            config
                .as_ref()
                .and_then(|c| c.open_on_output.clone())
                .unwrap_or_default(),
        );

        let layout_config = config.as_mut().and_then(|c| c.layout.take().map(|x| x.0));

        let scale = smithay::output::Scale::Integer(1);
        let options = Rc::new(
            Options::clone(&base_options)
                .with_merged_layout(layout_config.as_ref())
                .adjusted_for_scale(scale.fractional_scale()),
        );

        let view_size = Size::from((1280., 720.));
        let working_area = Rectangle::from_size(Size::from((1280., 720.)));

        let dock = DockSpace::new(
            view_size,
            working_area,
            scale.fractional_scale(),
            clock.clone(),
            options.clone(),
        );

        let floating = FloatingSpace::new(
            view_size,
            working_area,
            scale.fractional_scale(),
            clock.clone(),
            options.clone(),
        );

        let shadow_config =
            compute_workspace_shadow_config(options.overview.workspace_shadow, view_size);

        Self {
            dock,
            floating,
            floating_is_active: FloatingActive::No,
            desktop_hidden: false,
            output: None,
            scale,
            transform: Transform::Normal,
            original_output,
            view_size,
            working_area,
            shadow: Shadow::new(shadow_config),
            background_buffer: SolidColorBuffer::new(view_size, options.layout.background_color),
            clock,
            base_options,
            options,
            name: config.map(|c| c.name.0),
            layout_config,
            id: WorkspaceId::next(),
        }
    }

    pub fn new_no_outputs(clock: Clock, options: Rc<Options>) -> Self {
        Self::new_with_config_no_outputs(None, clock, options)
    }

    pub fn id(&self) -> WorkspaceId {
        self.id
    }

    pub fn name(&self) -> Option<&String> {
        self.name.as_ref()
    }

    pub fn unname(&mut self) {
        self.name = None;
    }

    pub fn has_windows_or_name(&self) -> bool {
        self.has_windows() || self.name.is_some()
    }

    pub fn scale(&self) -> smithay::output::Scale {
        self.scale
    }

    pub fn advance_animations(&mut self) {
        self.dock.advance_animations();
        self.floating.advance_animations();
    }

    pub fn are_animations_ongoing(&self) -> bool {
        self.dock.are_animations_ongoing() || self.floating.are_animations_ongoing()
    }

    pub fn are_transitions_ongoing(&self) -> bool {
        self.dock.are_transitions_ongoing() || self.floating.are_transitions_ongoing()
    }

    pub fn update_render_elements(&mut self, is_active: bool) {
        self.dock
            .update_render_elements(is_active && !self.floating_is_active.get());

        let view_rect = Rectangle::from_size(self.view_size);
        self.floating
            .update_render_elements(is_active && self.floating_is_active.get(), view_rect);

        self.shadow.update_render_elements(
            self.view_size,
            true,
            CornerRadius::default(),
            self.scale.fractional_scale(),
            1.,
        );
    }

    pub fn update_config(&mut self, base_options: Rc<Options>) {
        let scale = self.scale.fractional_scale();
        let options = Rc::new(
            Options::clone(&base_options)
                .with_merged_layout(self.layout_config.as_ref())
                .adjusted_for_scale(scale),
        );

        self.dock.update_config(
            self.view_size,
            self.working_area,
            self.scale.fractional_scale(),
            options.clone(),
        );

        self.floating.update_config(
            self.view_size,
            self.working_area,
            self.scale.fractional_scale(),
            options.clone(),
        );

        let shadow_config =
            compute_workspace_shadow_config(options.overview.workspace_shadow, self.view_size);
        self.shadow.update_config(shadow_config);

        self.background_buffer
            .set_color(options.layout.background_color);

        self.base_options = base_options;
        self.options = options;
    }

    pub fn update_layout_config(&mut self, layout_config: Option<arbor_config::LayoutPart>) {
        if self.layout_config == layout_config {
            return;
        }

        self.layout_config = layout_config;
        self.update_config(self.base_options.clone());
    }

    pub fn update_shaders(&mut self) {
        self.dock.update_shaders();
        self.floating.update_shaders();
        self.shadow.update_shaders();
    }

    pub fn windows(&self) -> impl Iterator<Item = &W> + '_ {
        self.tiles().map(Tile::window)
    }

    pub fn windows_mut(&mut self) -> impl Iterator<Item = &mut W> + '_ {
        self.tiles_mut().map(Tile::window_mut)
    }

    pub fn tiles(&self) -> impl Iterator<Item = &Tile<W>> + '_ {
        let dock = self.dock.tiles();
        let floating = self.floating.tiles();
        dock.chain(floating)
    }

    pub fn tiles_mut(&mut self) -> impl Iterator<Item = &mut Tile<W>> + '_ {
        let dock = self.dock.tiles_mut();
        let floating = self.floating.tiles_mut();
        dock.chain(floating)
    }

    pub fn is_floating(&self, id: &W::Id) -> bool {
        self.floating.has_window(id)
    }

    pub fn current_output(&self) -> Option<&Output> {
        self.output.as_ref()
    }

    pub fn active_window(&self) -> Option<&W> {
        if self.floating_is_active.get() {
            self.floating.active_window()
        } else {
            self.dock.active_window()
        }
    }

    pub fn active_window_mut(&mut self) -> Option<&mut W> {
        if self.floating_is_active.get() {
            self.floating.active_window_mut()
        } else {
            self.dock.active_window_mut()
        }
    }

    pub fn is_active_pending_fullscreen(&self) -> bool {
        self.dock.is_active_pending_fullscreen()
    }

    pub fn set_output(&mut self, output: Option<Output>) {
        if self.output == output {
            return;
        }

        if let Some(output) = self.output.take() {
            for win in self.windows() {
                win.output_leave(&output);
            }
        }

        self.output = output;

        if let Some(output) = &self.output {
            // Normalize original output: possibly replace connector with make/model/serial.
            if self.original_output.matches(output) {
                self.original_output = OutputId::new(output);
            }

            self.update_output_size();

            for win in self.windows() {
                self.enter_output_for_window(win);
            }
        }
    }

    fn enter_output_for_window(&self, window: &W) {
        if let Some(output) = &self.output {
            window.set_preferred_scale_transform(self.scale, self.transform);
            window.output_enter(output);
        }
    }

    pub fn update_output_size(&mut self) {
        let output = self.output.as_ref().unwrap();
        let scale = output.current_scale();
        let transform = output.current_transform();
        let view_size = output_size(output);
        let working_area = compute_working_area(output);
        self.set_view_size(scale, transform, view_size, working_area);
    }

    fn set_view_size(
        &mut self,
        scale: smithay::output::Scale,
        transform: Transform,
        size: Size<f64, Logical>,
        working_area: Rectangle<f64, Logical>,
    ) {
        let scale_transform_changed = self.transform != transform
            || self.scale.integer_scale() != scale.integer_scale()
            || self.scale.fractional_scale() != scale.fractional_scale();
        if !scale_transform_changed && self.view_size == size && self.working_area == working_area {
            return;
        }

        let fractional_scale_changed = self.scale.fractional_scale() != scale.fractional_scale();

        self.scale = scale;
        self.transform = transform;
        self.view_size = size;
        self.working_area = working_area;

        if fractional_scale_changed {
            // Options need to be recomputed for the new scale.
            self.update_config(self.base_options.clone());
        } else {
            // Pass our existing options as is.
            self.dock.update_config(
                size,
                working_area,
                scale.fractional_scale(),
                self.options.clone(),
            );
            self.floating.update_config(
                size,
                working_area,
                scale.fractional_scale(),
                self.options.clone(),
            );

            let shadow_config =
                compute_workspace_shadow_config(self.options.overview.workspace_shadow, size);
            self.shadow.update_config(shadow_config);
        }

        self.background_buffer.resize(size);

        if scale_transform_changed {
            for window in self.windows() {
                window.set_preferred_scale_transform(self.scale, self.transform);
            }
        }
    }

    pub fn view_size(&self) -> Size<f64, Logical> {
        self.view_size
    }

    pub fn make_tile(&self, window: W) -> Tile<W> {
        Tile::new(
            window,
            self.view_size,
            self.scale.fractional_scale(),
            self.clock.clone(),
            self.options.clone(),
        )
    }

    pub fn add_tile(
        &mut self,
        mut tile: Tile<W>,
        target: WorkspaceAddWindowTarget<W>,
        activate: ActivateWindow,
        width: ColumnWidth,
        is_full_width: bool,
        is_floating: bool,
    ) {
        self.enter_output_for_window(tile.window());
        tile.restore_to_floating = is_floating;

        match target {
            WorkspaceAddWindowTarget::Auto => {
                // Don't steal focus from an active fullscreen window.
                let activate = activate.map_smart(|| !self.is_active_pending_fullscreen());

                // If the tile is pending maximized or fullscreen, open it in the scrolling layout
                // where it can do that.
                if is_floating && tile.window().pending_sizing_mode().is_normal() {
                    self.floating.add_tile(tile, activate);

                    if activate || self.dock.is_empty() {
                        self.floating_is_active = FloatingActive::Yes;
                    }
                } else {
                    self.dock
                        .add_tile(None, tile, activate, width, is_full_width, None);

                    if activate {
                        self.floating_is_active = FloatingActive::No;
                    }
                }
            }
            WorkspaceAddWindowTarget::NewColumnAt(col_idx) => {
                let activate = activate.map_smart(|| false);
                self.dock
                    .add_tile(Some(col_idx), tile, activate, width, is_full_width, None);

                if activate {
                    self.floating_is_active = FloatingActive::No;
                }
            }
            WorkspaceAddWindowTarget::NextTo(next_to) => {
                // arbor: with everything minimized there is no active window.
                let activate = activate
                    .map_smart(|| self.active_window().is_some_and(|win| win.id() == next_to));

                let floating_has_window = self.floating.has_window(next_to);

                if is_floating && tile.window().pending_sizing_mode().is_normal() {
                    if floating_has_window {
                        self.floating.add_tile_above(next_to, tile, activate);
                    } else {
                        // FIXME: use static pos
                        let (next_to_tile, render_pos, _visible) = self
                            .dock
                            .tiles_with_render_positions()
                            .find(|(tile, _, _)| tile.window().id() == next_to)
                            .unwrap();

                        // Position the new tile in the center above the next_to tile. Think a
                        // dialog opening on top of a window.
                        let tile_size = tile.tile_size();
                        let pos = render_pos
                            + (next_to_tile.tile_size().to_point() - tile_size.to_point())
                                .downscale(2.);
                        let pos = self.floating.clamp_within_working_area(pos, tile_size);
                        let pos = self.floating.logical_to_size_frac(pos);
                        tile.floating_pos = Some(pos);

                        self.floating.add_tile(tile, activate);
                    }

                    if activate || self.dock.is_empty() {
                        self.floating_is_active = FloatingActive::Yes;
                    }
                } else if floating_has_window {
                    self.dock
                        .add_tile(None, tile, activate, width, is_full_width, None);

                    if activate {
                        self.floating_is_active = FloatingActive::No;
                    }
                } else {
                    self.dock
                        .add_tile_right_of(next_to, tile, activate, width, is_full_width);

                    if activate {
                        self.floating_is_active = FloatingActive::No;
                    }
                }
            }
        }
    }

    pub fn add_tile_to_column(
        &mut self,
        col_idx: usize,
        tile_idx: Option<usize>,
        tile: Tile<W>,
        activate: bool,
    ) {
        self.enter_output_for_window(tile.window());
        self.dock
            .add_tile_to_column(col_idx, tile_idx, tile, activate);

        if activate {
            self.floating_is_active = FloatingActive::No;
        }
    }

    pub fn add_tile_docked(&mut self, mut tile: Tile<W>, dock: DockInsert, activate: bool) {
        self.enter_output_for_window(tile.window());
        tile.restore_to_floating = false;
        self.dock.add_tile_docked(tile, dock, activate);

        if activate {
            self.floating_is_active = FloatingActive::No;
        }
    }

    pub fn add_column(&mut self, column: MovedTile<W>, activate: bool) {
        self.enter_output_for_window(column.tile.window());

        self.dock.add_column(column, activate);

        if activate {
            self.floating_is_active = FloatingActive::No;
        }
    }

    fn update_focus_floating_tiling_after_removing(&mut self, removed_from_floating: bool) {
        if removed_from_floating {
            if self.floating.is_empty() {
                self.floating_is_active = FloatingActive::No;
            }
        } else {
            // Scrolling should remain focused if both are empty.
            if self.dock.is_empty() && !self.floating.is_empty() {
                self.floating_is_active = FloatingActive::Yes;
            }
        }
    }

    pub fn remove_tile(&mut self, id: &W::Id, transaction: Transaction) -> RemovedTile<W> {
        let mut from_floating = false;
        let removed = if self.floating.has_window(id) {
            from_floating = true;
            self.floating.remove_tile(id)
        } else {
            self.dock.remove_tile(id, transaction)
        };

        if let Some(output) = &self.output {
            removed.tile.window().output_leave(output);
        }

        self.update_focus_floating_tiling_after_removing(from_floating);

        removed
    }

    pub fn remove_active_tile(&mut self, transaction: Transaction) -> Option<RemovedTile<W>> {
        let from_floating = self.floating_is_active.get();
        let removed = if from_floating {
            self.floating.remove_active_tile()?
        } else {
            self.dock.remove_active_tile(transaction)?
        };

        if let Some(output) = &self.output {
            removed.tile.window().output_leave(output);
        }

        self.update_focus_floating_tiling_after_removing(from_floating);

        Some(removed)
    }

    pub fn remove_active_column(&mut self) -> Option<MovedTile<W>> {
        let from_floating = self.floating_is_active.get();
        if from_floating {
            return None;
        }

        let column = self.dock.remove_active_column()?;

        if let Some(output) = &self.output {
            column.tile.window().output_leave(output);
        }

        self.update_focus_floating_tiling_after_removing(from_floating);

        Some(column)
    }

    pub fn resolve_default_width(
        &self,
        default_width: Option<Option<PresetSize>>,
        is_floating: bool,
    ) -> Option<PresetSize> {
        match default_width {
            Some(Some(width)) => Some(width),
            Some(None) => None,
            None if is_floating => None,
            None => self.options.layout.default_column_width,
        }
    }

    pub fn resolve_default_height(
        &self,
        default_height: Option<Option<PresetSize>>,
        is_floating: bool,
    ) -> Option<PresetSize> {
        match default_height {
            Some(Some(height)) => Some(height),
            Some(None) => None,
            None if is_floating => None,
            // We don't have a global default at the moment.
            None => None,
        }
    }

    pub fn new_window_size(
        &self,
        width: Option<PresetSize>,
        height: Option<PresetSize>,
        is_floating: bool,
        rules: &ResolvedWindowRules,
        (min_size, max_size): (Size<i32, Logical>, Size<i32, Logical>),
    ) -> Size<i32, Logical> {
        let mut size = if is_floating {
            self.floating.new_window_size(width, height, rules)
        } else {
            self.dock.new_window_size(width, height, rules)
        };

        // If the window has a fixed size, or we're picking some fixed size, apply min and max
        // size. This is to ensure that a fixed-size window rule works on open, while still
        // allowing the window freedom to pick its default size otherwise.
        let (min_size, max_size) = rules.apply_min_max_size(min_size, max_size);
        size.w = ensure_min_max_size_maybe_zero(size.w, min_size.w, max_size.w);
        // For scrolling (where height is > 0) only ensure fixed height, since at runtime scrolling
        // will only honor fixed height currently.
        if min_size.h == max_size.h {
            size.h = ensure_min_max_size(size.h, min_size.h, max_size.h);
        } else if size.h > 0 {
            // Also always honor min height, scrolling always does.
            size.h = max(size.h, min_size.h);
        }

        size
    }

    pub fn configure_new_window(
        &self,
        window: &Window,
        width: Option<PresetSize>,
        height: Option<PresetSize>,
        is_floating: bool,
        rules: &ResolvedWindowRules,
    ) {
        window.with_surfaces(|surface, data| {
            send_scale_transform(surface, data, self.scale, self.transform);
        });

        let toplevel = window.toplevel().expect("no x11 support");
        let (min_size, max_size) = with_states(toplevel.wl_surface(), |state| {
            let mut guard = state.cached_state.get::<SurfaceCachedState>();
            let current = guard.current();
            (current.min_size, current.max_size)
        });
        let kde_ssd = with_states(toplevel.wl_surface(), |states| {
            states
                .data_map
                .get::<crate::handlers::KdeDecorationsModeState>()
                .map(crate::handlers::KdeDecorationsModeState::is_server)
                == Some(true)
        });
        toplevel.with_pending_state(|state| {
            if state.states.contains(xdg_toplevel::State::Fullscreen) {
                state.size = Some(self.view_size.to_i32_round());
            } else if state.states.contains(xdg_toplevel::State::Maximized) {
                let mut size = self.working_area.size;
                let has_ssd = match state.decoration_mode {
                    Some(
                        smithay::reexports::wayland_protocols::xdg::decoration::zv1::server::zxdg_toplevel_decoration_v1::Mode::ServerSide,
                    ) => true,
                    None => kde_ssd,
                    _ => false,
                };
                if !self.options.layout.title_bars.off && rules.title_bar != Some(false) && has_ssd {
                    let bar = crate::utils::round_logical_in_physical_max1(
                        self.scale.fractional_scale(),
                        self.options.layout.title_bars.height,
                    );
                    size.h = f64::max(1., size.h - bar);
                }
                state.size = Some(size.to_i32_round());
            } else {
                let size =
                    self.new_window_size(width, height, is_floating, rules, (min_size, max_size));
                state.size = Some(size);
            }

            if is_floating {
                state.bounds = Some(self.floating.new_window_toplevel_bounds(rules));
            } else {
                state.bounds = Some(self.dock.new_window_toplevel_bounds(rules));
            }
        });
    }

    pub(super) fn resolve_scrolling_width(
        &self,
        window: &W,
        width: Option<PresetSize>,
    ) -> ColumnWidth {
        let width = width.unwrap_or_else(|| PresetSize::Fixed(window.size().w));
        match width {
            PresetSize::Fixed(fixed) => {
                let mut fixed = f64::from(fixed);

                // Add border width since ColumnWidth includes borders.
                let rules = window.rules();
                let border = self.options.layout.border.merged_with(&rules.border);
                if !border.off {
                    fixed += border.width * 2.;
                }

                ColumnWidth::Fixed(fixed)
            }
            PresetSize::Proportion(prop) => ColumnWidth::Proportion(prop),
        }
    }

    pub fn focus_left(&mut self) -> bool {
        if self.floating_is_active.get() {
            self.floating.focus_left()
        } else {
            self.dock.focus_left()
        }
    }

    pub fn focus_right(&mut self) -> bool {
        if self.floating_is_active.get() {
            self.floating.focus_right()
        } else {
            self.dock.focus_right()
        }
    }

    pub fn focus_column_first(&mut self) {
        if self.floating_is_active.get() {
            self.floating.focus_leftmost();
        } else {
            self.dock.focus_column_first();
        }
    }

    pub fn focus_column_last(&mut self) {
        if self.floating_is_active.get() {
            self.floating.focus_rightmost();
        } else {
            self.dock.focus_column_last();
        }
    }

    pub fn focus_column_right_or_first(&mut self) {
        if !self.focus_right() {
            self.focus_column_first();
        }
    }

    pub fn focus_column_left_or_last(&mut self) {
        if !self.focus_left() {
            self.focus_column_last();
        }
    }

    pub fn focus_column(&mut self, index: usize) {
        if self.floating_is_active.get() {
            self.focus_tiling();
        }
        self.dock.focus_column(index);
    }

    pub fn focus_down(&mut self) -> bool {
        if self.floating_is_active.get() {
            self.floating.focus_down()
        } else {
            self.dock.focus_down()
        }
    }

    pub fn focus_up(&mut self) -> bool {
        if self.floating_is_active.get() {
            self.floating.focus_up()
        } else {
            self.dock.focus_up()
        }
    }

    pub fn focus_down_or_left(&mut self) {
        if self.floating_is_active.get() {
            self.floating.focus_down();
        } else {
            self.dock.focus_down_or_left();
        }
    }

    pub fn focus_down_or_right(&mut self) {
        if self.floating_is_active.get() {
            self.floating.focus_down();
        } else {
            self.dock.focus_down_or_right();
        }
    }

    pub fn focus_up_or_left(&mut self) {
        if self.floating_is_active.get() {
            self.floating.focus_up();
        } else {
            self.dock.focus_up_or_left();
        }
    }

    pub fn focus_up_or_right(&mut self) {
        if self.floating_is_active.get() {
            self.floating.focus_up();
        } else {
            self.dock.focus_up_or_right();
        }
    }

    pub fn focus_window_top(&mut self) {
        if self.floating_is_active.get() {
            self.floating.focus_topmost();
        } else {
            self.dock.focus_top();
        }
    }

    pub fn focus_window_bottom(&mut self) {
        if self.floating_is_active.get() {
            self.floating.focus_bottommost();
        } else {
            self.dock.focus_bottom();
        }
    }

    pub fn focus_window_down_or_top(&mut self) {
        if !self.focus_down() {
            self.focus_window_top();
        }
    }

    pub fn focus_window_up_or_bottom(&mut self) {
        if !self.focus_up() {
            self.focus_window_bottom();
        }
    }

    pub fn move_left(&mut self) -> bool {
        if self.floating_is_active.get() {
            self.floating.move_left();
            true
        } else {
            self.dock.move_left()
        }
    }

    pub fn move_right(&mut self) -> bool {
        if self.floating_is_active.get() {
            self.floating.move_right();
            true
        } else {
            self.dock.move_right()
        }
    }

    pub fn move_down(&mut self) -> bool {
        if self.floating_is_active.get() {
            self.floating.move_down();
            true
        } else {
            self.dock.move_down()
        }
    }

    pub fn move_up(&mut self) -> bool {
        if self.floating_is_active.get() {
            self.floating.move_up();
            true
        } else {
            self.dock.move_up()
        }
    }

    pub fn consume_or_expel_window_left(&mut self, window: Option<&W::Id>) {
        if window.map_or(self.floating_is_active.get(), |id| {
            self.floating.has_window(id)
        }) {
            return;
        }
        self.dock.consume_or_expel_window_left(window);
    }

    pub fn consume_or_expel_window_right(&mut self, window: Option<&W::Id>) {
        if window.map_or(self.floating_is_active.get(), |id| {
            self.floating.has_window(id)
        }) {
            return;
        }
        self.dock.consume_or_expel_window_right(window);
    }

    pub fn consume_into_column(&mut self) {
        if self.floating_is_active.get() {
            return;
        }
        self.dock.consume_into_column();
    }

    pub fn expel_from_column(&mut self) {
        if self.floating_is_active.get() {
            return;
        }
        self.dock.expel_from_column();
    }

    pub fn swap_window_in_direction(&mut self, direction: ScrollDirection) {
        if self.floating_is_active.get() {
            return;
        }
        self.dock.swap_window_in_direction(direction);
    }

    pub fn center_column(&mut self) {
        if self.floating_is_active.get() {
            self.floating.center_window(None);
        } else {
            self.dock.center_column();
        }
    }

    pub fn center_window(&mut self, id: Option<&W::Id>) {
        if id.map_or(self.floating_is_active.get(), |id| {
            self.floating.has_window(id)
        }) {
            self.floating.center_window(id);
        } else {
            self.dock.center_window(id);
        }
    }

    pub fn toggle_width(&mut self, forwards: bool) {
        if self.floating_is_active.get() {
            self.floating.toggle_window_width(None, forwards);
        } else {
            self.dock.toggle_width(forwards);
        }
    }

    pub fn set_column_width(&mut self, change: SizeChange) {
        if self.floating_is_active.get() {
            self.floating.set_window_width(None, change, true);
        } else {
            self.dock.set_window_width(None, change);
        }
    }

    pub fn set_window_width(&mut self, window: Option<&W::Id>, change: SizeChange) {
        if window.map_or(self.floating_is_active.get(), |id| {
            self.floating.has_window(id)
        }) {
            self.floating.set_window_width(window, change, true);
        } else {
            self.dock.set_window_width(window, change);
        }
    }

    pub fn set_window_height(&mut self, window: Option<&W::Id>, change: SizeChange) {
        if window.map_or(self.floating_is_active.get(), |id| {
            self.floating.has_window(id)
        }) {
            self.floating.set_window_height(window, change, true);
        } else {
            self.dock.set_window_height(window, change);
        }
    }

    pub fn reset_window_height(&mut self, window: Option<&W::Id>) {
        if window.map_or(self.floating_is_active.get(), |id| {
            self.floating.has_window(id)
        }) {
            return;
        }
        self.dock.reset_window_height(window);
    }

    pub fn toggle_window_width(&mut self, window: Option<&W::Id>, forwards: bool) {
        if window.map_or(self.floating_is_active.get(), |id| {
            self.floating.has_window(id)
        }) {
            self.floating.toggle_window_width(window, forwards);
        } else {
            self.dock.toggle_window_width(window, forwards);
        }
    }

    pub fn toggle_window_height(&mut self, window: Option<&W::Id>, forwards: bool) {
        if window.map_or(self.floating_is_active.get(), |id| {
            self.floating.has_window(id)
        }) {
            self.floating.toggle_window_height(window, forwards);
        } else {
            self.dock.toggle_window_height(window, forwards);
        }
    }

    pub fn set_fullscreen(&mut self, window: &W::Id, is_fullscreen: bool) {
        let mut restore_to_floating = false;
        if self.floating.has_window(window) {
            if is_fullscreen {
                restore_to_floating = true;
                self.toggle_window_floating_inner(Some(window), true);
            } else {
                // Floating windows are never fullscreen, so this is an unfullscreen request for an
                // already unfullscreen window.
                return;
            }
        } else if !is_fullscreen {
            // The window is in the scrolling layout and we're requesting an unfullscreen. If it is
            // indeed fullscreen (i.e. this isn't a duplicate unfullscreen request), then we may
            // need to unfullscreen into floating.
            let col = self
                .dock
                .columns()
                .find(|col| col.contains(window))
                .unwrap();

            // When going from fullscreen to maximized, don't consider restore_to_floating yet.
            if col.is_pending_fullscreen() && !col.is_pending_maximized() {
                let (tile, _) = col
                    .tiles()
                    .find(|(tile, _)| tile.window().id() == window)
                    .unwrap();
                if tile.restore_to_floating {
                    // Unfullscreen and float in one call so it has a chance to notice and request a
                    // (0, 0) size, rather than the scrolling column size.
                    self.toggle_window_floating(Some(window));
                    return;
                }
            }
        }

        let tile = self
            .dock
            .tiles()
            .find(|tile| tile.window().id() == window)
            .unwrap();
        let was_normal = tile.window().pending_sizing_mode().is_normal();

        self.dock.set_fullscreen(window, is_fullscreen);

        // When going from normal to fullscreen, remember if we should unfullscreen to floating.
        let tile = self
            .dock
            .tiles_mut()
            .find(|tile| tile.window().id() == window)
            .unwrap();
        if was_normal && !tile.window().pending_sizing_mode().is_normal() {
            tile.restore_to_floating = restore_to_floating;
        }
    }

    pub fn toggle_fullscreen(&mut self, window: &W::Id) {
        let tile = self
            .tiles()
            .find(|tile| tile.window().id() == window)
            .unwrap();
        let current = tile.window().pending_sizing_mode().is_fullscreen();
        self.set_fullscreen(window, !current);
    }

    pub fn set_maximized(&mut self, window: &W::Id, maximize: bool) {
        let mut restore_to_floating = false;
        if self.floating.has_window(window) {
            if maximize {
                restore_to_floating = true;
                self.toggle_window_floating_inner(Some(window), true);
            } else {
                // Floating windows are never maximized, so this is an unmaximize request for an
                // already unmaximized window.
                return;
            }
        } else if !maximize {
            // The window is in the scrolling layout and we're requesting to unmaximize. If it is
            // indeed maximized (i.e. this isn't a duplicate unmaximize request), then we may
            // need to unmaximize into floating.
            let tile = self
                .dock
                .tiles()
                .find(|tile| tile.window().id() == window)
                .unwrap();
            // The tile cannot unmaximize into fullscreen (pending_sizing_mode() will be fullscreen
            // in that case and not maximized), so this check works.
            if tile.window().pending_sizing_mode().is_maximized() && tile.restore_to_floating {
                // Unmaximize and float in one call so it has a chance to notice and request a
                // (0, 0) size, rather than the scrolling column size.
                self.toggle_window_floating(Some(window));
                return;
            }
        }

        let tile = self
            .dock
            .tiles()
            .find(|tile| tile.window().id() == window)
            .unwrap();
        let was_normal = tile.window().pending_sizing_mode().is_normal();

        self.dock.set_maximized(window, maximize);

        // When going from normal to maximized, remember if we should unmaximize to floating.
        let tile = self
            .dock
            .tiles_mut()
            .find(|tile| tile.window().id() == window)
            .unwrap();
        if was_normal && !tile.window().pending_sizing_mode().is_normal() {
            tile.restore_to_floating = restore_to_floating;
        }
    }

    pub fn toggle_maximized(&mut self, window: &W::Id) {
        let mut current = false;

        // We have to check the column property in case the window is in the scrolling layout and
        // both maximized and fullscreen. In this case, only the column knows whether it's
        // maximized.
        //
        // In the floating layout, windows cannot be maximized.
        if let Some(col) = self.dock.columns().find(|col| col.contains(window)) {
            current = col.is_pending_maximized();
        }

        self.set_maximized(window, !current);
    }

    pub fn toggle_window_floating(&mut self, id: Option<&W::Id>) {
        self.toggle_window_floating_inner(id, false);
    }

    /// `for_fullscreen`: a floating window going fullscreen moves into the dock (which hosts
    /// fullscreen windows) even with docking off; skipped there, `set_fullscreen()` then found
    /// no docked tile and arbor panicked on any fullscreen request.
    fn toggle_window_floating_inner(&mut self, id: Option<&W::Id>, for_fullscreen: bool) {
        let active_id = self.active_window().map(|win| win.id().clone());
        let target_is_active = id.is_none_or(|id| Some(id) == active_id.as_ref());
        let Some(id) = id.cloned().or(active_id) else {
            return;
        };

        let (_, render_pos, _) = self
            .tiles_with_render_positions()
            .find(|(tile, _, _)| *tile.window().id() == id)
            .unwrap();

        if self.floating.has_window(&id) {
            // Docking off: nothing docks (floating a docked window still works).
            if !self.options.layout.docking.enabled && !for_fullscreen {
                return;
            }
            let removed = self.floating.remove_tile(&id);
            // FIXME: compute closest pos?
            // arbor: the docked window takes focus and the docked windows come in front of
            // the floating ones, else it could dock out of sight behind them.
            self.dock.add_tile(
                None,
                removed.tile,
                true,
                removed.width,
                removed.is_full_width,
                None,
            );
            self.floating_is_active = FloatingActive::No;
        } else {
            let mut removed = self.dock.remove_tile(&id, Transaction::new());
            removed.tile.stop_move_animations();

            // Come up with a default floating position close to the tile position.
            let stored_or_default = self.floating.stored_or_default_tile_pos(&removed.tile);
            if stored_or_default.is_none() {
                let pos = render_pos + Point::from((50., 50.));
                let size = removed.tile.tile_size();
                let pos = self.floating.clamp_within_working_area(pos, size);
                let pos = self.floating.logical_to_size_frac(pos);
                removed.tile.floating_pos = Some(pos);
            }

            self.floating.add_tile(removed.tile, target_is_active);
            // Floating also takes over when the dock tree is now empty (the moved window may
            // not have been the active one, e.g. when it was minimized).
            if target_is_active || self.dock.is_empty() {
                self.floating_is_active = FloatingActive::Yes;
            }
        }

        let (tile, new_render_pos) = self
            .tiles_with_render_positions_mut(false)
            .find(|(tile, _)| *tile.window().id() == id)
            .unwrap();

        tile.animate_move_from(render_pos - new_render_pos);
    }

    pub fn set_window_floating(&mut self, id: Option<&W::Id>, floating: bool) {
        if id.map_or(self.floating_is_active.get(), |id| {
            self.floating.has_window(id)
        }) == floating
        {
            return;
        }

        self.toggle_window_floating(id);
    }

    pub fn focus_floating(&mut self) {
        if !self.floating_is_active.get() {
            self.switch_focus_floating_tiling();
        }
    }

    pub fn focus_tiling(&mut self) {
        if self.floating_is_active.get() {
            self.switch_focus_floating_tiling();
        }
    }

    pub fn switch_focus_floating_tiling(&mut self) {
        if self.floating.is_empty() {
            // If floating is empty, keep focus on scrolling.
            return;
        } else if self.dock.is_empty() {
            // If floating isn't empty but scrolling is, keep focus on floating.
            return;
        }

        self.floating_is_active = if self.floating_is_active.get() {
            FloatingActive::No
        } else {
            FloatingActive::Yes
        };
    }

    /// arbor: puts floating `id` at `rect` (tile geometry, workspace coordinates) and asks it to
    /// fill it (window zones).
    pub fn place_floating_window(&mut self, id: &W::Id, rect: Rectangle<f64, Logical>) {
        self.floating.place_window(id, rect);
    }

    /// arbor (window memory): a floating window's tile position relative to the working area's
    /// top-left, and its window size; `None` when it isn't floating here or is maximized or
    /// fullscreen.
    pub fn floating_placement(
        &self,
        id: &W::Id,
    ) -> Option<(Point<f64, Logical>, Size<i32, Logical>)> {
        let (tile, pos) = self
            .floating
            .tiles_with_offsets()
            .find(|(tile, _)| tile.window().id() == id)?;
        let win = tile.window();
        if !win.pending_sizing_mode().is_normal() {
            return None;
        }
        let size = win.expected_size().unwrap_or_else(|| win.size());
        Some((pos - self.working_area.loc, size))
    }

    pub fn move_floating_window(
        &mut self,
        id: Option<&W::Id>,
        x: PositionChange,
        y: PositionChange,
        animate: bool,
    ) {
        if id.map_or(self.floating_is_active.get(), |id| {
            self.floating.has_window(id)
        }) {
            self.floating.move_window(id, x, y, animate);
        } else {
            // If the target tile isn't floating, set its stored floating position.
            let tile = if let Some(id) = id {
                self.dock
                    .tiles_mut()
                    .find(|tile| tile.window().id() == id)
                    .unwrap()
            } else if let Some(tile) = self.dock.active_tile_mut() {
                tile
            } else {
                return;
            };

            let pos = self.floating.stored_or_default_tile_pos(tile);

            // If there's no stored floating position, we can only set both components at once, not
            // adjust.
            let pos = pos.or_else(|| {
                (matches!(
                    x,
                    PositionChange::SetFixed(_) | PositionChange::SetProportion(_)
                ) && matches!(
                    y,
                    PositionChange::SetFixed(_) | PositionChange::SetProportion(_)
                ))
                .then_some(Point::default())
            });

            let Some(mut pos) = pos else {
                return;
            };

            let working_area = self.floating.working_area();
            let available_width = working_area.size.w;
            let available_height = working_area.size.h;
            let working_area_loc = working_area.loc;

            const MAX_F: f64 = 10000.;

            match x {
                PositionChange::SetFixed(x) => pos.x = x + working_area_loc.x,
                PositionChange::SetProportion(prop) => {
                    let prop = (prop / 100.).clamp(0., MAX_F);
                    pos.x = available_width * prop + working_area_loc.x;
                }
                PositionChange::AdjustFixed(x) => pos.x += x,
                PositionChange::AdjustProportion(prop) => {
                    let current_prop = (pos.x - working_area_loc.x) / available_width.max(1.);
                    let prop = (current_prop + prop / 100.).clamp(0., MAX_F);
                    pos.x = available_width * prop + working_area_loc.x;
                }
            }
            match y {
                PositionChange::SetFixed(y) => pos.y = y + working_area_loc.y,
                PositionChange::SetProportion(prop) => {
                    let prop = (prop / 100.).clamp(0., MAX_F);
                    pos.y = available_height * prop + working_area_loc.y;
                }
                PositionChange::AdjustFixed(y) => pos.y += y,
                PositionChange::AdjustProportion(prop) => {
                    let current_prop = (pos.y - working_area_loc.y) / available_height.max(1.);
                    let prop = (current_prop + prop / 100.).clamp(0., MAX_F);
                    pos.y = available_height * prop + working_area_loc.y;
                }
            }

            let pos = self.floating.logical_to_size_frac(pos);
            tile.floating_pos = Some(pos);
        }
    }

    pub fn has_windows(&self) -> bool {
        self.windows().next().is_some()
    }

    pub fn has_window(&self, window: &W::Id) -> bool {
        self.windows().any(|win| win.id() == window)
    }

    pub fn find_wl_surface(&self, wl_surface: &WlSurface) -> Option<&W> {
        self.windows().find(|win| win.is_wl_surface(wl_surface))
    }

    pub fn find_wl_surface_mut(&mut self, wl_surface: &WlSurface) -> Option<&mut W> {
        self.windows_mut().find(|win| win.is_wl_surface(wl_surface))
    }

    /// arbor: whether the docked windows are drawn (and hit) above the floating ones: while a
    /// docked window has the focus. Otherwise a docked window behind the Desktop's floating
    /// windows could never be brought forward (BlueBubbles, Tessera reopened docked).
    pub fn dock_on_top(&self) -> bool {
        self.floating_is_active == FloatingActive::No && !self.dock.is_empty()
    }

    /// arbor: returns whether `window` on this workspace is hidden (minimized, inactive tab,
    /// desktop hidden, or behind a fullscreen window), clipped outside the visible viewport, or
    /// geometrically occluded by another visible window stacked above it.
    pub fn is_window_behind(&self, window: &W::Id) -> bool {
        if !self.has_window(window) {
            return false;
        }
        let is_floating = self.floating.has_window(window);

        let floating_visible = self.is_floating_visible()
            && !(self.floating_is_active == FloatingActive::No
                && self.dock.is_active_pending_fullscreen());

        if is_floating && !floating_visible {
            return true;
        }

        let dock_rects = self.dock.visible_tile_rects();
        let floating_rects: Vec<_> = if floating_visible {
            self.floating.visible_tile_rects().collect()
        } else {
            Vec::new()
        };

        // Topmost first, matching render_workspaces() / tiles_with_render_positions().
        let stack: Vec<(&W::Id, Rectangle<f64, Logical>)> = if self.dock_on_top() {
            dock_rects.into_iter().chain(floating_rects).collect()
        } else {
            floating_rects.into_iter().chain(dock_rects).collect()
        };

        // Not in the visible stack (minimized or hidden behind another tab in a tab group).
        let Some(target_idx) = stack.iter().position(|(id, _)| *id == window) else {
            return true;
        };
        let target_rect = stack[target_idx].1;
        let viewport = Rectangle::from_size(self.view_size);

        if is_floating {
            if !rect_overlaps_or_contains_point(target_rect, viewport) {
                return true;
            }
        } else if !rect_within_viewport(target_rect, viewport) {
            return true;
        }

        stack[..target_idx]
            .iter()
            .any(|(_, above_rect)| rect_occludes(target_rect, *above_rect))
    }

    pub fn tiles_with_render_positions(
        &self,
    ) -> impl Iterator<Item = (&Tile<W>, Point<f64, Logical>, bool)> {
        let dock = self.dock.tiles_with_render_positions();

        let floating = self.floating.tiles_with_render_positions();
        let visible = self.is_floating_visible();
        // arbor: minimized floating windows are hidden.
        let floating = floating.map(move |(tile, pos)| {
            let visible = visible && !self.floating.is_minimized(tile.window().id());
            (tile, pos, visible)
        });

        // Topmost first.
        let (first, second): (Box<dyn Iterator<Item = _>>, Box<dyn Iterator<Item = _>>) =
            if self.dock_on_top() {
                (Box::new(dock), Box::new(floating))
            } else {
                (Box::new(floating), Box::new(dock))
            };
        first.chain(second)
    }

    pub fn tiles_with_render_positions_mut(
        &mut self,
        round: bool,
    ) -> impl Iterator<Item = (&mut Tile<W>, Point<f64, Logical>)> {
        let dock_on_top = self.dock_on_top();
        let dock = self.dock.tiles_with_render_positions_mut(round);
        let floating = self.floating.tiles_with_render_positions_mut(round);
        let (first, second): (Box<dyn Iterator<Item = _>>, Box<dyn Iterator<Item = _>>) =
            if dock_on_top {
                (Box::new(dock), Box::new(floating))
            } else {
                (Box::new(floating), Box::new(dock))
            };
        first.chain(second)
    }

    pub fn tiles_with_ipc_layouts(&self) -> impl Iterator<Item = (&Tile<W>, WindowLayout)> {
        let dock = self.dock.tiles_with_ipc_layouts();
        let floating = self.floating.tiles_with_ipc_layouts();
        floating.chain(dock)
    }

    pub fn active_tile_visual_rectangle(&self) -> Option<Rectangle<f64, Logical>> {
        if self.floating_is_active.get() {
            self.floating.active_tile_visual_rectangle()
        } else {
            self.dock.active_tile_visual_rectangle()
        }
    }

    pub fn popup_target_rect(&self, window: &W::Id) -> Option<Rectangle<f64, Logical>> {
        if self.floating.has_window(window) {
            self.floating.popup_target_rect(window)
        } else {
            self.dock.popup_target_rect(window)
        }
    }

    pub fn render_scrolling<R: ArborRenderer>(
        &self,
        ctx: RenderCtx<R>,
        xray_pos: XrayPos,
        focus_ring: bool,
        push: &mut dyn FnMut(WorkspaceRenderElement<R>),
    ) {
        let scrolling_focus_ring = focus_ring && !self.floating_is_active();
        self.dock
            .render(ctx, xray_pos, scrolling_focus_ring, &mut |elem| {
                push(elem.into())
            });
    }

    pub fn render_floating<R: ArborRenderer>(
        &self,
        ctx: RenderCtx<R>,
        xray_pos: XrayPos,
        focus_ring: bool,
        push: &mut dyn FnMut(WorkspaceRenderElement<R>),
    ) {
        if !self.is_floating_visible() {
            return;
        }

        let view_rect = Rectangle::from_size(self.view_size);
        let floating_focus_ring = focus_ring && self.floating_is_active();
        self.floating
            .render(ctx, xray_pos, view_rect, floating_focus_ring, &mut |elem| {
                push(elem.into())
            });
    }

    pub fn render_shadow<R: ArborRenderer>(
        &self,
        renderer: &mut R,
        push: &mut dyn FnMut(ShadowRenderElement),
    ) {
        self.shadow.render(renderer, Point::from((0., 0.)), push);
    }

    pub fn render_background(&self) -> SolidColorRenderElement {
        SolidColorRenderElement::from_buffer(
            &self.background_buffer,
            Point::new(0., 0.),
            1.,
            Kind::Unspecified,
        )
    }

    pub fn render_above_top_layer(&self) -> bool {
        self.dock.render_above_top_layer()
    }

    pub fn is_floating_visible(&self) -> bool {
        // arbor: the Desktop is hidden (toggle-desktop) until a floating window gets focus.
        if self.desktop_hidden && self.floating_is_active != FloatingActive::Yes {
            return false;
        }
        // If the focus is on a fullscreen scrolling window, hide the floating windows.
        matches!(
            self.floating_is_active,
            FloatingActive::Yes | FloatingActive::NoButRaised
        ) || !self.render_above_top_layer()
    }

    pub fn store_unmap_snapshot_if_empty(
        &mut self,
        renderer: &mut GlesRenderer,
        xray: Option<&mut Xray>,
        xray_has_blocked_out_layers: bool,
        xray_pos: XrayPos,
        window: &W::Id,
    ) {
        let view_size = self.view_size();
        for (tile, tile_pos) in self.tiles_with_render_positions_mut(false) {
            if tile.window().id() == window {
                let view_pos = Point::from((-tile_pos.x, -tile_pos.y));
                let view_rect = Rectangle::new(view_pos, view_size);
                tile.update_render_elements(false, view_rect);
                let xray_pos = xray_pos.offset(tile_pos);
                tile.store_unmap_snapshot_if_empty(
                    renderer,
                    xray,
                    xray_has_blocked_out_layers,
                    xray_pos,
                );
                return;
            }
        }
    }

    pub fn clear_unmap_snapshot(&mut self, window: &W::Id) {
        for tile in self.tiles_mut() {
            if tile.window().id() == window {
                let _ = tile.take_unmap_snapshot();
                return;
            }
        }
    }

    pub fn start_close_animation_for_window(
        &mut self,
        renderer: &mut GlesRenderer,
        window: &W::Id,
        blocker: TransactionBlocker,
    ) {
        if self.floating.has_window(window) {
            self.floating
                .start_close_animation_for_window(renderer, window, blocker);
        } else {
            self.dock
                .start_close_animation_for_window(renderer, window, blocker);
        }
    }

    pub fn start_close_animation_for_tile(
        &mut self,
        renderer: &mut GlesRenderer,
        snapshot: TileRenderSnapshot,
        tile_size: Size<f64, Logical>,
        tile_pos: Point<f64, Logical>,
        blocker: TransactionBlocker,
    ) {
        self.floating
            .start_close_animation_for_tile(renderer, snapshot, tile_size, tile_pos, blocker);
    }

    pub fn start_open_animation(&mut self, id: &W::Id) -> bool {
        self.dock.start_open_animation(id) || self.floating.start_open_animation(id)
    }

    pub fn window_under(&self, pos: Point<f64, Logical>) -> Option<(&W, HitType)> {
        // This logic is consistent with tiles_with_render_positions().
        if self.dock_on_top() {
            if let Some(rv) = self.dock.window_under(pos) {
                return Some(rv);
            }
        }
        if self.is_floating_visible() {
            if let Some(rv) = self
                .floating
                .tiles_with_render_positions()
                .filter(|(tile, _)| !self.floating.is_minimized(tile.window().id()))
                .find_map(|(tile, tile_pos)| {
                    HitType::hit_tile(tile, tile_pos, pos).or_else(|| {
                        // arbor: the resize band around it is the window's too (no input
                        // to the client, so its cursor doesn't fight the resize cursor).
                        floating_edge_hit(tile.tile_size(), pos - tile_pos)
                            .map(|_| (tile.window(), HitType::Activate { is_tab_indicator: false }))
                    })
                })
            {
                return Some(rv);
            }
        }

        self.dock.window_under(pos)
    }

    pub fn resize_edges_under(&self, pos: Point<f64, Logical>) -> Option<ResizeEdge> {
        self.tiles_with_render_positions()
            .find_map(|(tile, tile_pos, visible)| {
                // This logic should be consistent with window_under() in when it returns Some vs.
                // None.
                if !visible {
                    return None;
                }

                let pos_within_tile = pos - tile_pos;

                if tile.hit(pos_within_tile).is_some() {
                    let size = tile.tile_size().to_f64();

                    let mut edges = ResizeEdge::empty();
                    if pos_within_tile.x < size.w / 3. {
                        edges |= ResizeEdge::LEFT;
                    } else if 2. * size.w / 3. < pos_within_tile.x {
                        edges |= ResizeEdge::RIGHT;
                    }
                    if pos_within_tile.y < size.h / 3. {
                        edges |= ResizeEdge::TOP;
                    } else if 2. * size.h / 3. < pos_within_tile.y {
                        edges |= ResizeEdge::BOTTOM;
                    }
                    return Some(edges);
                }

                None
            })
    }

    pub fn descendants_added(&mut self, id: &W::Id) -> bool {
        self.floating.descendants_added(id)
    }

    pub fn update_window(&mut self, window: &W::Id, serial: Option<Serial>) {
        if !self.floating.update_window(window, serial) {
            self.dock.update_window(window, serial);
        }
    }

    pub fn refresh(&mut self, is_active: bool, is_focused: bool) {
        // arbor: focusing a floating window shows the Desktop again; so does an empty dock tree.
        if self.desktop_hidden
            && (self.floating_is_active == FloatingActive::Yes || self.dock.is_empty())
        {
            self.desktop_hidden = false;
        }
        self.dock
            .refresh(is_active && !self.floating_is_active.get(), is_focused);
        self.floating
            .refresh(is_active && self.floating_is_active.get(), is_focused);
    }

    pub fn is_urgent(&self) -> bool {
        self.windows().any(|win| win.is_urgent())
    }

    pub fn activate_window(&mut self, window: &W::Id) -> bool {
        if self.floating.activate_window(window) {
            self.floating_is_active = FloatingActive::Yes;
            true
        } else if self.dock.activate_window(window) {
            self.floating_is_active = FloatingActive::No;
            true
        } else {
            false
        }
    }

    pub fn activate_window_without_raising(&mut self, window: &W::Id) -> bool {
        if self.floating.activate_window_without_raising(window) {
            self.floating_is_active = FloatingActive::Yes;
            true
        } else if self.dock.activate_window(window) {
            self.floating_is_active = match self.floating_is_active {
                FloatingActive::No => FloatingActive::No,
                FloatingActive::NoButRaised => FloatingActive::NoButRaised,
                FloatingActive::Yes => FloatingActive::NoButRaised,
            };
            true
        } else {
            false
        }
    }

    pub(super) fn scrolling_insert_position(&self, pos: Point<f64, Logical>) -> InsertPosition {
        self.dock.insert_position(pos)
    }

    /// arbor: the dock divider under `pos`, as a window and the edge to resize to drag it.
    /// arbor: the floating window whose resize band (just outside its frame) is under `pos`,
    /// and the edges dragging there resizes. None over a window itself, or when another
    /// floating window above covers the point.
    pub fn floating_edge_under(&self, pos: Point<f64, Logical>) -> Option<(W::Id, ResizeEdge)> {
        if !self.is_floating_visible() {
            return None;
        }
        // Docked windows on top cover the floating windows' edges.
        if self.dock_on_top() && self.dock.window_under(pos).is_some() {
            return None;
        }
        for (tile, tile_pos) in self
            .floating
            .tiles_with_render_positions()
            .filter(|(tile, _)| !self.floating.is_minimized(tile.window().id()))
        {
            if HitType::hit_tile(tile, tile_pos, pos).is_some() {
                return None;
            }
            if !tile.window().sizing_mode().is_normal() {
                continue;
            }
            if let Some(edges) = floating_edge_hit(tile.tile_size(), pos - tile_pos) {
                return Some((tile.window().id().clone(), edges));
            }
        }
        None
    }

    pub fn dock_divider_under(&self, pos: Point<f64, Logical>) -> Option<(W::Id, ResizeEdge)> {
        // Floating windows are above the dividers (unless the docked ones are on top).
        if self.is_floating_visible()
            && !self.dock_on_top()
            && self
                .floating
                .tiles_with_render_positions()
                .filter(|(tile, _)| !self.floating.is_minimized(tile.window().id()))
                .any(|(tile, tile_pos)| HitType::hit_tile(tile, tile_pos, pos).is_some())
        {
            return None;
        }
        self.dock.divider_under(pos)
    }

    /// arbor: where an interactively moved window lands. Floating windows dock only when dropped
    /// on a dock zone, and stay on the Desktop otherwise.
    pub(super) fn drop_position(
        &self,
        pos: Point<f64, Logical>,
        is_floating: bool,
        dragged: Option<Rectangle<f64, Logical>>,
    ) -> InsertPosition {
        // Docking off: every drop floats.
        if !self.options.layout.docking.enabled {
            return InsertPosition::Floating;
        }
        if is_floating {
            // The edge of another floating window (when the floating windows are on top):
            // dock the two side by side.
            if !self.dock_on_top() {
                if let Some((index, side)) = self.floating_edge_target(pos) {
                    return InsertPosition::DockBesideFloating { index, side };
                }
            }
            match self.dock.floating_drop_position(pos) {
                InsertPosition::Floating => match self
                    .floating_edge_target(pos)
                    .or_else(|| dragged.and_then(|r| self.floating_adjacent_target(r)))
                {
                    Some((index, side)) => InsertPosition::DockBesideFloating { index, side },
                    None => InsertPosition::Floating,
                },
                position => position,
            }
        } else {
            self.dock.insert_position(pos)
        }
    }

    /// arbor: the floating window (index in `floating.tiles()`) whose edge band is under
    /// `pos`, topmost first, and that edge. The middle of a window is no target (it stays a
    /// plain floating drop).
    fn floating_edge_target(&self, pos: Point<f64, Logical>) -> Option<(usize, DockSide)> {
        if !self.is_floating_visible() {
            return None;
        }
        let ids: Vec<W::Id> = self
            .floating
            .tiles()
            .map(|tile| tile.window().id().clone())
            .collect();
        for (tile, tile_pos) in self.floating.tiles_with_render_positions() {
            let id = tile.window().id();
            if self.floating.is_minimized(id) || !tile.window().sizing_mode().is_normal() {
                continue;
            }
            let rect = Rectangle::new(tile_pos, tile.tile_size());
            if !rect.contains(pos) {
                continue;
            }
            let band_x = f64::min(super::dock::LEAF_EDGE_BAND, rect.size.w / 4.);
            let band_y = f64::min(super::dock::LEAF_EDGE_BAND, rect.size.h / 4.);
            let edges = [
                (DockSide::Left, (pos.x - rect.loc.x) / band_x),
                (DockSide::Right, (rect.loc.x + rect.size.w - pos.x) / band_x),
                (DockSide::Top, (pos.y - rect.loc.y) / band_y),
                (DockSide::Bottom, (rect.loc.y + rect.size.h - pos.y) / band_y),
            ];
            let (side, d) = edges
                .into_iter()
                .min_by(|(_, a), (_, b)| f64::total_cmp(a, b))
                .unwrap();
            // Topmost window under the pointer decides, edge or not.
            if d >= 1. {
                return None;
            }
            let index = ids.iter().position(|x| x == id)?;
            return Some((index, side));
        }
        None
    }

    /// arbor: the floating window (index in `floating.tiles()`) that the dragged window's rect
    /// sits against: one of its edges within [`ADJACENT_SNAP`] of the other's opposite edge
    /// (a small gap or overlap), overlapping along that edge by at least a third of the shorter
    /// window. "Put it next to it" docks it there, wherever the pointer is.
    fn floating_adjacent_target(
        &self,
        dragged: Rectangle<f64, Logical>,
    ) -> Option<(usize, DockSide)> {
        if !self.is_floating_visible() {
            return None;
        }
        let overlap = |a0: f64, a1: f64, b0: f64, b1: f64| f64::min(a1, b1) - f64::max(a0, b0);
        let (d, r) = (dragged.loc, dragged.loc + dragged.size.to_point());
        let mut best: Option<(f64, usize, DockSide)> = None;
        for (index, tile) in self.floating.tiles().enumerate() {
            let id = tile.window().id();
            if self.floating.is_minimized(id) || !tile.window().sizing_mode().is_normal() {
                continue;
            }
            let Some((_, pos)) = self
                .floating
                .tiles_with_render_positions()
                .find(|(t, _)| t.window().id() == id)
            else {
                continue;
            };
            let size = tile.tile_size();
            let (t0, t1) = (pos, pos + size.to_point());
            let v = overlap(d.y, r.y, t0.y, t1.y);
            let h = overlap(d.x, r.x, t0.x, t1.x);
            let need_v = f64::min(dragged.size.h, size.h) / 3.;
            let need_h = f64::min(dragged.size.w, size.w) / 3.;
            let candidates = [
                (DockSide::Right, (d.x - t1.x).abs(), v >= need_v),
                (DockSide::Left, (r.x - t0.x).abs(), v >= need_v),
                (DockSide::Bottom, (d.y - t1.y).abs(), h >= need_h),
                (DockSide::Top, (r.y - t0.y).abs(), h >= need_h),
            ];
            for (side, dist, overlaps) in candidates {
                if overlaps
                    && dist <= ADJACENT_SNAP
                    && best.is_none_or(|(b, _, _)| dist < b)
                {
                    best = Some((dist, index, side));
                }
            }
        }
        best.map(|(_, index, side)| (index, side))
    }

    /// arbor: docks the `index`-th floating window (a drop target, see
    /// [`InsertPosition::DockBesideFloating`]) beside everything docked, and returns where the
    /// dropped window goes: on its `side`.
    pub(super) fn dock_floating_for_drop(
        &mut self,
        index: usize,
        side: DockSide,
    ) -> Option<DockInsert> {
        let id = self.floating.tiles().nth(index)?.window().id().clone();
        let removed = self.floating.remove_tile(&id);
        let mut tile = removed.tile;
        tile.stop_move_animations();
        tile.restore_to_floating = false;
        // Beside everything docked already, on the side away from where the new one goes.
        let root_side = match side {
            DockSide::Left => DockSide::Right,
            DockSide::Right => DockSide::Left,
            DockSide::Top => DockSide::Bottom,
            DockSide::Bottom => DockSide::Top,
        };
        let root_side = if self.dock.is_empty() { side } else { root_side };
        self.dock.add_tile_docked(
            tile,
            DockInsert {
                target: DockTarget::Root,
                side: root_side,
            },
            false,
        );
        let leaf = self.dock.leaf_id_of(&id)?;
        Some(DockInsert {
            target: DockTarget::Leaf(leaf),
            side,
        })
    }

    pub(super) fn insert_hint_area(
        &self,
        position: InsertPosition,
    ) -> Option<Rectangle<f64, Logical>> {
        if let InsertPosition::DockBesideFloating { index, side } = position {
            // The half of the target window the dropped one will take.
            let (tile, pos) = self.floating.tiles_with_render_positions().find(|(t, _)| {
                self.floating.tiles().nth(index).map(|x| x.window().id()) == Some(t.window().id())
            })?;
            let size = tile.tile_size();
            let (loc, size) = match side {
                DockSide::Left => (pos, Size::from((size.w / 2., size.h))),
                DockSide::Right => (
                    pos + Point::from((size.w / 2., 0.)),
                    Size::from((size.w / 2., size.h)),
                ),
                DockSide::Top => (pos, Size::from((size.w, size.h / 2.))),
                DockSide::Bottom => (
                    pos + Point::from((0., size.h / 2.)),
                    Size::from((size.w, size.h / 2.)),
                ),
            };
            return Some(Rectangle::new(loc, size));
        }
        self.dock.insert_hint_area(position)
    }

    pub fn interactive_resize_begin(&mut self, window: W::Id, edges: ResizeEdge) -> bool {
        if self.floating.has_window(&window) {
            self.floating.interactive_resize_begin(window, edges)
        } else {
            self.dock.interactive_resize_begin(window, edges)
        }
    }

    pub fn interactive_resize_update(
        &mut self,
        window: &W::Id,
        delta: Point<f64, Logical>,
    ) -> bool {
        if self.floating.has_window(window) {
            self.floating.interactive_resize_update(window, delta)
        } else {
            self.dock.interactive_resize_update(window, delta)
        }
    }

    pub fn interactive_resize_end(&mut self, window: Option<&W::Id>) {
        if let Some(window) = window {
            if self.floating.has_window(window) {
                self.floating.interactive_resize_end(Some(window));
            } else {
                self.dock.interactive_resize_end(Some(window));
            }
        } else {
            self.floating.interactive_resize_end(None);
            self.dock.interactive_resize_end(None);
        }
    }

    pub fn floating_is_active(&self) -> bool {
        self.floating_is_active.get()
    }

    pub fn floating_logical_to_size_frac(
        &self,
        logical_pos: Point<f64, Logical>,
    ) -> Point<f64, SizeFrac> {
        self.floating.logical_to_size_frac(logical_pos)
    }

    pub fn working_area(&self) -> Rectangle<f64, Logical> {
        self.working_area
    }

    pub fn layout_config(&self) -> Option<&arbor_config::LayoutPart> {
        self.layout_config.as_ref()
    }

    pub fn floating(&self) -> &FloatingSpace<W> {
        &self.floating
    }

    #[cfg(test)]
    pub fn verify_invariants(&self, move_win_id: Option<&W::Id>) {
        use approx::assert_abs_diff_eq;

        let scale = self.scale.fractional_scale();
        assert!(scale > 0.);
        assert!(scale.is_finite());

        let options = Options::clone(&self.base_options)
            .with_merged_layout(self.layout_config.as_ref())
            .adjusted_for_scale(scale);
        assert_eq!(
            &*self.options, &options,
            "options must be base options adjusted for scale"
        );

        assert!(self.view_size.w > 0.);
        assert!(self.view_size.h > 0.);

        assert_eq!(self.background_buffer.size(), self.view_size);
        assert_eq!(
            self.background_buffer.color().components(),
            options.layout.background_color.to_array_unpremul(),
        );

        assert_eq!(self.view_size, self.dock.view_size());
        assert_eq!(self.working_area, self.dock.parent_area());
        assert_eq!(&self.clock, self.dock.clock());
        assert!(Rc::ptr_eq(&self.options, self.dock.options()));
        self.dock.verify_invariants();

        assert_eq!(self.view_size, self.floating.view_size());
        assert_eq!(self.working_area, self.floating.working_area());
        assert_eq!(&self.clock, self.floating.clock());
        assert!(Rc::ptr_eq(&self.options, self.floating.options()));
        self.floating.verify_invariants();

        if self.floating.is_empty() {
            assert!(
                !self.floating_is_active.get(),
                "when floating is empty it must never be active"
            );
        } else if self.dock.is_empty() {
            assert!(
                self.floating_is_active.get(),
                "when scrolling is empty but floating isn't, floating should be active"
            );
        }

        for (tile, tile_pos, visible) in self.tiles_with_render_positions() {
            if Some(tile.window().id()) != move_win_id {
                assert_eq!(tile.interactive_move_offset, Point::from((0., 0.)));
            }

            let rounded_pos = tile_pos.to_physical_precise_round(scale).to_logical(scale);

            // Tile positions must be rounded to physical pixels.
            assert_abs_diff_eq!(tile_pos.x, rounded_pos.x, epsilon = 1e-5);
            assert_abs_diff_eq!(tile_pos.y, rounded_pos.y, epsilon = 1e-5);

            if let Some(alpha) = &tile.alpha_animation {
                let anim = &alpha.anim;
                if visible {
                    assert_eq!(anim.to(), 1., "visible tiles can animate alpha only to 1");
                }

                assert!(
                    !alpha.hold_after_done,
                    "tiles in the layout cannot have held alpha animation"
                );
            }
        }
    }
}

pub(super) fn compute_working_area(output: &Output) -> Rectangle<f64, Logical> {
    layer_map_for_output(output).non_exclusive_zone().to_f64()
}

fn compute_workspace_shadow_config(
    config: arbor_config::WorkspaceShadow,
    view_size: Size<f64, Logical>,
) -> arbor_config::Shadow {
    // Gaps between workspaces are a multiple of the view height, so shadow settings should also be
    // normalized to the view height to prevent them from overlapping on lower resolutions.
    let norm = view_size.h / 1080.;

    let mut config = arbor_config::Shadow::from(config);
    config.softness *= norm;
    config.spread *= norm;
    config.offset.x.0 *= norm;
    config.offset.y.0 *= norm;

    config
}

/// Minimum overlap (in logical pixels) along both axes to count as genuine occlusion rather than
/// touching edges or 1px integer/fractional-scale zone rounding at a shared seam.
const OVERLAP_EPS: f64 = 1.0;

/// Tolerance (in logical pixels) when checking whether a docked tile fits inside the viewport.
const VIEWPORT_EPS: f64 = 1.0;

fn rects_overlap(a: Rectangle<f64, Logical>, b: Rectangle<f64, Logical>) -> bool {
    let left = f64::max(a.loc.x, b.loc.x);
    let right = f64::min(a.loc.x + a.size.w, b.loc.x + b.size.w);
    let top = f64::max(a.loc.y, b.loc.y);
    let bottom = f64::min(a.loc.y + a.size.h, b.loc.y + b.size.h);
    (right - left) > OVERLAP_EPS && (bottom - top) > OVERLAP_EPS
}

fn rect_occludes(target: Rectangle<f64, Logical>, above: Rectangle<f64, Logical>) -> bool {
    if above.size.w <= 0. || above.size.h <= 0. {
        return false;
    }
    if target.size.w <= 0. || target.size.h <= 0. {
        return above.contains(target.loc);
    }
    rects_overlap(target, above)
}

fn rect_overlaps_or_contains_point(
    target: Rectangle<f64, Logical>,
    viewport: Rectangle<f64, Logical>,
) -> bool {
    if target.size.w <= 0. || target.size.h <= 0. {
        return viewport.contains(target.loc);
    }
    rects_overlap(target, viewport)
}

fn rect_within_viewport(
    inner: Rectangle<f64, Logical>,
    viewport: Rectangle<f64, Logical>,
) -> bool {
    if inner.size.w <= 0. || inner.size.h <= 0. {
        return viewport.contains(inner.loc);
    }
    inner.loc.x >= viewport.loc.x - VIEWPORT_EPS
        && inner.loc.y >= viewport.loc.y - VIEWPORT_EPS
        && inner.loc.x + inner.size.w <= viewport.loc.x + viewport.size.w + VIEWPORT_EPS
        && inner.loc.y + inner.size.h <= viewport.loc.y + viewport.size.h + VIEWPORT_EPS
}

/// arbor: how far outside a floating window's frame its edges can be grabbed to resize it, and
/// how far along an edge from a corner still grabs the corner.
const FLOATING_EDGE_BAND: f64 = 6.;
const FLOATING_CORNER_REACH: f64 = 16.;

/// arbor: the edges a point (relative to a floating tile) is the resize band of, if any: a band
/// `FLOATING_EDGE_BAND` wide just outside the tile, corners reaching `FLOATING_CORNER_REACH`
/// along each side.
fn floating_edge_hit(size: Size<f64, Logical>, p: Point<f64, Logical>) -> Option<ResizeEdge> {
    let b = FLOATING_EDGE_BAND;
    let inside = p.x >= 0. && p.y >= 0. && p.x < size.w && p.y < size.h;
    if inside || p.x < -b || p.y < -b || p.x >= size.w + b || p.y >= size.h + b {
        return None;
    }
    // (The point is outside the tile, so at least one side applies; near a corner, both.)
    let c = FLOATING_CORNER_REACH;
    let mut edges = ResizeEdge::empty();
    if p.x < c.min(size.w / 2.) {
        edges |= ResizeEdge::LEFT;
    } else if p.x >= size.w - c.min(size.w / 2.) {
        edges |= ResizeEdge::RIGHT;
    }
    if p.y < c.min(size.h / 2.) {
        edges |= ResizeEdge::TOP;
    } else if p.y >= size.h - c.min(size.h / 2.) {
        edges |= ResizeEdge::BOTTOM;
    }
    (!edges.is_empty()).then_some(edges)
}

#[cfg(test)]
mod floating_edge_tests {
    use super::*;

    #[test]
    fn bands_and_corners() {
        let size = Size::from((400., 300.));
        let at = |x: f64, y: f64| floating_edge_hit(size, Point::from((x, y)));
        assert_eq!(at(10., 10.), None, "inside");
        assert_eq!(at(-20., 100.), None, "too far");
        assert_eq!(at(-3., 150.), Some(ResizeEdge::LEFT));
        assert_eq!(at(403., 150.), Some(ResizeEdge::RIGHT));
        assert_eq!(at(200., -3.), Some(ResizeEdge::TOP));
        assert_eq!(at(200., 303.), Some(ResizeEdge::BOTTOM));
        assert_eq!(at(-3., -3.), Some(ResizeEdge::TOP_LEFT));
        assert_eq!(at(-3., 10.), Some(ResizeEdge::TOP_LEFT), "near the corner along the side");
        assert_eq!(at(395., 303.), Some(ResizeEdge::BOTTOM_RIGHT));
        assert_eq!(at(403., 295.), Some(ResizeEdge::BOTTOM_RIGHT));
    }
}
