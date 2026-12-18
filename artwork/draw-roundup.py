"""Native Roundup cels and ranch floor. Run with Pillow to rebuild the PNGs."""
from pathlib import Path
from random import Random
from PIL import Image, ImageDraw

OUTPUT = Path(__file__).resolve().parent
DIRT = ('652f2a', 'ac502f', 'c76339', 'e99851',
        '45252a', '527236', 'cc6639', 'c5d956')
RIDER = ('000000', '241526', 'ef7421', 'fff4bf')
CALF = ('000000', '090616', 'ff7799', 'ffffff')


def indexed(size, colors):
    im = Image.new('P', size)
    im.putpalette(bytes.fromhex(''.join(colors)))
    return im


def stamp(im, x, y, rows):
    for j, row in enumerate(rows):
        for i, color in enumerate(row):
            if color != '.':
                im.putpixel((x+i, y+j), int(color))


def arena():
    im = indexed((160, 136), DIRT)
    d = ImageDraw.Draw(im)
    d.rectangle((0, 0, 159, 135), 2)
    rng = Random(478)
    # Repeat gravel tiles so the central ground costs only a few patterns.
    for y in range(0, 136, 8):
        for x in range(0, 160, 8):
            stamp(im, x, y, rng.choice((
                ('..1', '......3', '', '', '', '...11', '.....1'),
                ('', '.....1', '', '', '.3', '', '....1'),
                ('', '....3', '', '..11', '', '', '', '.......3'),
                ('', '', '..1', '', '', '......1'),
                ('', '', '', '', '....3'),
            )))
    for x, y in ((96,5),(86,14),(77,22),(67,30),(36,53),(44,61),
                 (84,64),(74,72),(132,57),(141,64),(39,98),(30,106),
                 (104,111),(94,120)):
        stamp(im, x, y, ('....1.', '.1.10.', '10.00.', '00..1.', '.1.1..', '..00..', '..1...'))
    # Split rails and square posts along the outer edges.
    for left, right, base, pitch in ((0,46,10,-1),(112,160,1,1),(120,160,135,-1)):
        for x in range(left, right):
            y = base + pitch*((x-left)//3)
            for offset in (0, 6):
                for j, ink in enumerate((0,3,1,0)):
                    d.point((x,y+offset+j), ink)
        for x in range(left+3, right, 16):
            y = base + pitch*((x-left)//3)
            d.rectangle((x-2,y-3,x+2,y+11),0)
            d.rectangle((x-1,y-2,x+1,y+9),1)
            d.line((x-1,y-1,x-1,y+8),2)
            d.line((x-1,y-2,x+1,y-2),3)
            d.point((x,y+1),3)
    # Wagon wheel leaning against the rails.
    d.ellipse((5, 16, 24, 20),1)
    d.ellipse((5, 2, 23, 19),0)
    for dx, dy in ((8,0),(6,6),(0,8),(-6,6)):
        d.line((14-dx,10-dy,14+dx,10+dy), 3)
    d.ellipse((6,2,22,18),outline=1,width=2)
    d.arc((6,2,22,18),160,340,3)
    d.ellipse((11,7,17,13),0)
    d.ellipse((12,8,16,12),3)
    d.rectangle((13,9,15,11),1)
    d.point((14,10),0)

    # Each plant occupies complete 8px cells with its own green palette.
    for x, y in ((0,96),(136,16)):
        d.rectangle((x,y,x+23,y+23),6)
        d.ellipse((x+3,y+20,x+20,y+23),4)
        stamp(im,x+3,y,(
            '........7........', '.......474.......', '......47754......',
            '......47554......', '......47554...7..', '..7...47554..454.',
            '.454..47554.47554','47554.47554.47554','47554.47554.47554',
            '47554.47554.47554','47554.47554477554','47554.4755477554.',
            '475544475555554..','47777747554444...', '.4555547554......',
            '..444447554......','......47554......','......47554......',
            '......47554......','......47554......','......45554......',
            '.......444.......'))
    for x,y in ((64,0),(24,120),(104,120),(0,24)):
        d.rectangle((x,y,x+15,y+15),6)
        d.ellipse((x,y+12,x+15,y+14),4)
        for a,b in ((1,8),(3,5),(6,4),(9,3),(12,6),(14,7),(14,11),(5,8)):
            d.line((x+a,y+b,x+8,y+13),4,width=3)
            d.line((x+a,y+b,x+8,y+12),5,width=2)
            d.line((x+a,y+b,x+(a+8)//2,y+(b+12)//2),7)
    for x,y in ((26,9),(33,7),(41,10),(4,120),(12,123),(16,121),
                (4,53),(148,41),(140,42),(57,59),(115,93),(28,15)):
        stamp(im,x,y,('..3331..','.332221.','13221110','01111000','.00000..'))
    for y in range(0,136,8):
        for x in range(0,160,8):
            assert len({p//4 for p in im.crop((x,y,x+8,y+8)).getdata()}) == 1, (x,y)
    return im


def main():
    arena().save(OUTPUT/'roundup-arena.png')
    rider = indexed((16,16),RIDER)
    stamp(rider,0,0,(
        '.......1111.....',
        '......133331....',
        '....1133332311..',
        '...133333333331.',
        '....1111111111..',
        '..11..131321....',
        '..121.133321.111',
        '.12221122211221.',
        '.1312213312111..',
        '133221121122211.',
        '1311221213221121',
        '.112222112221.11',
        '...1222221211..1',
        '..1211111.121...',
        '...12....12.1...',
        '...11....11.....'))
    rider.save(OUTPUT/'roundup-pilot.png',transparency=0)
    calves = indexed((24,8),CALF)
    # Face right in the source art. The renderer mirrors each calf on a bounce.
    for i, (tail, legs, hooves) in enumerate((
            ('13313222', '.13..13.', '11...11.'),
            ('.3313222', '..13.13.', '..11.11.'),
            ('13313222', '.13..13.', '..11..11'))):
        stamp(calves, i*8, 0, (
            '....3.3.',
            '...11331',
            '11113131',
            tail,
            '13133111',
            '.13331..',
            legs, hooves))
    calves.save(OUTPUT/'roundup-rocks.png',transparency=0)


if __name__ == '__main__':
    main()
