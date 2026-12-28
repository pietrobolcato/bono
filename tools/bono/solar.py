# SPDX-License-Identifier: GPL-3.0-only
"""Four independently assignable 96-bar parts. Sixteenth-note time, C minor."""
from tides import cell, kit

def orbit():
    # Two interlocking kick patterns. The snare
    # leans late. The hats break into thirty-seconds before the cut.
    pulse = [(0,36,110),(6.04,36,85),(10.5,36,95)]
    skip = [(0,36,105),(3.05,36,70),(9,36,100),(14.04,36,80)]
    snaps = [(4.04,38,75),(12.04,38,85)]
    dust = [(2.03,42,50),(5.12,42,45),(7.08,37,45),
            (10.05,46,60),(11.53,42,45),(15.1,42,45)]
    drums = dict(a=kit(*pulse,(12.04,37,65)),
                 b=kit(*skip,*snaps,(7.08,42,50),(11.53,37,45)),
                 c=kit(*pulse,*snaps,*dust,(8.04,38,45)),
                 d=kit(*skip,*snaps,*dust,(8.04,38,45),(13.54,38,45)),
                 e=kit((6.04,42,50),(11.1,37,65),(14.04,42,60)),
                 f=kit(*pulse[:2],*snaps[:1],(7.08,37,55)),
                 g=kit((10.05,46,60),(12.04,38,75),(13.54,38,45),
                       (14.04,36,80),(15.1,37,50),(15.53,38,55)))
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

    return [lane(drums,'aaaeabab abacbcbf cbcdcbcd bcbacbcf cdcdbcdd abafeeee eeee---- -------g cbcdcbcd cddfcabf abaeabab eeeegaaf'),
            lane(bass, 'aaaaaabb ccddaaaa aabbccdd aabbccdd aabbccdd effggghh effggghh -------- aabbccdd aaaabbdd eeffgghh eeee----'),
            lane(voice,'-------a b-cd---- -h-ej--a b-cd-hd- ffijg-hd k---c--d k---c--d ffijg-e- ffijg-hd k---c-d- -h-ej--a b-cd----'),
            lane(pad,  '-------- CCDD---- --BBccdd eefFgghh -------- a-b-ccdd eefFgghh eeffgghh eeffgghh ----BBDD eeffgghh aaAA----')]
