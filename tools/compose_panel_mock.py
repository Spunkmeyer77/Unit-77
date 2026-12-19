from PIL import Image, ImageDraw, ImageFont, ImageFilter
import math, sys
PANEL_ONLY='--panel' in sys.argv   # the plug-in's background: printed labels only, no moving parts, no LCD content
bg=Image.open('Assets/ui_src/panel_bg.jpg').convert('RGBA')
P=lambda n: Image.open(f'Assets/ui_src/{n}.png')
F=lambda s,b=True: ImageFont.truetype('/usr/share/fonts/opentype/inter/Inter-Bold.otf' if b else '/usr/share/fonts/opentype/inter/Inter-Medium.otf', s)
# --- layout (background pixels)
top_x=[147,317,488,655,822,988,1155,1322]; row1_y=622; row2_y=804
right_top=[(1497,620),(1662,620),(1804,620),(1947,620),(2115,620),(2252,620),(2412,620)]
right_bot=[(1508,817),(1676,824),(1847,824),(2039,822),(2198,816),(2397,824)]
knobs=[(1272,233),(2365,233)]
fader_x=[1527,1624,1721,1818,1914,2010,2107]
def put(img,cx,cy,w):
    if PANEL_ONLY: return
    im=img.copy(); r=w/im.width; im=im.resize((int(im.width*r),int(im.height*r)),Image.LANCZOS)
    # soft contact shadow
    sh=Image.new('RGBA',im.size,(0,0,0,0)); sh.putalpha(im.getchannel('A').point(lambda a:int(a*0.55)))
    sh=sh.filter(ImageFilter.GaussianBlur(6)); bg.alpha_composite(sh,(int(cx-im.width/2+4),int(cy-im.height/2+7)))
    bg.alpha_composite(im,(int(cx-im.width/2),int(cy-im.height/2)))
d=ImageDraw.Draw(bg)
for x in top_x:
    put(P('key_up'),x,row1_y-4,104); put(P('key_up'),x,row2_y-4,104)
for (x,y) in right_top: put(P('key_up'),x,y-4,86)
for i,(x,y) in enumerate(right_bot): put(P('start_up' if i==5 else 'key_up'),x,y-6,118 if i<5 else 140)
for (x,y) in knobs: put(P('knob'),x,y,176)
for i,x in enumerate(fader_x):
    # tick scales
    for t in range(11):
        yy=150+t*19.5; d.line([(x-38,yy),(x-26,yy)],fill=(190,190,190,170),width=2); d.line([(x+26,yy),(x+38,yy)],fill=(190,190,190,170),width=2)
    put(P('fader'),x,300,66)
# slide-switch nubs
for (x,y) in ([] if PANEL_ONLY else [(975,167),(1012,302)]):
    d.rounded_rectangle([x-17,y-14,x+17,y+14],radius=3,fill=(226,190,120,255),outline=(120,95,55,255),width=2)
    d.line([(x,y-10),(x,y+10)],fill=(150,120,70,255),width=2)
# two identical small rectangular red LEDs, like the KPR-77's: at the top-left of the MODE box (tempo beat) and of the
# tempo box (record / MIDI in). The plug-in draws the LED itself; the panel has the dark window it sits in.
LEDS=[(918,101),(1146,101)]
def led(x,y,lit):
    if lit:
        glow=Image.new('RGBA',bg.size,(0,0,0,0)); g=ImageDraw.Draw(glow); g.rectangle([x-30,y-16,x+30,y+16],fill=(255,30,60,110))
        bg.alpha_composite(glow.filter(ImageFilter.GaussianBlur(8)))
    d.rectangle([x-26,y-11,x+26,y+11],fill=(22,22,24,255))
    d.rectangle([x-22,y-8,x+22,y+8],fill=(255,45,70,255) if lit else (95,14,20,255))
d.rectangle([1120,93,1168,108],fill=(38,38,40,255))   # cover the slot the background had there
for (x,y) in LEDS:
    if PANEL_ONLY: d.rectangle([x-26,y-11,x+26,y+11],fill=(22,22,24,255))
    else: led(x,y,(x,y)==LEDS[0])
# labels
cream=(232,224,206,255)
def text(s,x,y,f,fill=cream,anchor='mm'): d.text((x,y),s,font=f,fill=fill,anchor=anchor)
for i,n in enumerate(['METRO-\nNOME','ACCENT','BD','SD','HH','CYM/\nCLPS','TOM']): d.multiline_text((fader_x[i],398),n,font=F(17),fill=cream,anchor='mm',align='center')
text('MAX',1468,150,F(16)); text('MIN',1468,345,F(16))
text('SLOW',1180,345,F(20)); text('FAST',1364,345,F(20)); text('TEMPO',1272,390,F(20))
text('VOLUME',2365,390,F(22))
text('MODE',993,205,F(19)); text('WRITE',946,122,F(14)); text('PLAY',1044,122,F(14))
text('EDIT SOUND',993,342,F(19)); text('FADERS',946,258,F(14)); text('SOUND',1044,258,F(14))
text('LIGHT',190,323,F(16),anchor='lm'); text('LOCK',364,323,F(16),anchor='lm'); text('METRO',534,323,F(16),anchor='lm')
# brand under the LCD

