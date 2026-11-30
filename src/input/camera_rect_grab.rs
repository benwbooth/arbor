//! arbor: zoom the camera to a rectangle dragged with the pointer (Mod+Shift+drag, or
//! `camera-zoom-to-rectangle` then a drag). Escape or another button cancels.

use smithay::backend::input::ButtonState;
use smithay::input::pointer::{
    AxisFrame, ButtonEvent, CursorIcon, CursorImageStatus, GestureHoldBeginEvent,
    GestureHoldEndEvent, GesturePinchBeginEvent, GesturePinchEndEvent, GesturePinchUpdateEvent,
    GestureSwipeBeginEvent, GestureSwipeEndEvent, GestureSwipeUpdateEvent,
    GrabStartData as PointerGrabStartData, MotionEvent, PointerGrab, PointerInnerHandle,
    RelativeMotionEvent,
};
use smithay::input::SeatHandler;
use smithay::output::Output;
use smithay::utils::{Logical, Point, Rectangle, Size};

use crate::arbor::State;
use crate::render_helpers::solid_color::{SolidColorBuffer, SolidColorRenderElement};

const BTN_LEFT: u32 = 0x110;
const EDGE: f64 = 2.;

/// The rectangle being dragged, drawn over its output.
pub struct CameraRectPick {
    pub output: Output,
    /// Output-local start of the drag; `None` until the button goes down.
    pub start: Option<Point<f64, Logical>>,
    pub end: Point<f64, Logical>,
    fill: SolidColorBuffer,
    edges: [SolidColorBuffer; 4],
}

impl CameraRectPick {
    fn new(output: Output, start: Option<Point<f64, Logical>>, end: Point<f64, Logical>) -> Self {
        let accent = [0.24, 0.68, 0.91, 1.];
        let mut pick = Self {
            output,
            start,
            end,
            fill: SolidColorBuffer::new((0., 0.), [0.24, 0.68, 0.91, 0.18]),
            edges: std::array::from_fn(|_| SolidColorBuffer::new((0., 0.), accent)),
        };
        pick.update();
        pick
    }

    /// The dragged rectangle, output-local.
    pub fn rect(&self) -> Option<Rectangle<f64, Logical>> {
        let start = self.start?;
        let loc = Point::from((start.x.min(self.end.x), start.y.min(self.end.y)));
        let size = Size::from(((start.x - self.end.x).abs(), (start.y - self.end.y).abs()));
        Some(Rectangle::new(loc, size))
    }

    fn update(&mut self) {
        let size = self.rect().map_or(Size::from((0., 0.)), |r| r.size);
        self.fill.resize(size);
        self.edges[0].resize((size.w, EDGE));
        self.edges[1].resize((size.w, EDGE));
        self.edges[2].resize((EDGE, size.h));
        self.edges[3].resize((EDGE, size.h));
    }

    pub fn render(&self, output: &Output, push: &mut dyn FnMut(SolidColorRenderElement)) {
        if *output != self.output {
            return;
        }
        let Some(r) = self.rect() else {
            return;
        };
        let kind = smithay::backend::renderer::element::Kind::Unspecified;
        let locs = [
            r.loc,
            r.loc + Point::from((0., r.size.h - EDGE)),
            r.loc,
            r.loc + Point::from((r.size.w - EDGE, 0.)),
        ];
        for (buf, loc) in self.edges.iter().zip(locs) {
            push(SolidColorRenderElement::from_buffer(buf, loc, 1., kind));
        }
        push(SolidColorRenderElement::from_buffer(
            &self.fill, r.loc, 1., kind,
        ));
    }
}

impl State {
    /// Starts the rectangle zoom. From a mouse bind (the left button is down) the drag starts
    /// right away; from a key or IPC it waits for the press.
    pub fn start_camera_rect_pick(&mut self) {
        let pointer = self.arbor.seat.get_pointer().unwrap();
        let location = pointer.current_location();
        let Some((output, pos)) = self.arbor.output_under(location) else {
            return;
        };
        let output = output.clone();
        // A mouse bind suppressed the release; this grab wants it.
        let dragging = self.arbor.suppressed_buttons.remove(&BTN_LEFT);
        let start = dragging.then_some(pos);
        self.arbor.camera_rect = Some(CameraRectPick::new(output, start, pos));
        let start_data = PointerGrabStartData {
            focus: None,
            button: BTN_LEFT,
            location,
        };
        let grab = CameraRectGrab { start_data };
        pointer.set_grab(
            self,
            grab,
            smithay::utils::SERIAL_COUNTER.next_serial(),
            smithay::input::pointer::Focus::Clear,
        );
        self.arbor
            .cursor_manager
            .set_cursor_image(CursorImageStatus::Named(CursorIcon::Crosshair));
        self.arbor.queue_redraw_all();
    }

    fn camera_rect_update(&mut self, location: Point<f64, Logical>) {
        let Some(pick) = self.arbor.camera_rect.as_mut() else {
            return;
        };
        let Some(geo) = self.arbor.global_space.output_geometry(&pick.output) else {
            return;
        };
        let geo = geo.to_f64();
        let local = location - geo.loc;
        pick.end = Point::from((local.x.clamp(0., geo.size.w), local.y.clamp(0., geo.size.h)));
        pick.update();
        self.arbor.queue_redraw_all();
    }
}

