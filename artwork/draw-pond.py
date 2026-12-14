"""Draw the Pond arena and sprite cels at native Game Boy Color resolution."""
from pathlib import Path
from random import Random

from PIL import Image, ImageDraw


OUTPUT = Path(__file__).resolve().parent
WATER = ((2, 7, 8), (3, 11, 12), (6, 16, 13), (11, 21, 15))
FROG = ((0, 0, 0), (2, 8, 5), (9, 25, 11), (29, 31, 17))
FLY = ((0, 0, 0), (8, 7, 16), (14, 17, 28), (27, 29, 31))


def indexed(size, colors):
    image = Image.new("P", size)
    image.putpalette([round(channel * 255 / 31) for color in colors for channel in color])
    return image


def sprite(rows, colors):
    image = indexed((len(rows[0]), len(rows)), colors)
    image.putdata([int(pixel) if pixel != "." else 0 for row in rows for pixel in row])
    image.info["transparency"] = 0
    return image


def lily_pad(draw, x, y, width, height, direction):
    """Draw a cupped leaf with a notched rim, central stem and radial veins."""
    left, top = x - width // 2, y - height // 2
    right, bottom = left + width, top + height
    silhouette = Image.new("1", (136, 136))
    mask = ImageDraw.Draw(silhouette)
    mask.ellipse((left, top, right, bottom), fill=1)
    mask.polygon(
        ((x, y), (x + direction * (width // 2 + 2), y - 5),
         (x + direction * (width // 2 + 2), y + 1)),
        fill=0,
    )
    for row in range(top, bottom + 1):
        for col in range(left, right + 1):
            if silhouette.getpixel((col, row)):
                contour = not all(
                    silhouette.getpixel((col + dx, row + dy))
                    for dx, dy in ((-1, 0), (1, 0), (0, -1), (0, 1))
                )
                is_sunlit = row <= y - (col - x) // 4
                color = (3 if is_sunlit else 2) if contour else (2 if is_sunlit else 1)
                draw.point((col, row), fill=color)
    for dx, dy in ((-width // 3, 0), (-width // 4, -height // 3),
                   (0, -height // 3), (width // 4, height // 4), (0, height // 3)):
        draw.line((x, y, x + dx, y + dy), fill=1)
    draw.line((x, y, x - direction * (width // 2 - 2), y - 2), fill=3)


def draw_arena():
    arena = indexed((136, 136), WATER)
    draw = ImageDraw.Draw(arena)
    # The bank casts irregular color bands into the open water.
    draw.polygon([(0, 7), (43, 7), (38, 14), (23, 20), (19, 27),
                  (9, 29), (0, 40)], fill=1)
    draw.polygon([(135, 75), (119, 88), (115, 102), (100, 105),
                  (101, 114), (85, 121), (81, 134), (135, 134)], fill=1)
    draw.line([(0, 43), (11, 33), (23, 30), (24, 22), (39, 16)], fill=2)
    draw.line([(80, 133), (83, 121), (98, 113), (97, 106), (114, 100)], fill=2)

    for x, y, width, height in (
        (20, 43, 21, 7), (50, 32, 22, 8), (85, 34, 17, 6),
        (108, 65, 23, 8), (28, 86, 23, 9), (44, 108, 23, 9),
        (66, 102, 19, 6), (65, 121, 25, 9), (101, 92, 16, 8),
    ):
        draw.arc((x - width // 2, y, x + width // 2, y + height), 22, 154, fill=1)
        draw.arc((x - width // 2 + 2, y - 1, x + width // 2 - 2, y + height - 3),
                 36, 145, fill=2)

    # Reflections break into small horizontal clusters between the larger shapes.
    rng = Random(931)
    for y in range(17, 129, 5):
        left = 12 + rng.randrange(48)
        width = rng.randrange(3, 12)
        if y % 3 == 0:
            draw.line((left, y, left + width, y), fill=1)
            draw.point((left + width + 3, y), fill=2)

    for polygon in (
        [(3, 13), (9, 8), (17, 8), (20, 13), (16, 18), (7, 19)],
        [(104, 116), (109, 112), (119, 110), (125, 113), (126, 118), (119, 122), (107, 122)],
        [(90, 131), (96, 125), (103, 125), (106, 132), (103, 135), (89, 135)],
    ):
        draw.polygon(polygon, fill=2)
        draw.line(polygon[:4], fill=3)
        draw.line(polygon[3:], fill=0, width=2)

    for x, y, width, height, direction in (
        (21, 29, 24, 15, 1), (36, 20, 15, 11, -1), (11, 47, 13, 9, 1),
        (108, 34, 26, 16, -1), (99, 22, 13, 9, 1), (118, 54, 12, 8, -1),
        (21, 107, 29, 17, 1), (32, 121, 17, 10, -1), (11, 123, 12, 8, -1),
        (104, 112, 24, 15, -1), (113, 102, 14, 9, 1),
    ):
        lily_pad(draw, x, y, width, height, direction)

    for x, y in ((15, 38), (112, 38), (29, 102)):
        draw.ellipse((x - 7, y, x + 7, y + 5), outline=1)
        draw.polygon(((x, y + 3), (x - 7, y - 1), (x - 3, y), (x - 3, y - 4),
                      (x, y - 2), (x + 3, y - 4), (x + 3, y), (x + 7, y - 1)), fill=3)
        draw.line((x - 4, y + 2, x + 4, y + 2), fill=2)
        draw.point((x, y), fill=1)

    for x, y, direction in ((6, 24, 1), (18, 17, 1), (119, 126, -1), (106, 128, 1)):
        for dx, dy in ((-4, 11), (0, 15), (4, 10)):
            reed_x = x + dx * direction
            draw.line([(x, y), (reed_x, y - dy)], fill=2)
            draw.line((reed_x, y - dy + 1, reed_x + direction, y - dy - 2), fill=3)
    return arena


def main():
    draw_arena().save(OUTPUT / "pond-arena.png")
    frog = sprite((
        "................",
        "....11....11....",
        "...1331..1331...",
        "..133331133331..",
        "..131332233131..",
        "..132222222231..",
        "...1223333221...",
        "...1222222221...",
        "..121111111121..",
        ".12222222222221.",
        "1221123333211221",
        "121.12333321.121",
        ".11.12233221.11.",
        "...1222112221...",
        "..12111..11121..",
        "...1........1...",
    ), FROG)
    frog.save(OUTPUT / "pond-pilot.png")
    fly_frames = (
        (".33..33.", "323..323", ".231132.", "..1221..",
         "..1331..", "...21...", "..1211..", "...11..."),
        ("........", "........", ".3....3.", "32311323",
         ".231132.", "..1331..", "..1211..", "...11..."),
        ("3......3", "323..323", ".231132.", "..1221..",
         "..1331..", "...21...", "..1211..", "...11..."),
    )
    flies = indexed((24, 8), FLY)
    for frame, rows in enumerate(fly_frames):
        flies.paste(sprite(rows, FLY), (frame * 8, 0))
    flies.save(OUTPUT / "pond-rocks.png", transparency=0)


if __name__ == "__main__":
    main()
