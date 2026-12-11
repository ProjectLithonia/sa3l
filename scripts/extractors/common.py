"""Common helpers for deterministic Tier B asset extraction from baserom_sa3.gba."""

import hashlib
import os
import struct
from pathlib import Path
from typing import List, Optional

ROM_SHA1 = "685af3a2dc0f1b3f8922e73ec42c1dc92e210e39"


def load_rom(rom_path: str = "baserom_sa3.gba") -> bytes:
    """Load and verify baserom_sa3.gba against the expected SHA1."""
    path = Path(rom_path)
    if not path.is_file():
        raise FileNotFoundError(
            f"Missing ROM file '{rom_path}'. Supply a Sonic Advance 3 (Europe) ROM."
        )
    data = path.read_bytes()
    digest = hashlib.sha1(data).hexdigest()
    if digest != ROM_SHA1:
        raise ValueError(
            f"SHA1 mismatch for '{rom_path}': expected {ROM_SHA1}, got {digest}"
        )
    return data


def write_if_changed(path: Path, content: str) -> bool:
    """Write content to path only if missing or changed. Returns True if written."""
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.is_file():
        existing = path.read_text(encoding="utf-8")
        if existing == content:
            return False
    path.write_text(content, encoding="utf-8")
    return True


def write_bytes_if_changed(path: Path, data: bytes) -> bool:
    """Write binary data to path only if missing or changed. Returns True if written."""
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.is_file():
        existing = path.read_bytes()
        if existing == data:
            return False
    path.write_bytes(data)
    return True


_INCBIN_MACROS = {
    "u8": "INCBIN_U8",
    "u16": "INCBIN_U16",
    "u32": "INCBIN_U32",
    "s8": "INCBIN_S8",
    "s16": "INCBIN_S16",
    "s32": "INCBIN_S32",
}


def format_incbin_array(
    ctype: str,
    name: str,
    paths: List[str],
    align: Optional[int] = None,
    static: bool = False,
    elem_count: Optional[int] = None,
) -> str:
    """Format an INCBIN_* array declaration referencing compiled binary assets."""
    if ctype not in _INCBIN_MACROS:
        raise ValueError(f"Unsupported INCBIN ctype: {ctype}")
    macro = _INCBIN_MACROS[ctype]
    attr = _align_attr(align)
    qual = "static const" if static else "const"
    size_expr = f"0x{elem_count:X}" if elem_count is not None else ""
    if len(paths) == 1:
        return f'{qual} {ctype} {name}[{size_expr}]{attr} = {macro}("{paths[0]}");'
    joined = ",\n".join(f'    "{p}"' for p in paths)
    return f"{qual} {ctype} {name}[{size_expr}]{attr} = {macro}(\n{joined}\n);"


def _align_attr(align: Optional[int]) -> str:
    if align is None:
        return ""
    return f" __attribute__((aligned({align})))"


def format_u8_array(
    name: str, data: bytes, align: Optional[int] = None, static: bool = False
) -> str:
    """Format raw bytes as a const u8 C array (16 elements per line)."""
    hex_bytes = [f"0x{b:02X}" for b in data]
    lines = [
        "    " + ", ".join(hex_bytes[i : i + 16]) + ","
        for i in range(0, len(hex_bytes), 16)
    ]
    attr = _align_attr(align)
    qual = "static const" if static else "const"
    header = f"{qual} u8 {name}[0x{len(data):X}]{attr} = {{"
    return "\n".join([header, *lines, "};"])


def format_u16_array(name: str, data: bytes, align: Optional[int] = None) -> str:
    """Format little-endian u16 data as a const u16 C array (16 elements per line)."""
    if len(data) % 2 != 0:
        raise ValueError(f"{name}: u16 array size 0x{len(data):X} is not a multiple of 2")
    vals = [f"0x{v:04X}" for (v,) in struct.iter_unpack("<H", data)]
    lines = [
        "    " + ", ".join(vals[i : i + 16]) + ","
        for i in range(0, len(vals), 16)
    ]
    attr = _align_attr(align)
    header = f"const u16 {name}[0x{len(vals):X}]{attr} = {{"
    return "\n".join([header, *lines, "};"])


def format_u32_array(name: str, data: bytes, align: Optional[int] = None) -> str:
    """Format little-endian u32 data as a const u32 C array (8 elements per line)."""
    if len(data) % 4 != 0:
        raise ValueError(f"{name}: u32 array size 0x{len(data):X} is not a multiple of 4")
    vals = [f"0x{v:08X}" for (v,) in struct.iter_unpack("<I", data)]
    lines = [
        "    " + ", ".join(vals[i : i + 8]) + ","
        for i in range(0, len(vals), 8)
    ]
    attr = _align_attr(align)
    header = f"const u32 {name}[0x{len(vals):X}]{attr} = {{"
    return "\n".join([header, *lines, "};"])