pub struct CameraRectGrab {
    start_data: PointerGrabStartData<State>,
}

impl CameraRectGrab {
    fn on_ungrab(&mut self, state: &mut State) {
        state.arbor.camera_rect = None;
        state
            .arbor
            .cursor_manager
            .set_cursor_image(CursorImageStatus::default_named());
        state.arbor.queue_redraw_all();
    }
}

impl PointerGrab<State> for CameraRectGrab {
    fn motion(
        &mut self,
        data: &mut State,
        handle: &mut PointerInnerHandle<'_, State>,
        _focus: Option<(<State as SeatHandler>::PointerFocus, Point<f64, Logical>)>,
        event: &MotionEvent,
    ) {
        handle.motion(data, None, event);
        data.camera_rect_update(event.location);
    }

    fn relative_motion(
        &mut self,
        data: &mut State,
        handle: &mut PointerInnerHandle<'_, State>,
        _focus: Option<(<State as SeatHandler>::PointerFocus, Point<f64, Logical>)>,
        event: &RelativeMotionEvent,
    ) {
        handle.relative_motion(data, None, event);
    }

    fn button(
        &mut self,
        data: &mut State,
        handle: &mut PointerInnerHandle<'_, State>,
        event: &ButtonEvent,
    ) {
        let location = handle.current_location();
        let Some(pick) = data.arbor.camera_rect.as_mut() else {
            handle.unset_grab(self, data, event.serial, event.time, true);
            return;
        };
        if event.button != BTN_LEFT {
            // Another button cancels.
            if event.state == ButtonState::Pressed {
                data.arbor.suppressed_buttons.insert(event.button);
            }
            handle.unset_grab(self, data, event.serial, event.time, true);
            return;
        }
        match event.state {
            ButtonState::Pressed => {
                if pick.start.is_none() {
                    if let Some(geo) = data.arbor.global_space.output_geometry(&pick.output) {
                        let local = location - geo.loc.to_f64();
                        pick.start = Some(local);
                        pick.end = local;
                    }
                }
            }
            ButtonState::Released => {
                if let Some(rect) = pick.rect() {
                    let output = pick.output.clone();
                    data.arbor.layout.camera_frame_output_rect(&output, rect);
                }
                handle.unset_grab(self, data, event.serial, event.time, true);
            }
        }
    }

    fn axis(
        &mut self,
        data: &mut State,
        handle: &mut PointerInnerHandle<'_, State>,
        details: AxisFrame,
    ) {
        handle.axis(data, details);
    }

    fn frame(&mut self, data: &mut State, handle: &mut PointerInnerHandle<'_, State>) {
        handle.frame(data);
    }

    fn gesture_swipe_begin(
        &mut self,
        data: &mut State,
        handle: &mut PointerInnerHandle<'_, State>,
        event: &GestureSwipeBeginEvent,
    ) {
        handle.gesture_swipe_begin(data, event);
    }

    fn gesture_swipe_update(
        &mut self,
        data: &mut State,
        handle: &mut PointerInnerHandle<'_, State>,
        event: &GestureSwipeUpdateEvent,
    ) {
        handle.gesture_swipe_update(data, event);
    }

    fn gesture_swipe_end(
        &mut self,
        data: &mut State,
        handle: &mut PointerInnerHandle<'_, State>,
        event: &GestureSwipeEndEvent,
    ) {
        handle.gesture_swipe_end(data, event);
    }

    fn gesture_pinch_begin(
        &mut self,
        data: &mut State,
        handle: &mut PointerInnerHandle<'_, State>,
        event: &GesturePinchBeginEvent,
    ) {
        handle.gesture_pinch_begin(data, event);
    }

    fn gesture_pinch_update(
        &mut self,
        data: &mut State,
        handle: &mut PointerInnerHandle<'_, State>,
        event: &GesturePinchUpdateEvent,
    ) {
        handle.gesture_pinch_update(data, event);
    }

    fn gesture_pinch_end(
        &mut self,
        data: &mut State,
        handle: &mut PointerInnerHandle<'_, State>,
        event: &GesturePinchEndEvent,
    ) {
        handle.gesture_pinch_end(data, event);
    }

    fn gesture_hold_begin(
        &mut self,
        data: &mut State,
        handle: &mut PointerInnerHandle<'_, State>,
        event: &GestureHoldBeginEvent,
    ) {
        handle.gesture_hold_begin(data, event);
    }

    fn gesture_hold_end(
        &mut self,
        data: &mut State,
        handle: &mut PointerInnerHandle<'_, State>,
        event: &GestureHoldEndEvent,
    ) {
        handle.gesture_hold_end(data, event);
    }

    fn start_data(&self) -> &PointerGrabStartData<State> {
        &self.start_data
    }

    fn unset(&mut self, data: &mut State) {
        self.on_ungrab(data);
    }
}
