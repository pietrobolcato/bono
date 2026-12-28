# SPDX-License-Identifier: GPL-3.0-only
"""Two dub takes. All times are in sixteenths. Each lane can be played alone."""
BARS = 96

def cell(*events, spread=.013):
    # Quantise dynamics only, keeping each gesture inside a byte dictionary.
    out = []
    for start, keys, v, gate in events:
        if isinstance(keys, str):
            out.append((start, {'echo':125, 'filter':126, 'room':127}[keys], v))
            continue
        for j,n in enumerate((keys,) if isinstance(keys,int) else keys):
            out += [(start+j*spread,n+128,5*round((v-3*j)/5)),(start+gate+j*spread,n,0)]
    assert all(0 <= t < 16 and 0 <= v <= 127 for t,_,v in out)
    return tuple(sorted((round(t*4096),n,v) for t,n,v in out))

def kit(*hits):
    return cell(*[(t,n,v,.32) for t,n,v in hits])

def arrange(library, rows):
    # Eight-bar phrases. Letter changes are independent per lane.
    sequence = ''.join(rows.split())
    assert len(sequence)==BARS, (len(sequence), rows)
    return [library[c] if c!='-' else () for c in sequence]

def buoy():
    # A wooden knock early in the bar. A much softer answer leans late.
    k = [(0,36,112),(3.06,45,97),(6.02,37,87),(8,36,94),(11.1,50,83),(14,42,72)]
    air = [(2.04,42,38),(5.12,42,29),(7.14,42,68),(10,46,84),(13.03,37,45)]
    drums = dict(a=kit(*k), b=kit(*k,(12.92,64,60),(15.1,42,37)),
                 c=kit(*k,*air), d=kit(*k,*air,(9.94,38,82),(15.02,63,72),(15.58,42,56)),
                 e=kit(*k[1:3],*k[4:]), f=kit(*k[:3],(7.8,42,52),(8,36,95),(11,38,98),(14.07,46,68)),
                 g=kit(*k[:4],(11.1,50,76),(12,36,86),(14.07,46,65),(15.45,37,51)),
                 h=kit(*k,*air,(3.58,64,59),(4.38,42,47),(9.91,38,87),(14.47,63,71),(15.07,42,51)))
    low = dict(a=cell((.08,34,98,2.22),(5.91,34,70,.91),(8.06,34,88,2.9)),
               b=cell((.08,34,101,2.22),(8.06,34,88,2.9),(13.08,29,80,1.56)),
               c=cell((.08,30,97,3.75),(7.98,30,91,3.2),(12.02,32,81,2.18)),
               d=cell((.05,27,96,3.75),(8.04,34,94,2.25),(14,32,63,1.86)),
               e=cell((.05,34,92,5.68)))
    # Echo throws and inharmonic overtones do most of the answering.
    glass = dict(a=cell((0,'echo',56,0),(3.06,58,92,1.1),(6.04,70,56,.42),(12.98,65,63,.65)),
                 b=cell((.05,53,79,.71),(3.06,58,98,1.14),(7.15,72,63,.51),(11.07,58,69,1.14),(13.91,68,53,.7)),
                 c=cell((0,'echo',86,0),(3.06,58,83,1),(9.06,77,47,.56),(13,72,58,.9),(15,65,44,.44)),
                 d=cell((1.91,65,64,.7),(3.06,58,94,1.21),(7.1,61,70,1),(11.09,56,67,1),(12.99,70,44,.5)),
                 e=cell((0,'echo',77,0),(1.05,80,49,.47),(4.98,77,61,1.31),(9,72,57,.81),(14.06,73,55,.68)),
                 f=cell((3.04,65,68,.8),(6,70,56,.9),(9.11,75,45,.62),(10,73,49,1.35),(13.17,68,61,1)))
    bloom = dict(a=cell((0,'filter',71,0),(.1,(53,60,61,68),67,14.55)),
                 b=cell((0,'filter',94,0),(2,(53,60,65),73,13.77)),
                 c=cell((0,'filter',80,0),(.06,(51,58,65),74,15.65)),
                 d=cell((0,'filter',102,0),(2.04,(56,60,65,70),71,10.66)),
                 e=cell((0,'filter',113,0),(.1,(49,56,60,65),67,15.49)),
                 f=cell((1,(48,53,60),57,13.89)))
    return [
        arrange(drums,'aaabaaab aaabacag ccadccag e-e-aeeg cccdccfg facdccag aaabae-e --ee-eea aaabccag cchfddhg chcdhabg aaabe-e-'),
        arrange(low,  'aaaabaaa aaabaaaa aaabdacb ----e--e aaabccdb daabcadb e--e---- -------e aaaabaac ddaaccdb aaabccdb aaaae---'),
        arrange(glass,'abacabad abacabad adbcafdc a-c-e-f- abadcafd adecbafc a--c--d- e-f-ec-f adacabad aefdbcef bdfebaac adace-f-'),
        arrange(bloom,'-------- -------- a---b--- --c---f- a-b-c-da a--bccd- a---f--- ed-cdba- ----c-b- aacdbeed ca-bda-- f---a---')]

