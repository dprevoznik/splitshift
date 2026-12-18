"""Pepperoni Panic native tiles and upright character cels."""
from pathlib import Path
from random import Random

from PIL import Image

OUTPUT = Path(__file__).resolve().parent
CHEESE = ("a53610", "f99122", "ffd350", "fff396",
          "a53610", "f99b2b", "df3530", "fff4da")
CUTTER = ("000000", "15162b", "00afa6", "e0efff")
SALAMI = ("000000", "450b17", "e91419", "ffb577")


def pixels(rows, palette):
    image = Image.new("P", (len(rows[0]), len(rows)))
    image.putpalette(bytes.fromhex("".join(palette)))
    assert all(len(row) == image.width for row in rows)
    image.putdata([int(c) if c != "." else 0 for row in rows for c in row])
    return image


def arena():
    rng = Random(824)
    board = Image.new("P", (160, 136))
    board.putpalette(bytes.fromhex("".join(CHEESE)))
    # Vary the melted cheese in small, reusable patches.
    patches = []
    for i in range(12):
        tile = pixels(["22222222"] * 8, CHEESE)
        for _ in range(3):
            x, y = rng.randrange(7), rng.randrange(8)
            tile.putpixel((x, y), rng.choice([1, 3, 3]))
            if rng.randrange(4) == 0:
                tile.putpixel((x+1, y), 3)
        patches.append(tile)
    bubbles = [pixels(rows, CHEESE) for rows in (
        ("22222223","22211222","22133122","21001122",
         "21111132","22233322","23222222","22222212"),
        ("22222222","23222222","22211222","22131222",
         "22112322","22233222","22222222","22222232"),
        ("22222222","22222222","22222222","22222212",
         "22132222","22222222","32222222","22222222"),
    )]
    for y in range(17):
        for x in range(20):
            board.paste(rng.choice(patches), (x*8, y*8))
    for y in range(1, 15, 2):
        for x in range(1, 18, 3):
            tx, ty = x + rng.randrange(2), y + rng.randrange(2)
            board.paste(rng.choice(bubbles), (tx*8, ty*8))

    crust = [pixels(rows, CHEESE) for rows in (
        ("00000000","11110111","12211121","23111011",
         "22111112","11100111","01111100","10000001"),
        ("00000000","11111111","12222112","11132122",
         "10011111","11011101","00111011","11000100"),
        ("00000000","10111111","11122101","21231111",
         "11111122","10110111","11111110","00000001"),
    )]
    for x in range(20):
        board.paste(rng.choice(crust), (8*x, 0))
        board.paste(rng.choice(crust).rotate(180), (8*x, 128))
    for y in range(1, 16):
        board.paste(rng.choice(crust).rotate(90), (0, y*8))
        board.paste(rng.choice(crust).rotate(270), (152, y*8))

    # Round a 24px corner, keeping the paper in whole accent-palette tiles.
    for v in range(24):
        for u in range(24):
            r = ((23-u)**2 + (23-v)**2)**0.5
            accent = u//8 + v//8 < 3
            if r > 23.5:
                ink = 6 + ((u//3 + v//3) % 2)
            elif r > 22.25 or 15.5 < r < 16.6:
                ink = 4 if accent else 0
            elif r >= 15.5:
                if accent:
                    ink = 7 if 19.5 < r < 20.6 and (u+v)%5 else (4 if rng.randrange(7)==0 else 5)
                else:
                    ink = 2 if r>19 else 1
            elif accent:
                ink = 5 if r>14 else 7
            else:
                continue
            for x in (u,159-u):
                for y in (v,135-v):
                    board.putpixel((x,y),ink)
    return board


def main():
    arena().save(OUTPUT / "pizza-arena.png")
    cutter = pixels((
        "............111.",
        "...........13221",
        "..........132221",
        ".........132221.",
        "...11111112221..",
        "..13333331111...",
        ".13333331311....",
        "133333313331....",
        "133133133131....",
        "133133333131....",
        "133333333331....",
        "133311113331....",
        ".1333113331.....",
        ".1333333331.....",
        "..11333311......",
        "....1111........",
    ), CUTTER)
    cutter.save(OUTPUT / "pizza-pilot.png", transparency=0)
    # Irregular fat flecks rotate with the slice.
    slice_art = pixels((
        "..1111..",
        ".122231.",
        "12332221",
        "12222231",
        "12232221",
        "13222321",
        ".122221.",
        "..1111..",
    ), SALAMI)
    rocks = Image.new("P", (24, 8))
    rocks.putpalette(slice_art.getpalette())
    for i in range(3):
        rocks.paste(slice_art.rotate(90 * i), (8 * i, 0))
    rocks.save(OUTPUT / "pizza-rocks.png", transparency=0)


if __name__ == "__main__":
    main()
