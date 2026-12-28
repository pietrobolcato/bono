"""Compile the authored takes into reusable per-lane, per-bar event lists."""
import math
from pathlib import Path
import tempfile
import sys
import scores
import slip_cut
import tides
import solar

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import lz4blk

BANK = ROOT / 'firmware/src/bono_scores.h'

def printed_kit_events():
    """Re-sequence the original kit strikes at the written slice positions."""
    source = [(t-64, n, v) for t, _, op, n, v in slip_cut.drum_take() if t >= 64 and op == 1]
    events = []
    for bar in range(slip_cut.BARS):
        dest = 16*bar
        for start, length, pitch, gain in slip_cut.slices(bar, 'cut'):
            rate = 2**(pitch/12)
            if start >= 0:
                for at, note, velocity in source:
                    offset = (at-start)/rate
                    if 0 <= offset < length:
                        slip_cut.play(events, dest+offset, 0, note,
                                      max(1, round(velocity*gain)), min(.4,length-offset))
            dest += length
    return events

def emit():
    events, directory, lanes, chops = [], [], [], []
    with tempfile.TemporaryDirectory() as tmp:
        temp = Path(tmp)
        for i in range(3):
            scores.score(i,temp)
        slip_cut.save_score(temp/'3.score', slip_cut.harmony()+printed_kit_events(),slip_cut.BARS)
        for song in range(4):
            rows = (temp/f'{song}.score').read_text().splitlines()
            bpm = int(rows[0].split()[1])
            bars = 36 if song==3 else 24
            parts = [[[] for _ in range(bars)] for _ in range(4)]
            for row in rows[1:]:
                t, layer, op, key, value = row.split()
                # Center each event on the reference engine control block. Both
                # oscillator phase and sample-and-hold depend on this rounding.
                frame = max(0, math.ceil(float(t)*44100/32-.5))*32
                tick = frame*bpm*65536//(44100*240)
                bar, phase = divmod(tick,65536)
                if bar >= bars:
                    assert int(op)==0
                    continue
                code = (int(key) if int(op)==0 else 128+int(key) if int(op)==1 else int(op)-2+125)
                assert int(op)>1 or int(key)<125
                parts[int(layer)][bar].append((phase,code,int(value)))
            if song==3:
                for bar in range(bars):
                    dest=0
                    for src,length,pitch,gain in slip_cut.slices(bar,'cut'):
                        if src>=0:
                            chop=(src,int(2*length),pitch,round(gain*100))
                            if chop not in chops:chops.append(chop)
                            parts[0][bar].append((round(dest*4096),124,chops.index(chop)))
                        dest+=length
                    parts[0][bar].sort(key=lambda ev:ev[0])
            for lane in parts:
                lanes.append((len(directory),bars,int(song==3 and lane is parts[0])))
                for bar in lane:
                    directory.append(len(events))
                    events.extend(bar)
                directory.append(len(events))
    # Preserve old event indices (also randomisation seeds). Long arrangements
    # reference a shared library of identical per-bar performances.
    first = len(directory)
    cells, refs = {}, []
    for lane in tides.buoy()+tides.sluice()+tides.silver()+solar.orbit():
        lanes.append((first+len(refs),len(lane),0))
        for bar in lane:
            if bar not in cells:
                cells[bar] = len(cells)
                directory.append(len(events))
                events.extend(bar)
            refs.append(cells[bar])
    directory.append(len(events))
    assert len(cells)<=256 and len(events)<65536
    # Share four-bar phrases as well as individual bars. Keep these
    # constant tables in flash so adding bars costs no working memory.
    chunks, groups, lookup = [], [], {}
    assert first%4==0 and len(refs)%4==0
    for i in range(0,len(refs),4):
        bars = tuple(refs[i:i+4])
        if bars not in lookup:
            lookup[bars] = len(lookup)
            chunks.extend(bars)
        groups.append(lookup[bars])
    assert len(lookup)<=256
    assert refs==[chunks[4*groups[i//4]+i%4] for i in range(len(refs))]
    def rows(values,n):
        return '\n'.join('    '+','.join(values[i:i+n])+',' for i in range(0,len(values),n))
    # Keep every authored timestamp and gesture. Within 2048 events the
    # note/velocity and automation/value pairs fit in a one-byte dictionary.
    pairs, tokens, offsets = [], [], []
    # A short first page keeps the dense slip-cut gestures together.
    for start in range(-1600, len(events), 2048):
        block = [(code, value) for _, code, value in events[max(0,start):start+2048]]
        dictionary = dict.fromkeys(block)
        assert len(dictionary) <= 256, "split score dictionary into smaller blocks"
        offsets.append(len(pairs))
        pairs.extend(dictionary)
        indices = {pair: n for n, pair in enumerate(dictionary)}
        tokens.extend(indices[pair] for pair in block)
    # Within four adjacent bar entries the index advances by less than 256.
    # Store their low bytes plus the shared starting page; a wrap adds one page.
    assert all(0 <= v-directory[i & ~3] < 256 for i,v in enumerate(directory))
    packed = lz4blk.compress(bytes(tokens), thorough=True)
    assert lz4blk.decompress(packed) == bytes(tokens)
    # Control-block timestamps cluster in the high byte. Separating the
    # byte planes of their differences preserves all the low-bit timing.
    phases = [e[0] for e in events]
    deltas = [(v - prev) & 65535 for prev, v in zip([0] + phases, phases)]
    planes = bytes(v & 255 for v in deltas) + bytes(v >> 8 for v in deltas)
    timing = lz4blk.compress(planes, thorough=True)
    restored = lz4blk.decompress(timing)
    assert restored == planes and len(phases) == len(tokens)
    total = 0
    for i, phase in enumerate(phases):
        total = (total + restored[i] + 256 * restored[i+len(tokens)]) & 65535
        assert total == phase
    BANK.write_text('/* Generated by tools/bono/pack.py from the independent groove lanes. */\n'
                    +f'static uint16_t bono_phase[{len(tokens)}] __attribute__((section(".pool")));\n'
                    +'static const uint8_t bono_timing[]={\n'+rows(list(map(str,timing)),20)+'\n};\n'
                    +f'static uint8_t bono_token[{len(tokens)}] __attribute__((section(".pool")));\n'
                    +'static const uint8_t bono_packed_tokens[]={\n'+rows(list(map(str,packed)),20)+'\n};\n'
                    +'static const uint16_t bono_token_base[]={'+','.join(map(str,offsets))+'};\n'
                    +'static const struct {uint8_t code,value;} bono_gestures[]={\n'
                    +rows(['{%d,%d}'%e for e in pairs],8)+'\n};\n'
                    +'#define bono_gesture(i) bono_gestures[bono_token_base[((i)+1600)>>11]+bono_token[i]]\n'
                    +'static const uint8_t bono_cells[]={\n'+rows(list(map(str,chunks)),16)+'\n};\n'
                    +'static const uint8_t bono_groups[]={\n'+rows(list(map(str,groups)),16)+'\n};\n'
                    +f'static unsigned bono_cell_index(unsigned i){{return i<{first}?i:{first}+bono_cells[4*bono_groups[(i-{first})>>2]+(i&3)];}}\n'
                    +'static const uint8_t bono_bar_lo[]={\n'+rows([str(n & 255) for n in directory],16)+'\n};\n'
                    +'static const uint8_t bono_bar_page[]={\n'+rows([str(n >> 8) for n in directory[::4]],16)+'\n};\n'
                    +'static unsigned bono_bar_index(unsigned i)\n{\n'
                    +'    unsigned lo=bono_bar_lo[i];\n'
                    +'    return ((bono_bar_page[i>>2]+(lo<bono_bar_lo[i & ~3u]))<<8)+lo;\n}\n'
                    +'static const struct {uint16_t offset; uint8_t bars,sliced;} bono_lanes[]={\n'
                    +rows(['{%d,%d,%d}'%v for v in lanes],4)+'\n};\n'
                    +'static const struct {uint8_t start,half_steps; int8_t pitch;uint8_t gain;} bono_chops[]={\n'
                    +rows(['{%d,%d,%d,%d}'%v for v in chops],4)+'\n};\n')
if __name__=='__main__':
    emit()