def sluice():
    kick = [(0,36,104),(6.03,36,74),(10.05,36,92)]
    ticks = [(2.02,42,69),(5.17,37,35),(7.07,42,70),(9.14,42,45),(12.07,37,74),(14.03,46,80)]
    drums = dict(a=kit(*kick),b=kit(*kick,(3.16,37,30),(13.12,64,45)),
                 c=kit(*kick,*ticks),d=kit(*kick,*ticks,(3.92,42,43),(11,38,52),(15.23,42,34)),
                 e=kit((0,36,105),(4,36,92),(8,36,98),(12,36,96),(6,42,45),(14,42,54)),
                 f=kit((0,36,107),(4,36,97),(8,36,101),(12,36,100),*ticks,(3.09,42,39),(10,42,55),(15,37,45)),
                 g=kit(*ticks[1:4],(12.09,46,42)),
                 h=kit((0,36,105),(4,36,90),(8,36,97),(12,36,96),*ticks,
                       (1.14,42,46),(3.02,63,52),(6.03,42,72),(10.08,46,74),
                       (11.52,42,45),(12.79,37,38),(15.12,42,58)))
    low = dict(a=cell((.11,36,98,1.43),(6.06,36,81,1.07),(10.19,35,74,.99)),
               b=cell((.11,36,94,1.76),(6,36,79,1),(10.18,36,87,1.44),(14,31,60,1.11)),
               c=cell((.05,32,103,1.79),(6,32,81,1.19),(10.04,34,80,1.64)),
               d=cell((.14,31,94,2.18),(7.03,31,56,.86),(10.1,36,83,1.16)),
               e=cell((.04,31,94,2.33),(4.04,31,85,2.33),(8,31,94,2.5),(12.12,31,90,2.01)))
    # The sub supplies the roots. Let the delay complete the chord between
    # two-note shells, especially through the fastest repeated strikes.
    i,j,h=(63,70),(55,65),(58,67)
    stabs = dict(a=cell((0,'filter',79,0),(0,'echo',40,0),(2.16,(60,63,70),91,.39),(3.02,i,51,.24),(8.92,i,47,.34),(13.08,j,66,.5)),
                 b=cell((0,'filter',67,0),(2.15,i,59,.35),(7.97,j,72,.58),(9.41,j,47,.31)),
                 c=cell((0,'filter',92,0),(0,'echo',61,0),(2.12,i,106,.48),(4.87,h,62,.42),(7.92,j,77,.25),(13.07,i,91,.51)),
                 d=cell((0,'filter',103,0),(1.99,i,108,.53),(5.02,h,78,.36),(8.01,j,80,.32),(9.46,j,47,.28),(10.84,j,37,.24),(14.09,h,87,.38)),
                 e=cell((0,'echo',93,0),(0,'filter',57,0),(2.07,(55,65,70),95,1.07)),
                 f=cell((0,'filter',69,0),(0,'echo',79,0),(11.07,h,53,.56),(14.07,j,44,.37)),
                 g=cell((0,'filter',97,0),(0,'echo',59,0),(2.04,h,105,.5),(7,j,83,.35),(7.68,j,62,.28),(8.32,j,46,.24),(9.98,i,57,.45),(13.1,h,69,.35)))
    air = dict(a=cell((0,'filter',76,0),(.01,60,78,15.7)),
               b=cell((0,'filter',85,0),(5,60,75,10.7)),
               c=cell((0,'filter',90,0),(2.11,67,81,5.99)),
               d=cell((0,'filter',82,0),(.1,60,74,12.7)),
               e=cell((0,'filter',94,0),(5.1,55,62,1.6),(8.12,55,70,1.21),(13.1,60,87,2.61)))
    return [
        arrange(drums,'aaabaaab abababab aaabcccd gagagabb aaabcccd cccdccdg gaag--gg aaaabeee eeefefhf hffehffh fheheccd aabagaag'),
        arrange(low,  'aaabaaab abababab aaabaacb -a-a-abb aaabacbd cdabacad -aa----- aaaabeee eeeeeeee eeeeeeee eeeedcdb aada--a-'),
        arrange(stabs,'ab-babfa abacfbce accdagce e-f--b-b abcgccde agcdgcde -f--e-f- a-faeb-f bgc-agce adcggcde ccfe--e- --f-b---'),
        arrange(air,  'aab-d-ab aabdacbe aabdacde dabdabbd dbacddbe baddbbce dacdabac daacdbad ddbdcbde dbdaebce daacbbdd aabad-a-')]

