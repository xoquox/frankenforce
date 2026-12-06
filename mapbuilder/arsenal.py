"""Original restrained first-person equipment artwork, drawn and prepared offline."""
from pathlib import Path
from PIL import Image,ImageDraw
ROOT=Path(__file__).resolve().parents[1]

def weapon_image(kind):
    scale=3;image=Image.new('RGBA',(384*scale,384*scale));d=ImageDraw.Draw(image)
    def poly(points,color):d.polygon([(int(x*scale),int(y*scale)) for x,y in points],fill=color)
    def line(points,color,width=2):d.line([(int(x*scale),int(y*scale)) for x,y in points],fill=color,width=width*scale)
    def ellipse(box,color):d.ellipse(tuple(int(v*scale) for v in box),fill=color)
    sleeve=(71,84,54);dark=(35,42,37);metal=(63,70,62);light=(112,119,102);skin=(167,140,105)
    poly([(199,384),(212,304),(239,288),(261,310),(288,384)],sleeve)
    poly([(313,384),(284,327),(265,312),(247,325),(261,384)],sleeve)
    poly([(218,317),(230,294),(247,291),(258,307),(248,327),(229,330)],skin)
    if kind=='heavy':
        poly([(232,339),(211,261),(244,249),(282,318),(278,376),(245,370)],dark)
        poly([(218,304),(187,214),(210,201),(253,289)],metal)
        poly([(201,259),(186,214),(197,209),(217,257)],light)
        for i in range(5):line([(193+i*4,223+i*10),(204+i*4,218+i*10)],dark,3)
        poly([(190,220),(170,145),(180,140),(204,214)],dark)
        poly([(169,147),(158,121),(180,112),(191,141)],metal)
        for i in range(3):line([(164+i*3,125+i*6),(180+i*2,120+i*6)],(20,25,23),3)
        poly([(231,302),(209,230),(222,223),(248,293)],(31,37,33))
        ellipse((204,220,224,240),light);ellipse((207,223,221,238),(43,59,53))
        poly([(244,315),(240,343),(263,355),(266,324)],metal)
        line([(195,236),(177,276)],dark,4);line([(199,235),(225,269)],dark,4)
        line([(219,268),(244,319)],light,2)
    elif kind=='pistol':
        poly([(232,331),(219,273),(241,262),(267,310),(260,350)],dark)
        poly([(221,290),(193,221),(217,211),(247,280)],metal)
        line([(199,227),(223,281)],light,3);poly([(194,225),(188,209),(213,201),(220,217)],dark)
        poly([(215,270),(211,258),(225,254),(231,268)],dark)
        line([(191,211),(197,209)],light,3)
    elif kind in ('frag','smoke'):
        ellipse((211,244,268,320),(67,78,51) if kind=='frag' else (115,118,98))
        if kind=='frag':
            for y in range(256,308,12):line([(216,y),(261,y-4)],dark,2)
            for x in (228,242,254):line([(x,248),(x+3,312)],dark,2)
        else:
            poly([(214,268),(265,265),(265,281),(214,285)],(178,168,113))
            line([(222,289),(255,287)],dark,2)
        poly([(229,243),(229,230),(252,230),(254,246)],metal)
        line([(249,233),(268,263),(263,289)],light,4);ellipse((217,220,236,237),light);ellipse((221,224,232,233),(0,0,0,0))
    else:
        poly([(241,310),(168,147),(195,166),(263,301)],(159,167,150))
        poly([(241,310),(179,174),(195,166),(263,301)],(97,108,99))
        poly([(238,305),(265,293),(270,300),(242,315)],metal)
        poly([(245,316),(264,307),(282,357),(263,365)],dark)
        for i in range(5):line([(251+i*3,325+i*7),(267+i*3,320+i*7)],metal,2)
    return image.resize((384,384),Image.Resampling.LANCZOS)

def build():
    for name in ('heavy','pistol','frag','smoke','knife'):weapon_image(name).save(ROOT/f'assets/art/weapon-{name}.png')
if __name__=='__main__':build()
