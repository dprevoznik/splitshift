"""Convert the indexed title PNG into the CGB renderer's bank-one tiles."""
from pathlib import Path

from PIL import Image

ARTWORK = Path(__file__).resolve().parent
FIRST_TILE = 80
TILE_LIMIT = 256 - FIRST_TILE
WIDTH, HEIGHT = 128, 120

image = Image.open(ARTWORK / "orbit-title.png")
if image.mode != "P" or image.size != (WIDTH, HEIGHT):
    raise ValueError("Title art must be a 128 × 120 indexed PNG")

tiles = {}
tilemap = []
for y in range(0, HEIGHT, 8):
    for x in range(0, WIDTH, 8):
        pixels = list(image.crop((x, y, x + 8, y + 8)).getdata())
        if max(pixels) > 3:
            raise ValueError(f"Palette index exceeds 3 in tile at ({x}, {y})")
        tile = bytes(
            sum(((pixels[row * 8 + col] >> plane) & 1) << (7 - col) for col in range(8))
            for row in range(8)
            for plane in range(2)
        )
        tilemap.append(tiles.setdefault(tile, FIRST_TILE + len(tiles)))

if len(tiles) > TILE_LIMIT:
    raise ValueError(f"Title uses {len(tiles)} unique tiles, limit is {TILE_LIMIT}")

data_rows = ["    " + ", ".join(f"0x{value:02x}" for value in tile) + "," for tile in tiles]
map_rows = [
    "    " + ", ".join(map(str, tilemap[i:i + 16])) + ","
    for i in range(0, len(tilemap), 16)
]
header = ARTWORK.parent / "plugins/orbit/engine/src/orbit_title.h"
header.write_text("\n".join([
    "/* Native 2bpp tiles from artwork/orbit-title.png. */",
    f"#define TITLE_TILE_COUNT {len(tiles)}",
    "static const uint8_t title_tiles[] = {",
    *data_rows,
    "};",
    "static const uint8_t title_map[] = {",
    *map_rows,
    "};",
    "",
]))
