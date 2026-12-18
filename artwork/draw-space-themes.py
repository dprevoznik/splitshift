"""Draw the two space themes as indexed Game Boy Color source art."""

from math import pi, sin, sqrt
from pathlib import Path
from random import Random

from PIL import Image, ImageDraw

OUTPUT = Path(__file__).parent
SIZE = (160, 136)
ION_ARENA = [(8, 8, 33), (16, 16, 49), (41, 33, 74), (74, 58, 115)]
ION_PILOT = [(0, 0, 0), (62, 32, 130), (108, 130, 255), (219, 249, 255)]
ION_ROCKS = [(0, 0, 0), (99, 33, 165), (189, 82, 255), (255, 239, 255)]
SOLAR_ARENA = [(16, 8, 8), (41, 16, 16), (74, 25, 16), (115, 41, 25)]
SOLAR_PILOT = [(0, 0, 0), (115, 58, 8), (255, 189, 33), (255, 255, 247)]
SOLAR_ROCKS = [(0, 0, 0), (74, 16, 16), (214, 58, 8), (255, 140, 16)]


def image(size, palette):
    result = Image.new("P", size)
    colors = [channel for color in palette for channel in color]
    result.putpalette(colors + [0] * (768 - len(colors)))
    return result


def stars(canvas, seed, excluded):
    rng = Random(seed)
    draw = ImageDraw.Draw(canvas)
    for i in range(42):
        x = rng.randrange(4, SIZE[0] - 4)
        y = rng.randrange(10, SIZE[1] - 5)
        if excluded(x, y):
            continue
        draw.point((x, y), fill=2)
        if i % 11 == 0:
            draw.line((x - 2, y, x + 2, y), fill=1)
            draw.line((x, y - 2, x, y + 2), fill=1)
            draw.point((x, y), fill=0)


def ion_veil():
    canvas = image(SIZE, ION_ARENA)
    draw = ImageDraw.Draw(canvas)
    stars(canvas, 835, lambda x, y: False)

    # A curtain of aurora folds across the sky with stepped faces and luminous seams.
    ridge = [(0, 16), (13, 24), (27, 33), (41, 31), (58, 20),
             (73, 13), (85, 16), (103, 29), (116, 32), (135, 24), (147, 17), (159, 19)]
    depths = (13, 22, 28, 15, 24, 28, 34, 21, 18, 8, 16, 24)
    end = [(x, y + depth) for (x, y), depth in zip(ridge, depths)]
    draw.polygon(ridge + list(reversed(end)), fill=1)
    for index in range(len(ridge) - 1):
        x, y = ridge[index]
        next_x, next_y = ridge[index + 1]
        lower_x, lower_y = end[index]
        draw.polygon([(x, y), (next_x, next_y), (next_x - 2, next_y + 3),
                      (lower_x + 4, lower_y - 5), (lower_x + 2, lower_y)], fill=2)
        if index % 2 == 0:
            draw.line([(x + 3, y + 3), (lower_x + 2, lower_y - 5)], fill=3)
    draw.line(ridge, fill=3)
    draw.line([(0, 23), (14, 33), (29, 39), (39, 38), (57, 31), (70, 25),
               (84, 26), (99, 41), (115, 47), (135, 36), (148, 24), (159, 27)], fill=2)

    # A tilted ring passes behind the planet and reappears across its face.
    cx, cy, radius = 123, 108, 31
    for y in range(66, SIZE[1]):
        for x in range(42, SIZE[0]):
            dx, dy = x - cx, y - cy
            orbit_y = dy + dx * 0.37
            distance = sqrt(dx * dx + dy * dy)
            ring_radius = sqrt(dx * dx + (orbit_y * 3.55) ** 2)
            if (39 <= ring_radius < 43 or 48 <= ring_radius < 51) and (distance > radius or orbit_y > 0):
                canvas.putpixel((x, y), 3 if orbit_y > 0 and ring_radius < 42 else 2)
            elif distance <= radius:
                flow = dy + dx * 0.21 + 3 * sin(dx / 9)
                lit = -dx - dy * 0.65
                shade = 1
                if lit > -10:
                    shade = 2 if int((flow + 50) / 4) % 3 != 0 else 1
                if lit > 9 and (distance > radius - 2 or -16 < flow < -13 or 2 < flow < 5):
                    shade = 3
                canvas.putpixel((x, y), shade)

    # Layer the dark foothills below the open sky. Accents hug only the
    # windward faces, so no horizontal ridge reads as a completed cut.
    peaks = [(0, 104), (12, 96), (20, 104), (36, 84), (56, 108),
             (64, 101), (83, 120), (94, 135)]
    draw.polygon(peaks + [(0, 135)], fill=1)
    for x, y in ((12, 96), (36, 84), (64, 101)):
        draw.polygon([(x, y), (x - 10, y + 13), (x - 5, y + 10),
                      (x - 6, y + 14), (x, y + 6), (x + 4, y + 7)], fill=2)
        draw.line([(x, y), (x + 4, y + 5), (x + 4, y + 8), (x + 9, y + 14)], fill=0)
    draw.polygon([(0, 120), (13, 112), (20, 118), (30, 110), (48, 123),
                  (58, 119), (81, 135), (0, 135)], fill=0)
    for x, y in ((24, 73), (47, 91), (68, 60), (12, 115), (122, 61)):
        draw.line((x - 2, y, x + 2, y), fill=2)
        draw.line((x, y - 2, x, y + 2), fill=2)
        draw.point((x, y), fill=3)
    return canvas


