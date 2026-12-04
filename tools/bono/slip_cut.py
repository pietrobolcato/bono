"""Slip Cut. Print an original drum break with Tono, then splice the stereo take.

Run with a scratch directory, the native renderer, and 'loose' or 'cut'.
The two audition edits use the same written performance and synthesis.
"""
from pathlib import Path
import math
import subprocess
import sys
import wave

BPM = 152
STEP = 15 / BPM
BARS = 36

def save_score(path, notes, bars):
    with path.open('w') as f:
        f.write(f'3 {BPM} {bars * 16 * STEP + 3.25:.8f}\n')
        for t, layer, kind, pitch, value in sorted(notes):
            f.write(f'{max(0,t * STEP):.8f} {layer} {kind} {pitch} {value}\n')

def play(notes, at, layer, pitch, velocity, length):
    notes.extend([(at,layer,1,pitch,velocity),(at+length,layer,0,pitch,0)])

def drum_take():
    # Four deliberately different bars. Record a second pass so that the
    # start of each slice carries the room and cymbal decay from the last one.
    result=[]
    kicks=[[(0,119),(6.1,96),(10,108)],[(0,114),(2.88,77),(8.03,110),(13.93,90)],
           [(0,119),(7.55,85),(10.47,102)],[(.08,112),(3.04,75),(9.9,100)]]
    ghosts=[[(3.26,43),(7.04,55),(9.67,38),(14.84,49)],
            [(3.67,44),(6.8,56),(10.94,39),(13.52,51)],
            [(2.84,43),(5.73,39),(9.97,45),(14.55,53)],
            [(2.67,48),(7.17,53),(11.45,43),(14.15,61),(15.38,70)]]
    for bar in range(8):
        j=bar%4
        events=[(s,36,v) for s,v in kicks[j]]
        events += [(s,38,v) for s,v in ghosts[j]]
        events += [(4.11,38,118),(12.09 if j!=2 else 12.54,38,110)]
        # A very quiet rim following only the strong snare gives it a room edge.
        if j in (0,2):events+=[(4.20,37,69)]
        for beat in range(4):
            for off,v in ((0,46),(1.02,33),(2.12,74)):
                if off==1.02 and (j+beat)%3:continue
                is_open=off>2 and (beat+j)%4==2
                events.append((beat*4+off+(0.04 if beat==3 else 0),46 if is_open else 42,v-5*is_open))
        if j==1:events.append((14.65,51,54))
        if j==3:events.extend([(14.63,45,72),(15.35,47,60)])
        for s,k,v in events:play(result,bar*16+s,0,k,v,.43 if k!=46 else .87)
    return result

