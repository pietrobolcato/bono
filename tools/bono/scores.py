"""Original 24-bar performance scores. Units below are sixteenth notes."""
from pathlib import Path
import math, random, sys

def score(track, folder):
    bpm=(110,134,144)[track]
    step=15/bpm
    rng=random.Random(7901+track)
    events=[]
    def send(p,layer,op,key,val):
        events.append((max(0,p*step),layer,op,key,val))
    def note(p,layer,key,vel,duration):
        send(p,layer,1,key,vel)
        send(p+duration,layer,0,key,0)
    def drums(p,key,vel,lag=0):
        note(p+lag,0,key,min(127,max(1,vel)),.52 if key==46 else .34)
    def chord(p,layer,keys,velocity,length):
        for i,key in enumerate(keys):
            note(p+i*.018,layer,key,max(18,velocity-2*i),length+i*.03)
    for bar in range(24):
        b=bar*16
        if track==0:
            # An Eb minor ninth answers the off-beat. The last chord alone opens the echo.
            chords=[(54,61,65,70),(54,61,65,70),(53,60,63,70),(54,61,65,68)]
            voicing=chords[(bar//2)%4]
            if bar in (0,4,8,12,16,20):
                chord(b+.25,3,[(58,65),(56,63),(58,66)][(bar//4)%3],62,48)
            chords_at=([2.15,10.12] if bar%4==0 else [6.18] if bar%4==1 else [2.15,13.15] if bar%4==2 else [10.15])
            for j,s in enumerate(chords_at):
                if bar<2 and j>0:continue
                if 16<=bar<20 and bar!=16 and s<9:continue
                thrown=bar%4==3 or bar in (0,16,22)
                send(b+s-.13,2,2,0,108 if thrown else 24)
                note_length=.8 if j or bar%2 else 1.45
                chord(b+s,2,voicing,99 if thrown else 82,note_length)
                send(b+s+2.4,2,2,0,23)
            groove=2<=bar<16 or 20<=bar<23
            for s in ([0,4,8,12] if groove and bar>=4 else [0,8] if groove else []):
                drums(b+s,36,112 if s==0 else 94 if s==12 else 104)
            if groove:
                for s in ([4,12] if bar%2 else [12]):drums(b+s,37,86,.085)
                for s in [2,6,10,14]:
                    drums(b+s,46 if s==14 and bar%4==2 else 42,62 if s%8==2 else 77,.08+rng.uniform(-.035,.035))
                if bar%4==3:drums(b+15,42,39,.11)
                bass=([(1,39,3.1),(9.55,39,2.0),(14.3,46,1.2)],[(2,39,4.8),(11,37,1.8)],
                      [(1,34,3.5),(7.25,41,1.5),(10.5,34,2.7)],[(2.15,37,3.8),(10.5,34,2.1)])
                for s,key,length in bass[bar%4]:note(b+s,1,key,100 if s<4 else 79,length)
            if bar in (17,19):drums(b+12,37,60,.09)
        elif track==1:
            # Two-bar kick conversation. Ghost answers anticipate, rather than duplicate, the backbeat.
            if bar%4==0:
                chord(b,3,[(56,63,70),(55,62,68),(56,63,72)][(bar//4)%3],70,53)
            broken=bar<16 or 19<=bar<23
            if broken:
                kick_a=[(0,117),(6.4,91),(10,106)]
                kick_b=[(0,114),(3.7,72),(7.1,104),(13.6,91)]
                for s,v in (kick_b if bar%2 else kick_a):
                    if (bar==0 or bar==18) and s>7:continue
                    drums(b+s,36,v)
                for s in (4,12):
                    send(b+s-.08,0,4,0,64 if s==12 else 41)
                    drums(b+s,38,107 if s==12 else 97,.075 if s==4 else .04)
                    send(b+s+1.45,0,4,0,10)
                if bar%4==3:
                    send(b+11.85,0,2,0,56)
                    send(b+13.25,0,2,0,0)
                if bar>=2:
                    for s,v in ([(9.2,36),(13.85,48)] if bar%2==0 else [(2.65,42),(11.25,50),(15.15,43)]):
                        drums(b+s,38,v)
                    for s in [0,2,5,6,8,10,13,14]:
                        drums(b+s,46 if s==14 and bar%3==2 else 42,53+(s%5)*5+rng.randint(-6,5),.12 if s%2 else -.04)
                    if bar%4==3:
                        for j,v in enumerate((38,49,62)):drums(b+14.67+j*.43,42,v)
                if bar%4 in (1,3):drums(b+9.55,37,65)
                if bar>=2:
                    for s,n,v,d in ([(.55,41,112,3.15),(7.25,41,86,1.25),(10.8,36,99,3.25)] if bar%2==0
                                     else [(1.0,41,109,3.9),(6.5,44,84,1.3),(14,39,92,1.45)]):
                        note(b+s,1,n,v,d)
            elif bar==18:
                for s,v in [(10,44),(12,60),(13.7,68),(15,82)]:drums(b+s,38,v)
            if bar%2==1 or bar in (0,16):
                st=6.3 if bar%4 in (0,1) else 10.1
                keys=(56,63,67) if bar%4 in (0,1) else (55,62,68)
                if 16<=bar<19:keys=(58,63,70)
                send(b+st-.16,2,2,0,86 if bar%4==3 else 27)
                chord(b+st,2,keys,80 if bar<16 else 89,2.3)
                send(b+st+3.1,2,2,0,24)
                if bar%4==3:note(b+14.12,2,72 if bar%8==3 else 70,58,1.1)
        else:
            # Slow C# pedal and widely spaced third-beat snares at 144. Fast metal answers the empty space.
            if bar%4==0:
                voicing=[(56,63,68),(54,61,68),(52,59,66)][(bar//4)%3]
                chord(b,3,voicing,74,55)
            beat=(bar<14 or 18<=bar<23)
            if beat:
                for s,v in ([(0,117),(10.65,86)] if bar%2==0 else [(0,113),(6.8,77),(13.7,96)]):
                    drums(b+s,36,v)
                drums(b+8,38,119,.09)
                if bar%4==3:drums(b+15.1,37,62)
                if bar>=2:
                    hats=[(2,56),(5.9,44),(10,63),(14,57)]
                    if bar%4 in (1,3):hats.extend([(12.7,38),(13.36,54),(14.7,37),(15.35,48)])
                    for s,v in hats:drums(b+s,42,v+rng.randrange(-4,5),.035)
                    if bar%4==2:drums(b+6.15,46,61)
                root=(37,37,33,35)[(bar//2)%4]
                note(b+.83,1,root,109,6.2 if bar%2==0 else 4.7)
                if bar%2==0:note(b+10.1,1,root+7,80,3.85)
                elif bar%4==3:note(b+14.4,1,root+12,76,1.05)
            if bar%2==0 or bar in (15,17,23):
                top=[73,68,71,75,73,68,66,71][(bar//2)%8]
                time=3.17 if bar%4==0 else 11.65
                send(b+time-.16,2,2,0,96 if bar%4==2 else 35)
                note(b+time,2,top,80,1.65)
                if bar%4==2:note(b+time+2.45,2,top-7,49,.85)
                send(b+time+4,2,2,0,28)
        if bar in (0,8,16,20):
            send(b,2,3,0,((70,82,93,74),(79,87,96,80),(78,91,100,85))[track][(0,8,16,20).index(bar)])
    events.sort()
    with (folder/f'{track}.score').open('w') as f:
        f.write(f'{track} {bpm} {24*16*step+3:.7f}\n')
        for t,k,op,n,v in events:f.write(f'{t:.7f} {k} {op} {n} {v}\n')
if __name__=='__main__':
    for i in range(3):score(i,Path(sys.argv[1]))
