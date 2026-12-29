"""Vector, matrix, and color math types."""

from __future__ import annotations

from ._glsim import (
    COLOR_BLACK,
    COLOR_BLUE,
    COLOR_CYAN,
    COLOR_GRAY,
    COLOR_GREEN,
    COLOR_MAGENTA,
    COLOR_ORANGE,
    COLOR_RED,
    COLOR_TRANSPARENT,
    COLOR_WHITE,
    COLOR_YELLOW,
    Color,
    Mat4,
    Vec2f,
    Vec2u,
    Vec3f,
    Vec3u,
    Vec4f,
)

__all__ = [
    "Vec2u",
    "Vec2f",
    "Vec3u",
    "Vec3f",
    "Vec4f",
    "Mat4",
    "Color",
    "COLOR_BLACK",
    "COLOR_WHITE",
    "COLOR_RED",
    "COLOR_GREEN",
    "COLOR_BLUE",
    "COLOR_YELLOW",
    "COLOR_CYAN",
    "COLOR_MAGENTA",
    "COLOR_GRAY",
    "COLOR_ORANGE",
    "COLOR_TRANSPARENT",
]