def harmony():
    result=[]
    # F# minor. Changing the upper two notes gives the long bed a shape
    # without forcing the sub to chase a chord progression every bar.
    upper=[(57,64,68),(57,64,71),(59,64,68),(56,63,68)]
    stabs=[(57,61,64,68),(57,61,66,71),(59,62,66,68),(56,61,64,68)]
    for bar in range(BARS):
        start=bar*16
        section=(bar//4)%4
        if bar%4==0:
            for j,k in enumerate(upper[section]):
                play(result,start+.4+j*.13,3,k,69-4*j,54 if bar!=16 else 61)
        if bar in (0,4,12,16,20,28,32):
            result.append((start,2,3,0,{0:72,4:82,12:89,16:95,20:78,28:91,32:72}[bar]))
        positions=([2.28,10.55],[],[6.34],[13.12])[bar%4]
        if 16<=bar<20:positions={16:[.34],17:[10.4],18:[],19:[6.55]}[bar]
        if bar==35:positions=[2.28]
        for s in positions:
            throw=bar%4==3 or bar in (16,17,35)
            result.append((start+s-.2,2,2,0,109 if throw else 32))
            for j,k in enumerate(stabs[section]):
                play(result,start+s+j*.022,2,k,87-3*j+(4 if throw else 0),1.05 if bar%2==0 else 1.7)
            result.append((start+s+2.4,2,2,0,26))
        if bar==0 or 16<=bar<19 or bar==35:continue
        root=(42,42,38,40)[section]
        bass=([(0.52,0,5.2),(8.90,0,2.9),(13.70,7,1.4)],
              [(1.20,0,3.3),(7.74,-5,2.4),(11.25,0,3.45)],
              [(.76,0,5.8),(10.9,0,2.45)],
              [(1.15,0,3.9),(8.68,-2,2.25),(14.44,0,1.10)])[bar%4]
        if bar==19:bass=[(12.5,-5,2.70)]
        if bar==34:bass=bass[:1]
        for i,(s,interval,length) in enumerate(bass):
            play(result,start+s,1,root+interval,108 if i==0 else 88,length)
    return result

def render_native(work,exe):
    for name,events,bars,mask in [('kit',drum_take(),8,1),('music',harmony(),BARS,14)]:
        score=work/(name+'.score');save_score(score,events,bars)
        with (work/(name+'.log')).open('w') as log:
            subprocess.run([exe,score,work/(name+'.wav'),'0',str(mask)],stderr=log,check=True)

def read(path):
    import numpy as np
    with wave.open(str(path)) as w:
        assert w.getnchannels()==2 and w.getsampwidth()==2
        return w.getframerate(),np.frombuffer(w.readframes(w.getnframes()),'<i2').reshape(-1,2)/32768.

def slices(bar,edit):
    # Each group gives source sixteenth, duration, playback pitch and gain.
    # Default bars remain whole. Edits keep the recorded room sound with the hit.
    j=bar%4
    base=16*j
    if bar<2:return [(base,12,0,.86),(44,4,0,.92)] if bar==0 else [(16,16,0,1)]
    if bar==16:return [(0,4,0,1),(36,2,-1,.84)]
    if bar in (17,18):return []
    if bar==19:return [(-1,8,0,0),(52,2,0,.65),(38,2,0,.56),(60,2,-1,.76),(60,1,0,.82),(63,1,1,.88)]
    if bar==35:return [(0,4,0,1),(44,2,-1,.86)]
    if bar in (7,15,27,31):
        if edit=='loose':return [(base,8,0,1),(24,4,0,1),(60,2,-1,.91),(62,2,0,.98)]
        if bar==15:return [(48,6,0,1),(6,2,0,1),(20,2,-1,1),(20,1,0,.8),(21,1,1,.86),(44,1,0,1),(44,.5,1,.79),(44,.5,2,.66),(62,1,-1,.92),(-1,1,0,0)]
        return [(48,6,0,1),(26,2,0,1),(4,3,-1,1),(39,1,0,.88),(60,2,0,1),(14,1,1,.86),(63,1,0,.94)]
    if bar in (5,9,13,21,25,29,33):
        if edit=='loose':return [(16,10,0,1),(42,2,0,1),(12,4,0,1)]
        return [(16,3,0,1),(19,3,0,1),(44,2,-1,.95),(8,2,0,1),(6,2,0,.9),(28,3,0,1),(47,1,0,.91)]
    if bar in (10,14,22,26,30) and edit=='cut':
        return [(32,6,0,1),(38,2,0,1),(0,3,0,.98),(43,1,0,.9),(12,2,-.65,.95),(62,2,0,1)]
    if bar==23 and edit=='cut':
        return [(48,8,0,1),(24,4,0,1),(60,1,0,1),(60,1,-1,.88),(62,2,0,1)]
    return [(base,16,0,1)]

def cut_mix(work,edit):
    import numpy as np
    rate,kit=read(work/'kit.wav')
    rate2,music=read(work/'music.wav');assert rate==rate2
    beatbed=np.zeros_like(music);unit=STEP*rate
    overlap=round(rate*.003)
    for bar in range(BARS):
        pos=float(16*bar)
        for src,length,pitch,gain in slices(bar,edit):
            dest=round(pos*unit);end=round((pos+length)*unit);pos+=length
            if src<0:continue
            count=end-dest+overlap
            where=(64+src)*unit+np.arange(count)*2**(pitch/12)
            lo=where.astype(int);weight=(where-lo)[:,None]
            part=(kit[lo]*(1-weight)+kit[lo+1]*weight)*gain
            edge=np.linspace(0,1,overlap)[:,None]
            part[:overlap]*=edge;part[-overlap:]*=1-edge
            beatbed[dest:dest+count]+=part
    # Glue only the printed kit; keep the synth bus and its stereo echoes open.
    beatbed=np.tanh(4.35*beatbed)/1.4
    stereo=.93*beatbed+.88*music
    assert np.max(abs(stereo))<1
    with wave.open(str(work/(edit+'.wav')),'wb') as out:
        out.setparams((2,2,rate,0,'NONE','not compressed'))
        out.writeframes(np.rint(stereo*32767).astype('<i2').tobytes())

if __name__=='__main__':
    work,exe=map(Path,sys.argv[1:3]);render_native(work,exe)
    for version in ('loose','cut'):cut_mix(work,version)