def hexlogo(cx,cy,r,col):
    pts=[(cx+r*math.cos(math.radians(60*i+30)),cy+r*math.sin(math.radians(60*i+30))) for i in range(6)]
    d.polygon(pts,outline=col,width=4); d.text((cx,cy+1),'TR',font=F(int(r*0.95)),fill=col,anchor='mm')
hexlogo(100,415,34,(232,102,42,255)); text('TRANSISTOR LABS',150,415,F(30),fill=(232,102,42,255),anchor='lm')
text('DIODE 77',560,404,F(46),fill=(236,230,214,255),anchor='lm'); text('PROGRAMMABLE RHYTHM',562,442,F(20),anchor='lm')
def corner(cx,cy,half,num=None):
    x0,y0=cx-half+6,cy-half+4
    d.polygon([(x0,y0),(x0+24,y0),(x0,y0+24)],fill=(25,25,25,255))
    if num: d.text((x0+3,y0+1),num,font=F(11),fill=(235,230,215,255))
for i,x in ([] if PANEL_ONLY else enumerate(top_x)): corner(x,row1_y-4,48,str(i+1))
for i,x in ([] if PANEL_ONLY else enumerate(top_x[:2])): corner(x,row2_y-4,48,str(i+9)[-1])
if not PANEL_ONLY: corner(right_bot[3][0],right_bot[3][1]-6,55)
# key numbers & instrument legends
for i,x in ([] if PANEL_ONLY else enumerate(top_x)):
    text(str(i+1),x,row1_y-4,F(40),fill=(40,40,40,255)); text(str(i+9),x,row2_y-4,F(40),fill=(40,40,40,255))
legend=['ACCENT','CYM / CLPS','OPEN HH','HIGH TOM']; legend2=['BASS DRUM','SNARE DRUM','CLOSED HH','LOW TOM']
for k in range(4):
    cx=(top_x[2*k]+top_x[2*k+1])/2
    d.rectangle([cx-120,688,cx+120,704],fill=(214,208,190,255)); text(legend[k],cx,696,F(14),fill=(30,90,60,255))
    d.rectangle([cx-120,712,cx+120,728],fill=(214,208,190,255)); text(legend2[k],cx,720,F(14),fill=(30,90,60,255))
for (x,y),s in ([] if PANEL_ONLY else zip(right_top,['','A','B','C','CHAIN\nI','CHAIN\nII','BASIC'])):
    d.multiline_text((x,y-4),s,font=F(30 if len(s)==1 else 17),fill=(40,40,40,255),anchor='mm',align='center')
for (x,y),s in ([] if PANEL_ONLY else zip(right_bot,['CHAIN\nWRITE','STEP\nDOWN','STEP\nUP','','','START/\nSTOP'])):
    d.multiline_text((x,y-6),s,font=F(19),fill=(255,255,255,255) if s.startswith('START') else (40,40,40,255),anchor='mm',align='center')
d.multiline_text((1662,690),'SAVE',font=F(15),fill=cream,anchor='mm'); text('LOAD TAPE',1804,690,F(15)); text('CHECK',1947,690,F(15))
yel=(240,200,60,255)
DJ=lambda sz: ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',sz)
SER=lambda sz: ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSerif-BoldItalic.ttf',sz)
for x,t in zip(top_x[2:6],['\u2669 = 4','\u2669 = 6','\u2669 = 8','\u2669 = 12']): d.text((x,878),t,font=DJ(19),fill=yel,anchor='mm')
d.text((top_x[5],904),'\u00a7  \u2016:',font=DJ(16),fill=yel,anchor='mm')                 # segno, repeat start
for x,t in [(top_x[6],'CYM/CLPS'),(top_x[7],'TOM FLAM')]:
    w=d.textlength(t,font=F(16)); d.rectangle([x-w/2-5,866,x+w/2+5,890],outline=yel,width=2); text(t,x,878,F(16),fill=yel)
d.text((top_x[6],904),':\u2016',font=DJ(16),fill=yel,anchor='mm')                            # repeat end
d.text((top_x[7],904),'\u2016 Fine/D.S.',font=SER(16),fill=yel,anchor='mm')                    # end mark
text('BASIC F.',1497,560,F(15),fill=yel); text('CHAIN F.',1497,690,F(15),fill=yel)
text('CHAIN VIEW',2183,690,F(17),fill=yel); text('BASIC VIEW',2412,690,F(15),fill=(40,140,80,255))
for (x,y),t in ([] if PANEL_ONLY else [(right_bot[3],'D.C.'),(right_bot[4],'D.S.')]): d.text((x,y-6),t,font=SER(28),fill=(40,40,40,255),anchor='mm')
if not PANEL_ONLY:
  pass
if not PANEL_ONLY:
    # LCD contents (demo)
    lcd=(55,64,48,255)
    for j in range(16):
        x=170+j*38; d.text((x,220),str(j+1),font=F(14,False),fill=lcd,anchor='mm')
        if j%4==0: d.rectangle([x-9,165,x+9,183],fill=lcd)
    text('A-01',740,160,F(26),fill=lcd); text('BAR 1',740,250,F(18),fill=lcd)
    d.text((790,330),'v0.2.0',font=F(15),fill=(80,80,80,255),anchor='rm')
if PANEL_ONLY: bg.convert('RGB').save('Assets/panel.jpg',quality=92)
else: bg.convert('RGB').save('/tmp/panel_mock.png')