def silver():
    # F minor. The second downbeat is implied until the middle of the take.
    # Reserve the back half of the bar for the high, delayed answer.
    pulse = [(0,36,112),(6.08,36,92),(11.01,36,89)]
    sand = [(2.04,42,66),(3.2,42,37),(7.07,37,58),(10.05,46,68),(14.02,42,81)]
    motor = [(0,36,110),(4,36,98),(8,36,105),(12,36,100)]
    drums = dict(a=kit(*pulse), b=kit(*pulse,(3.15,45,52),(15.12,37,60)),
                 c=kit(*pulse,*sand,(12.02,38,69)),
                 d=kit(*pulse,*sand,(4.05,38,82),(9.12,50,45),(12.07,38,80),(15,42,50)),
                 e=kit(*motor,*sand), f=kit(*motor,*sand,(5.07,45,61),(11.16,42,45),(13.11,63,64)),
                 g=kit(*sand[1:]), h=kit((0,36,110),(3.1,37,52),(6,36,92),(8,38,81),
                                            (10.1,38,60),(11.15,42,43),(12,38,80),(12.73,38,59),(13.35,38,43)))
    bass = dict(a=cell((.11,29,106,4.7),(7.07,29,74,2.82),(12.12,36,64,1.7)),
                b=cell((.12,29,103,5.65),(7,32,76,3.21),(12.13,27,87,3.2)),
                c=cell((.09,37,83,5.86),(7.03,37,65,2.8),(12.11,32,74,2.8)),
                d=cell((.13,34,92,5.5),(7.08,34,71,2.8),(11.05,36,79,3.7)),
                e=cell(*[(i+1.96,29,92,1.92) for i in (0,4,8,12)]),
                f=cell((.09,29,95,8.71)))
    # Optional chord reply when using a polyphonic patch on the third lane.
    call = dict(a=cell((3.06,(56,63),90,.6),(11.09,60,67,1.95)),
                b=cell((2.12,68,59,1.1),(7.11,(60,67),81,.81),(14,63,60,.7)))
    # Let the upper tones enter a little later, leaving room for the sub.
    def glass(*events):
        return cell(*events, spread=.068)
    chords = dict(a=glass((0,'filter',78,0),(.1,(56,60,67),78,15.62)),
                  b=glass((0,'filter',98,0),(1.95,(53,60,63),67,13.76)),
                  c=glass((0,'filter',88,0),(.08,(53,60,68),72,15.7)),
                  d=glass((0,'filter',91,0),(.1,(56,63,70),68,15.4)),
                  e=glass((0,'filter',107,0),(2.01,(60,63,72),71,12.25)),
                  f=glass((4.1,75,63,6.2),(11.1,72,48,4.5)))
    return [
        arrange(drums,'----g--g aaabaaab acbcacbh cccdccdg dcddcddh aabgcchg --g----- ga-gaaah eeefeeef effhffeh dcddccdg aabaacbh'),
        arrange(bass, 'f------- aaaabaab aaabccdd aaabaaab aaaaccdd aaabccdf ----f--- f---aab- eeeeccdd eeeeeeeb aaaaccdd aaabaaab'),
        arrange(call, '---a--b- a--ba-b- a-a-b-ab a-b-a-ab a-ab-b-a --b-a-a- ----a--- b---a--b -a-b--ab --abab-a a-b--b-- a-a-b-ab'),
        arrange(chords,'a-f-b-cd a---b--f b---c-d- --a---b- a-b-c-de --e-c-d- a-f-ecdf c-e-b-f- ----c-d- --a----f a-b-c-d- ----a-b-')]
