"""Convert an unmodified xwd capture from WSLg into PNG (format conversion only)."""
import struct
import sys
from pathlib import Path
from PIL import Image

source = Path(sys.argv[1])
data = source.read_bytes()
fields = struct.unpack_from(">25I", data)
header_size, version, pixmap_format, depth = fields[:4]
width, height = fields[4:6]
byte_order, bits_per_pixel, stride = fields[7], fields[11], fields[12]
red_mask, green_mask, blue_mask, ncolors = fields[14], fields[15], fields[16], fields[19]
assert (version, pixmap_format, depth, byte_order, bits_per_pixel) == (7, 2, 24, 0, 32)
assert (red_mask, green_mask, blue_mask) == (0xFF0000, 0xFF00, 0xFF)
offset = header_size + ncolors * 12
raw = data[offset:offset + stride * height]
assert len(raw) == stride * height
image = Image.frombytes("RGB", (width, height), raw, "raw", "BGRX", stride, 1)
image.save(source.with_suffix(".png"))
