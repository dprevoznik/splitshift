"""Pack the three indexed marquee frames into one bank-one tileset."""
from pathlib import Path

from PIL import Image

ARTWORK = Path(__file__).resolve().parent
WIDTH, HEIGHT = 160, 144
FOCUS_COUNT = 3
FIRST_TILE, END_TILE = 16, 246
FIRST_MENU_ROW, LAST_MENU_ROW = 11, 16
COLUMNS = WIDTH // 8

with Image.open(ARTWORK / "orbit-marquee.png") as image:
    if image.mode != "P" or image.size != (WIDTH, HEIGHT * FOCUS_COUNT):
        raise ValueError("Marquee art must stack three 160 × 144 indexed screens")
    palette = image.getpalette()[:12]
    palette_rows = [
        "    RGB(" + ", ".join(str(value >> 3) for value in palette[i:i + 3]) + "),"
        for i in range(0, 12, 3)
    ]
    tiles = {}
    maps = []
    for focus in range(FOCUS_COUNT):
        tilemap = []
        top = focus * HEIGHT
        for y in range(top, top + HEIGHT, 8):
            for x in range(0, WIDTH, 8):
                pixels = image.crop((x, y, x + 8, y + 8)).tobytes()
                if max(pixels) > 3:
                    raise ValueError(f"Palette index exceeds 3 in tile at ({x}, {y})")
                tile = bytes(
                    sum(((pixels[row * 8 + col] >> plane) & 1) << (7 - col) for col in range(8))
                    for row in range(8)
                    for plane in range(2)
                )
                tilemap.append(tiles.setdefault(tile, FIRST_TILE + len(tiles)))
        maps.append(tilemap)

if FIRST_TILE + len(tiles) > END_TILE:
    raise ValueError(f"Marquee uses {len(tiles)} unique tiles, limit is {END_TILE - FIRST_TILE}")

below = (LAST_MENU_ROW + 1) * COLUMNS
above = FIRST_MENU_ROW * COLUMNS
if any(frame[:above] != maps[0][:above] or frame[below:] != maps[0][below:] for frame in maps[1:]):
    raise ValueError("Changing menu focus must only affect marquee tile rows 11 through 16")

data_rows = ["    " + ", ".join(f"0x{value:02x}" for value in tile) + "," for tile in tiles]
map_rows = []
for tilemap in maps:
    map_rows.append("    {")
    map_rows.extend(
        "        " + ", ".join(map(str, tilemap[i:i + COLUMNS])) + ","
        for i in range(0, len(tilemap), COLUMNS)
    )
    map_rows.append("    },")

header = ARTWORK.parent / "plugins/orbit/engine/src/orbit_marquee.h"
header.write_text("\n".join([
    "/* Native 2bpp tiles from artwork/orbit-marquee.png. */",
    f"#define MARQUEE_FIRST_TILE {FIRST_TILE}",
    f"#define MARQUEE_TILE_COUNT {len(tiles)}",
    "",
    "static const uint16_t marquee_palette[4] = {",
    *palette_rows,
    "};",
    "",
    "static const uint8_t marquee_tiles[] = {",
    *data_rows,
    "};",
    "",
    "static const uint8_t marquee_maps[3][360] = {",
    *map_rows,
    "};",
    "",
]))
