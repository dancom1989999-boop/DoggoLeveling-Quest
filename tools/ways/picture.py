import sys,subprocess; from PIL import Image,ImageDraw,ImageFont
J=[('utg_grey','utg',(-60,190,-20,230),'Greywatch: before (the game\'s ground)'),('utg_grey','',(-60,190,-20,230),'Greywatch: now'),('utg_grey','',(-170,340,-150,380),'Greywatch, the whole map: now'),('utg_keep','',(-150,300,-100,350),'The old keep: now'),('camp_whole','',(-250,360,-200,340),'Foxwood Camp: now'),('shig_new','shig',(-180,120,-120,180),'New Shiganshina, middle: before'),('shig_new','',(-180,120,-120,180),'New Shiganshina, middle: now'),('shig_new','',(-420,420,-480,480),'New Shiganshina: now'),('shig_old','',(-330,330,-360,330),'Old Shiganshina: now'),('forest_big','',(-300,300,-300,300),'Better Titan Forest, middle: now')]
if len(sys.argv)>1:
    from top import *; n,g,l,t=J[int(sys.argv[1])]; f,a=plt.subplots(figsize=(8,8.3)); draw(a,n,l,t,g or None); plt.tight_layout(); plt.savefig('/tmp/nav_p%s.png'%sys.argv[1],dpi=80)
else:
    for i in range(len(J)): subprocess.run(['./small.sh','python3','picture.py',str(i)])
    P=[Image.open('/tmp/nav_p%d.png'%i).convert('RGB') for i in range(len(J))]; w,h=P[0].size; c=4; o=Image.new('RGB',(w*c,h*3+50),'white')
    for i,p in enumerate(P): o.paste(p,(i%c*w,50+i//c*h))
    d=ImageDraw.Draw(o); f=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',22); x=20
    for col,t in(('#262626','solid (2.3 to 9 m high)'),('#7fc97f','all titans, 4 m from walls'),('#fdc086','only small titans, 2.4 m from walls'),('#a6cee3','outside of the wall'),('#c9b3dd','the game\'s own ground (before)')): d.rectangle((x,12,x+26,38),fill=col); d.text((x+34,12),t,fill='black',font=f); x+=60+d.textlength(t,font=f)
    import os; os.makedirs('/mnt/user-data/outputs',exist_ok=True); o.save('/mnt/user-data/outputs/navigation.png')
