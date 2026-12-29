"""Keyboard, mouse, and window event types and input polling."""

from __future__ import annotations

from ._glsim import (
    EventType,
    Input,
    KeyCode,
    KeyPressEvent,
    KeyReleaseEvent,
    KeyTypeEvent,
    MouseButton,
    MouseMoveEvent,
    MousePressEvent,
    MouseReleaseEvent,
    MouseScrollEvent,
    WindowCloseEvent,
    WindowMinimizeEvent,
    WindowResizeEvent,
    subscribe_event,
    unsubscribe_event,
)

__all__ = [
    "KeyCode",
    "MouseButton",
    "EventType",
    "WindowResizeEvent",
    "WindowMinimizeEvent",
    "WindowCloseEvent",
    "KeyPressEvent",
    "KeyReleaseEvent",
    "KeyTypeEvent",
    "MouseMoveEvent",
    "MouseScrollEvent",
    "MousePressEvent",
    "MouseReleaseEvent",
    "subscribe_event",
    "unsubscribe_event",
    "Input",
]