def solar_forge():
    canvas = image(SIZE, SOLAR_ARENA)
    draw = ImageDraw.Draw(canvas)
    stars(canvas, 534, lambda x, y: x < 66 and y > 49)

    # A small eclipsed moon balances the hot limb. The broken crescent
    # resolves to one-pixel slivers on the native 160-wide canvas.
    draw.ellipse((107, 16, 145, 54), fill=1)
    draw.ellipse((110, 13, 148, 51), fill=0)
    draw.arc((107, 16, 145, 54), 58, 190, fill=2)
    draw.arc((108, 16, 144, 53), 110, 148, fill=3)
    for x, y in ((103, 28), (112, 58), (132, 56), (142, 48)):
        draw.line((x, y, x + 2, y - 1), fill=2)

    # The sun rises at lower left. Broad convection bands remain legible
    # behind the player and are broken by narrow, hotter seams.
    cx, cy = 9, 126
    for y in range(53, SIZE[1]):
        for x in range(91):
            dx, dy = x - cx, y - cy
            distance = sqrt(dx * dx + dy * dy)
            limb = 67 + 1.6 * sin(x / 5) + 0.8 * sin(y / 3)
            if distance < limb:
                wave = y - x * 0.41 + 7.5 * sin(x / 13 + y / 11)
                facet = wave % 14
                shade = 2 if 3 < facet < 11 else 1
                if limb - distance < 3 or 11 < facet < 12:
                    shade = 3
                canvas.putpixel((x, y), shade)
            elif distance < limb + 9 and ((x + y * 3) % 11 >= 3 or distance < limb + 4):
                canvas.putpixel((x, y), 1)

    # Layer tapered prominence loops from wide red bases to a thin hot rim.
    loops = (
        [(24, 66), (25, 53), (31, 45), (44, 43), (53, 50), (55, 65), (62, 80)],
        [(68, 91), (82, 81), (90, 85), (95, 94), (91, 106), (82, 114), (75, 115)],
        [(3, 66), (4, 55), (11, 50), (19, 53), (24, 66)],
    )
    for loop in loops:
        draw.line(loop, fill=1, width=5)
        draw.line(loop, fill=2, width=3)
        draw.line([(x, y - 1) for x, y in loop], fill=3)
    # Nested filaments taper into dark gaps inside the broad eruptions.
    for path in ([(29, 57), (32, 50), (40, 48), (47, 51), (50, 61)],
                 [(75, 91), (82, 87), (88, 90), (89, 97), (85, 102)]):
        draw.line(path, fill=1, width=3)
        draw.line(path, fill=2)
        draw.line(path[1:3], fill=3)
    for x, y in ((42, 37), (33, 29), (61, 45), (65, 60), (99, 80), (100, 111), (112, 103)):
        draw.line((x, y, x + 3, y + 1), fill=2)
        draw.point((x, y), fill=3)
    return canvas


def sprites(art, width, palette):
    height = len(art[0])
    result = image((width * len(art), height), palette)
    for i, frame in enumerate(art):
        assert len(frame) == height and all(len(row) == width for row in frame), frame
        # Put indices into the destination directly, retaining its authored palette.
        for y, row in enumerate(frame):
            for x, value in enumerate(row):
                result.putpixel((i * width + x, y), int(value))
    return result


ION_SHIP = [
    "0000000330000000",
    "0000003223000000",
    "0000003233000000",
    "0000032222300000",
    "0000032112300000",
    "0000032112300000",
    "0000322122230000",
    "0033322332233300",
    "0322232332322230",
    "0323323333233230",
    "0323122332213230",
    "0321103223011230",
    "0310003113000130",
    "0200001221000020",
    "0000000220000000",
    "0000000110000000",
]
ION_CRYSTALS = [
    ["00030000", "00332000", "03332200", "03331200", "03231220", "02122310", "00223100", "00011000"],
    ["00003000", "00333200", "03212100", "03233100", "03223300", "02123200", "00132000", "00020000"],
    ["00000000", "00233000", "03332200", "03133210", "03223110", "02112100", "00231000", "00010000"],
]
SOLAR_SHIP = [
    "0000000330000000",
    "0000003223000000",
    "0000003223000000",
    "0000003113000000",
    "0000033113300000",
    "0000333223330000",
    "0003313333133000",
    "0033313223133300",
    "0323213223123230",
    "0323313223133230",
    "0332113333112330",
    "0321033333301230",
    "0120032112300210",
    "0020033223300200",
    "0000023003200000",
    "0000012002100000",
]
SOLAR_STONES = [
    ["00011000", "00122100", "01232110", "01233210", "01233110", "01123210", "00112100", "00010000"],
    ["00000000", "00121100", "01232210", "01233110", "01133210", "01232100", "00111000", "00000000"],
    ["00011000", "00122100", "01213210", "01233310", "01133210", "01221110", "00112100", "00010000"],
]


if __name__ == "__main__":
    for name, arena, ship, ship_palette, rock_frames, rock_palette in (
        ("ion", ion_veil(), ION_SHIP, ION_PILOT, ION_CRYSTALS, ION_ROCKS),
        ("solar", solar_forge(), SOLAR_SHIP, SOLAR_PILOT, SOLAR_STONES, SOLAR_ROCKS),
    ):
        arena.save(OUTPUT / f"{name}-arena.png")
        sprites([ship], 16, ship_palette).save(OUTPUT / f"{name}-pilot.png", transparency=0)
        sprites(rock_frames, 8, rock_palette).save(OUTPUT / f"{name}-rocks.png", transparency=0)
