"""Pack the printed stereo break and original acoustic instruments for random seeks.

Run tools/bono/source_audio.c first to export the original acoustic PCM. Supply
the Dust Steps recording from the reference renderer at its original sample rate.
"""
from pathlib import Path
import sys, wave
import numpy as np
from scipy.cluster.vq import kmeans2, vq
from scipy.signal import resample_poly
from slip_cut import slices
ROOT=Path(__file__).resolve().parents[2]
N=24

def table(f,ctype,name,data):
    a=np.asarray(data).ravel().tolist()
    f.write(f'static const {ctype} {name}[]={{\n')
    for i in range(0,len(a),24):
        f.write('    '+','.join(map(str,a[i:i+24]))+',\n')
    f.write('};\n')

def main(work,kit):
    with wave.open(str(kit)) as f:
        assert f.getframerate()==44100 and f.getnchannels()==2
        audio=np.frombuffer(f.readframes(f.getnframes()),'<i2').astype(float).reshape(-1,2)
    unit=44100*15/152
    start=int(64*unit)
    last=max((64+s)*unit+(round(length*unit)+134)*2**(pitch/12)
             for bar in range(36) for s,length,pitch,g in slices(bar,'cut') if s>=0)
    stereo=audio[start:int(last)+4]
    signals=[np.fromfile(work/f'{i}.pcm','<i2') for i in range(2,7)]
    mid=resample_poly(stereo.mean(axis=1),320,441)
    side=resample_poly((stereo[:,0]-stereo[:,1])/2,80,441)
    signals.extend([mid,side])
    anchors=np.arange(-128,128)
    def lut(power):
        return np.rint(np.sign(anchors)*(np.expm1(abs(anchors)/127*np.log1p(power))/power)*32767).clip(-32767,32767).astype(int)
    anchor_lut=lut(250)
    gain_lut=np.rint(np.expm1(np.arange(256)/255*np.log1p(32767))).astype(int)
    rows=[];scales=[];starts=[];blocks=[];lines=[];nrows=[]
    for signal in signals:
        signal=np.pad(signal,(0,N-len(signal)%N+1),mode='edge')
        samples=signal[:-1].reshape(-1,N)
        anchor=np.abs(signal[::N,None]-anchor_lut[None,:]).argmin(axis=1)
        aa=anchor_lut[anchor]
        baseline=aa[:-1,None]+(aa[1:]-aa[:-1])[:,None]*np.arange(N)/N
        residual=samples-baseline
        gain=np.maximum(1,abs(residual).max(axis=1))
        g=np.abs(gain[:,None]-gain_lut).argmin(axis=1)
        normalized=residual/np.maximum(1,gain_lut[g,None])
        rows.extend(normalized);scales.extend(g);starts.extend(anchor[:-1])
        lines.append(anchor[-1]);nrows.append(len(samples));blocks.append((samples,baseline))
    data=np.asarray(rows,dtype=np.float32);residual=data.copy();books=[];codes=[]
    for stage in range(2):
        book,_=kmeans2(residual,256,iter=22,minit='++',rng=617+stage)
        # Both tables share Q7 so the decoder needs just one multiply.
        quantized=np.rint(book*127).clip(-127,127).astype(np.int8)
        book=quantized.astype(np.float32)/127
        code,_=vq(residual,book);residual-=book[code]
        books.append(quantized);codes.append(code)
    arrays=np.column_stack((starts,scales,*codes)).astype('uint8')
    dest=ROOT/'firmware/src/bono_audio_data.h'
    offset=0
    with dest.open('w') as f:
        f.write('/* Generated from original recordings by tools/bono/pack_audio.py. */\n')
        table(f,'int16_t','bono_anchors',anchor_lut)
        table(f,'uint16_t','bono_scales',gain_lut)
        for j,book in enumerate(books):table(f,'int8_t',f'bono_shapes_{j}',book)
        for j,(size,(signal,baseline)) in enumerate(zip(nrows,blocks)):
            a=arrays[offset:offset+size]
            a=np.vstack((a,np.array([lines[j],0,0,0])))
            table(f,'uint8_t',f'bono_pcm_{j}',a)
            error=residual[offset:offset+size]*gain_lut[np.asarray(scales[offset:offset+size]),None]
            print(j,size,round(10*np.log10(np.mean(signal.astype(float)**2)/np.mean(error**2)),1),'dB')
            offset+=size
if __name__=='__main__':main(*map(Path,sys.argv[1:3]))
