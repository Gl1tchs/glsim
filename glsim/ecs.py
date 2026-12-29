"""Entity-component-system core types, world management, and array backend controls."""

from __future__ import annotations

from ._glsim import (
    INVALID_ASSET_HANDLE,
    AssetHandle,
    Entity,
    Registry,
    System,
    Timer,
    World,
    get_array_backend,
    set_array_backend,
)

__all__ = [
    "AssetHandle",
    "INVALID_ASSET_HANDLE",
    "Entity",
    "Registry",
    "System",
    "World",
    "Timer",
    "set_array_backend",
    "get_array_backend",
]
