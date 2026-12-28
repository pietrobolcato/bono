# SPDX-License-Identifier: GPL-3.0-only
"""Four independently assignable 96-bar parts. Sixteenth-note time, C minor."""
from tides import cell, kit

def orbit():
    # The kick doesn't follow the moving accents. A double of the quiet rim
    # becomes the only pulse as the bass falls away on the second ascent.
    pulse = [(0,36,110),(4,36,95),(8,36,105),(12,36,95)]
    taps = [(3.05,45,65),(6.04,42,75),(11.1,37,75),(14.04,42,70)]
    lift = [(2.03,42,50),(7.08,64,45),(10.05,46,75),(15.1,42,45)]
    drums = dict(a=kit(*pulse), b=kit(*pulse,*taps), c=kit(*pulse,*taps,*lift),
                 d=kit(*pulse,*taps,*lift,(13,45,80),(15.53,37,65)),
                 e=kit(*taps), f=kit(*pulse[:2],*taps[:2],(9.03,45,85)),
                 g=kit((10.05,46,80),(13,45,85),(14.5,45,55),(15.1,37,70)))
    # Bass opens up from a clipped offbeat to longer notes below the voices.
    bass = {k: cell((1.77,n,95,1.82),(5.87,n,75,1.35),
                    (8.94,n+12,60,.71),(10,n,95,2.24),(14.07,31,75,1.46))
            for k,n in zip('abcd',(36,32,27,34))}
    bass.update({k:cell((.04,n,95,10.86)) for k,n in zip('efgh',(36,32,27,34))})
    # Vocal pickup, descending answer, then the same breath a sixth higher.
    voice = dict(a=cell((10,60,80,3.75),(14,63,70,1.88)),
                 b=cell((0,67,100,10.4),(12,65,75,3.85)),
                 c=cell((0,63,85,12.92)), d=cell((5.9,62,90,9.75)),
                 e=cell((0,70,95,13.92)), f=cell((0,72,110,15.9)),
                 g=cell((0,74,90,5.9),(6,72,80,1.8),(8,67,100,7.65)),
                 h=cell((1.93,67,75,4.8),(9.91,68,90,5.8)),
                 i=cell((0,75,105,15.9)), j=cell((0,72,85,6),(7.9,70,85,6)),
                 k=cell((0,67,85,15.85)))
    # Chord tones connect across bars, with a new top line on the return.
    # The pickup is inside the bar so a lane swap can never orphan a note.
    chords = [(48,55,62),(44,55,63),(51,58,67),(46,53,62),
              (55,63,72),(51,60,67),(55,62,70),(53,62,70)]
    pad = {}
    for k,notes in zip('abcdefgh', chords):
        pad[k] = cell((0,notes,90 if k<'e' else 105,15.85),spread=.057)
        pad[k.upper()] = cell((0,notes[1:],80,15.8),spread=.083)

    def lane(bank, sequence):
        rows = ''.join(sequence.split())
        assert len(rows)==96
        return [bank[c] if c!='-' else () for c in rows]

    return [lane(drums,'aaaabbbb bbbcbbcd cccbcccd cccbcccf cccdcccd bbbbeeee eeee---- -------g cccdcccd cccdbbbf bbbbaaaf eeeegaaa'),
            lane(bass, 'aaaaaabb ccddaaaa aabbccdd aabbccdd aabbccdd effggghh effggghh -------- aabbccdd aaaabbdd eeffgghh eeee----'),
            lane(voice,'-------a b-cd---- -h-ej--a b-cd-hd- ffijg-hd k---c--d k---c--d ffijg-e- ffijg-hd k---c-d- -h-ej--a b-cd----'),
            lane(pad,  '-------- CCDD---- --BBccdd eefFgghh -------- a-b-ccdd eefFgghh eeffgghh eeffgghh ----BBDD eeffgghh aaAA----')]
