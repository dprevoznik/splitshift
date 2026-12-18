"""Draw the Death Star backdrop and original flight sprites at native size."""
from pathlib import Path
from random import Random

from PIL import Image, ImageDraw

OUTPUT = Path(__file__).resolve().parent


def save_indexed(image, filename, colors, transparent=False):
    image.putpalette([value for color in colors for value in color] +
                     [0] * (768 - 3 * len(colors)))
    options = {"transparency": 0} if transparent else {}
    image.save(OUTPUT / filename, **options)


def draw_arena():
    arena = Image.new("P", (160, 136))
    draw = ImageDraw.Draw(arena)
    rng = Random(671)
    for _ in range(47):
        draw.point((rng.randrange(160), rng.randrange(9, 135)), fill=rng.choice((1, 1, 2)))
    for x, y in ((13, 27), (34, 75), (56, 16), (10, 53), (30, 112)):
        draw.line((x - 2, y, x + 2, y), fill=2)
        draw.line((x, y - 2, x, y + 2), fill=2)
        draw.point((x, y), fill=3)

    hull = Image.new("L", arena.size)
    mask = ImageDraw.Draw(hull)
    silhouette = (22, 8, 195, 181)
    mask.ellipse(silhouette, fill=255)
    shell = Image.new("P", arena.size, 1)
    panels = ImageDraw.Draw(shell)

    # Offset the lit hemisphere to leave a hard terminator at lower left.
    panels.ellipse((31, 4, 209, 173), fill=2)
    panels.arc((25, 8, 196, 179), 181, 268, fill=3, width=2)
    panels.arc((31, 12, 185, 169), 116, 216, fill=1)

    # Broad decks follow the curve of the globe. Stagger adjacent panel seams.
    for y, left, bend in ((24, 49, 6), (40, 39, 5), (57, 32, 3), (71, 27, 2),
                          (103, 28, 3), (119, 31, 6), (132, 37, 9)):
        rib = [(left, y + bend), (left + 24, y + 2), (92, y), (136, y - 2)]
        panels.line(rib, fill=1, width=2)
        if y in (40, 71, 103, 132):
            panels.line([(x, py + 2) for x, py in rib], fill=3)
        for _ in range(4):
            x = rng.randrange(left + 3, 125)
            offset = rng.randrange(2, 8)
            panels.line(((x, y + offset), (x + 7, y + offset),
                         (x + 7, y + offset + 3), (x + 15, y + offset + 3)), fill=1)
            panels.line((x + 1, y + offset + 2, x + 3, y + offset + 2), fill=3)

    # Equatorial trench with a recessed shadow and illuminated lower lip.
    trench = [(20, 86), (44, 89), (76, 90), (105, 89), (136, 86)]
    panels.polygon(trench + [(x, y + 8) for x, y in reversed(trench)], fill=0)
    panels.line(trench, fill=3)
    panels.line([(x, y + 8) for x, y in trench], fill=3)
    for x, y in ((32, 90), (46, 94), (61, 93), (73, 95), (86, 94), (100, 92), (113, 93), (122, 90)):
        panels.line((x, y, x + 2, y), fill=2)

    # The superlaser dish sits above the equator. The spokes and layered rim
    # are drawn directly at cartridge resolution.
    panels.ellipse((83, 24, 126, 67), fill=1)
    panels.ellipse((85, 22, 126, 64), fill=3)
    panels.ellipse((87, 24, 124, 62), fill=1)
    panels.pieslice((90, 27, 121, 59), 165, 320, fill=2)
    panels.ellipse((90, 27, 121, 59), outline=2)
    for x, y in ((105, 28), (115, 31), (120, 40), (118, 50),
                 (111, 57), (101, 57), (92, 49), (91, 38), (96, 31)):
        panels.line((105, 43, x, y), fill=3 if y < 43 else 2)
    panels.ellipse((99, 37, 111, 49), fill=1, outline=3)
    panels.ellipse((102, 40, 108, 46), fill=2)
    # Recessed ventilation banks and paired marker lights along the decks.
    for x, y in ((58, 34), (45, 60), (92, 77), (65, 106), (112, 123)):
        panels.rectangle((x, y, x + 12, y + 4), fill=1)
        for offset in range(1, 12, 3):
            panels.line((x + offset, y + 1, x + offset, y + 3), fill=0)
        panels.line((x + 1, y + 5, x + 8, y + 5), fill=3)
        panels.point((x + 11, y + 3), fill=3)
    # Move the shell intact. A horizontal stretch would ovalize the dish.
    arena.paste(shell, (24, 0), hull)

    # Clip foreground paint just inside the actual playfield.
    draw.rectangle((0, 0, 159, 5), fill=0)
    draw.rectangle((0, 134, 159, 135), fill=0)
    save_indexed(arena, "fortress-arena.png",
                 [(8, 8, 33), (16, 25, 49), (33, 41, 66), (58, 66, 99)])


def sprite_from_rows(rows):
    sprite = Image.new("P", (len(rows[0]), len(rows)))
    sprite.putdata([int(pixel) for row in rows for pixel in row])
    return sprite


def draw_sprites():
    pilot = sprite_from_rows([
        "0000000330000000",
        "0000000330000000",
        "0000003321000000",
        "0000003231000000",
        "0000013213100000",
        "0300013213100030",
        "0310033213300130",
        "0331033233301330",
        "0133133233313310",
        "0133333233333310",
        "0012333233332100",
        "0001233223321000",
        "0000112332110000",
        "0000033113300000",
        "0000022002200000",
        "0000000000000000",
    ])
    save_indexed(pilot, "fortress-pilot.png",
                 [(0, 0, 0), (66, 82, 156), (246, 49, 99), (255, 246, 214)], True)

    drones = [
        ("11000011", "22100122", "12233221", "12322321",
         "12332321", "02233220", "01211210", "00122100"),
        ("11000011", "22100122", "12233221", "12332321",
         "12322321", "02233220", "01211210", "00122100"),
        ("11000011", "22100122", "12233221", "12333321",
         "12322321", "02233220", "01211210", "00122100"),
    ]
    sheet = Image.new("P", (24, 8))
    for index, pixels in enumerate(drones):
        sheet.paste(sprite_from_rows(pixels), (index * 8, 0))
    save_indexed(sheet, "fortress-rocks.png",
                 [(0, 0, 0), (90, 115, 181), (173, 197, 255), (255, 173, 49)], True)


if __name__ == "__main__":
    draw_arena()
    draw_sprites()
