"""Native jungle clearing, safari jeep and running hatchling."""
from pathlib import Path
from random import Random
from PIL import Image, ImageDraw

ROOT = Path(__file__).parent
rng = Random(93)


def indexed(size, colors):
    img = Image.new('P', size)
    img.putpalette([round(c * 255 / 31) for color in colors for c in color])
    return img


def stamp(img, x, y, rows):
    for j, row in enumerate(rows):
        for i, p in enumerate(row):
            if p != '.' and 0 <= x+i < img.width and 0 <= y+j < img.height:
                img.putpixel((x+i,y+j), int(p))


def actor(name, colors, rows):
    img = indexed((len(rows[0]),len(rows)), [(0,0,0)] + colors)
    assert all(len(r)==img.width for r in rows)
    stamp(img,0,0,rows)
    img.save(ROOT / f'jurassic-{name}.png',transparency=0)


actor('pilot', [(2,2,4),(31,5,3),(31,29,17)], [
'................',
'.......11111111.',
'......1333333311',
'.....13111111311',
'....131331111311',
'....131331111311',
'...1121112222211',
'..12322212111121',
'.122222221133112',
'1331111331133111',
'133111133211111.',
'11111111112111..',
'.13333111111....',
'..111.113311....',
'.......1111.....',
'................'])
actor('rocks', [(1,4,3),(21,30,2),(31,30,14)], [
'....111.....111.....111.',
'...12122...12122...12122',
'...12211...12211...12211',
'1.12322.1.12322.1.12322.',
'1222311.1222311.1222311.',
'.12231...12231...12231..',
'..2121...12121....21221.',
'..11.11..11.11...11..11.'])

arena = indexed((160,136),[(1,5,5),(4,12,9),(8,17,8),(19,25,5),
                           (1,4,4),(4,12,9),(12,14,10),(29,22,4)])
d = ImageDraw.Draw(arena)
d.rectangle((0,0,159,135),1)
grass = ['........ ........ ........ ........ ........ ........ ........ ........',
         '........ ........ ...2.... ....2... ........ ........ ........ ........',
         '........ ........ ........ ........ ........ .2...2.. ..2.2... ........',
         '........ .....2.. ......2. ........ ........ ........ ........ ........']
for y in range(0,136,8):
    for x in range(0,160,8):
        stamp(arena,x,y,rng.choice(grass+[grass[0]]*4).split())

# Twin tyre ruts sweeping from the paddock entrance.
for shift in (0,9):
    points = [(52,136),(54,126),(62,112),(68,99),(69,91),(65,78),
              (65,72),(69,65),(76,58),(88,51),(103,47),(111,46)]
    for (x,y),(u,v) in zip(points,points[1:]):
        steps = max(y-v,u-x)
        for k in range(steps):
            a = x+shift+round(k*(u-x)/steps)
            b = y-round(k*(y-v)/steps)
            b += round(shift * max(0, 72-b) / 30)
            d.line((a-1,b,a+1,b),0)
            if u-x>y-v:
                d.line((a,b-1,a,b+1),0)
            d.point((a,b),2 if k%3 else 1)
            if k%3==1:
                d.point((a+1,b),1)

for x,y in [(38,52),(70,30),(80,22),(128,61),(138,56),(43,99)]:
    stamp(arena,x,y,['...0...','0..0..0','.0.0.0.','.00000.','..0002.','...22..'])

# Reinforced gate with yellow warning bands and exposed stone blocks.
for y in range(16):
    for x in range(104,160):
        p = 4
        if x in range(108,116) or x in range(148,156):
            p = 6 if (y % 6 != 4 and x%8 != 3) else 5
            if x in (114,149):
                p = 7 if y%6 != 1 else 4
        elif 116 <= x <= 147 and (x < 128 or x >= 137):
            if 4 <= y <= 9:
                p = 7 if (x+y)%8<4 else 4
            elif y<3:
                p = 6 if x%6 else 5
        if 116<=x<148 and y>=12:
            p = 6 if (x+y//2)%7 and y!=15 else 5
        d.point((x,y),p)

# Curved, split fronds radiating from each palm.
def palm(x,y,s):
    for dx,dy in [(-14,-3),(13,-4),(-12,7),(12,8),(-6,13),(5,15)]:
        def pos(i,h):
            return (x+round(s*(dx*i/14-dy*h/16)),
                    y+round(s*(dy*i/14+dx*h/16-5*i*(14-i)/49)))
        for i in range(14,0,-1):
            w = min(i,15-i,3)
            d.line((pos(i,-w-1),pos(i,w+1)),0,3)
        for i in range(14,0,-1):
            w = min(i,15-i,3)
            for h in range(-w,w+1):
                if abs(h)>1 and (i-abs(h))%4==0:
                    continue
                d.line((pos(i,h),pos(i-1,h)),3 if h==0 or (h<0 and i%4==2) else 2 if h<2 else 1)

for x,y,s in [(37,0,.65),(60,1,.8),(83,0,.6),(0,25,.82),(20,1,.9),
              (9,3,1.2),(0,53,.92),(159,25,.65),(159,74,.55),(37,135,.73),
              (1,108,.83),(12,125,1.15),(147,134,.97),(159,126,.72)]:
    palm(x,y,s)
for x,y in [(10,117),(34,12),(90,4),(151,33),(145,84),(132,128),(19,75)]:
    stamp(arena,x,y,['....2..','2..2..3','.2.2.2.','..222..'])
tiles = set()
for y in range(0,136,8):
    for x in range(0,160,8):
        tile = arena.crop((x,y,x+8,y+8))
        lo,hi = tile.getextrema()
        assert lo//4 == hi//4
        tiles.add(bytes(p%4 for p in tile.getdata()))
print(len(tiles),'unique tiles')
arena.save(ROOT/'jurassic-arena.png')
