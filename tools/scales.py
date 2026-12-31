"""src/scales.h: Tessera's 77 scales as Strofa has them, from Tessera's firmware/src/scales.h (its path is the argument; needed only when they change).
Forty have steps of their own and are Strofa's SCALE, each step on the key nearest it; the other 37 (twelve notes or more, or an even division) are TUNE: ways to tune the keys.
Songs are saved with these numbers, so the order is FIXED: only add at the end."""
import re, sys, pathlib
S = open(sys.argv[1]).read()
names = re.findall(r'"([^"]*)"', re.search(r'N_SCALE\[\] = \{(.*?)\};', S).group(1)); assert len(names) == 77
mask = [int(x, 16) for x in re.search(r'SCALE_MASK\[\] = \{(.*?)\};', S).group(1).split(',')]
P = {names[i]: [k * 10000 for k in range(12) if m >> k & 1] + [120000] for i, m in enumerate(mask)}
P.update({names[int(i)]: [int(x) for x in v.split(',')] for i, v in re.findall(r'SCALE_P(\d+)\[\] = \{(.*?)\};', S)}); assert set(P) == set(names)
SCALE = [l.split(':') for l in '''MAJ:MAJOR:Major|MIN:MINOR:Minor|DOR:DORIA:Dorian|MIX:MIXO:Mixolydian|PHRY:PHRYG:Phrygian|LYD:LYDIA:Lydian|LOC:LOCRI:Locrian|HARM:HARM:Harmonic minor|MEL:MELOD:Melodic minor|PEN:PNMAJ:Major pentatonic
MPEN:PNMIN:Minor pentatonic|BLUES:BLUES:Blues|WHOLE:WHOLE:Whole tone|DIMHW:DIMHW:Half-whole dim|DIMWH:DIMWH:Whole-half dim|CHR:CHROM:Chromatic|JI-MAJ:JIMAJ:Just major|JI-MIN:JIMIN:Just minor|JI-7:JI-7:Just diatonic|HARM8:HARM8:Harmonics 8 to 16|HARRIS:HARRI:Harrison 8-tone
RAST:RAST:Rast|BAYATI:BAYAT:Bayati|HIJAZ:HIJAZ:Hijaz|SABA:SABA:Saba|HUSAYN:HUSAY:Husayni|SIKAH:SIKAH:Sikah|RAST-J:RASTJ:Rast, just|SABA-J:SABAJ:Saba, just|SLENDR:SLNDR:Slendro|PELOG:PELOG:Pelog
IN:IN:In|YO:YO:Yo|HIRA:HIRAJ:Hirajoshi|IWATO:IWATO:Iwato|KUMOI:KUMOI:Kumoi|RYUKYU:RYUKY:Ryukyu|MINYO:MINYO:Min'yo|5EDO:5EDO:5 equal steps|7EDO:7EDO:7 equal steps'''.replace('\n', '|').split('|')]
TUNE = [l.split(':') for l in '''JI-12:JI-12:Just, 12 notes|JI-7L:JI-7L:Just, 7-limit|HARM16:HRM16:Harmonics 16 to 32|PARTCH:PRTCH:Partch, 43 notes|PYTH:PYTH:Pythagorean|MT-1/4:MT1/4:1/4-comma meantone|MT-1/3:MT1/3:1/3-comma meantone|MT-1/6:MT1/6:1/6-comma meantone
WERCK3:WERCK:Werckmeister III|KIRN3:KIRN3:Kirnberger III|VALLOT:VALLO:Vallotti|YOUNG2:YOUNG:Young II|SHRUTI:SHRUT:Shruti, 22 notes|BP-JI:BP-JI:Bohlen-Pierce, just|BP-ET:BP-ET:Bohlen-Pierce'''.replace('\n', '|').split('|')]
EDO = [n for n in names if n.endswith('EDO') and n not in ('5EDO', '7EDO')]; TUNE += [[n, n, f'{n[:-3]} equal steps'] for n in EDO]
assert sorted(x[0] for x in SCALE + TUNE) == sorted(names)
key = lambda p: (p + 5000) // 10000
MAJ = {0, 2, 4, 5, 7, 9, 11}
def major_of(ks):                                            # whose key signature it is spelled in: the major key that has most of it (its own, or its relative, first)
    first = [3, 10, 8, 5, 1, 0] if 3 in ks and 4 not in ks else [0, 5, 7, 10, 3, 8]
    return max(first, key=lambda m: (len({(k - m) % 12 for k in ks} & MAJ), -first.index(m)))
out = ['/* Made by tools/scales.py from Tessera\'s scales: change it there. FIXED: songs keep these numbers, so only add at the end. */',
       'typedef struct { char name[6]; const char *title; u8 n, major, key[12]; signed char off[12]; } scale_t;      /* how many steps; the major key it is spelled in; each step\'s key from the keynote, and how far off that key it is, in cents */',
       'static const scale_t SCALE_[] = {']
FIX = {'MAJ': 0, 'MIN': 3, 'DOR': 10, 'MIX': 5, 'PHRY': 8, 'LYD': 7}
for t, n, title in SCALE:
    p = P[t]; ks = [key(x) for x in p[:-1]]; assert len(set(ks)) == len(ks) <= 12 and max(ks) < 12 and len(n) < 6 and len(title) < 21, t
    off = [round((x - k * 10000) / 100) for x, k in zip(p, ks)]; m = FIX.get(t, major_of(ks))
    out.append(f'    {{"{n}", "{title}", {len(ks)}, {m}, {{{",".join(map(str, ks))}}}, {{{",".join(map(str, off)) if any(off) else 0}}}}},')
GROUPS = [('MODES', 'MAJ'), ('WESTERN', 'HARM'), ('JUST', 'JI-MAJ'), ('MAQAM', 'RAST'), ('GAMELAN', 'SLENDR'), ('JAPAN', 'IN'), ('EQUAL', '5EDO')]      # the SCALE page's: a name, and the first scale it has. They are in SCALE's order; one added at the end of that goes in the last group, or gets one
LIST = {'HARM': 'HARM MINOR', 'MEL': 'MEL MINOR', 'PEN': 'MAJOR PENTA', 'MPEN': 'MINOR PENTA', 'DIMHW': 'HALF-WHOLE', 'DIMWH': 'WHOLE-HALF', 'JI-7': 'DIATONIC', 'HARM8': 'HARM 8-16', 'HARRIS': 'HARRISON 8', '5EDO': '5 EQUAL', '7EDO': '7 EQUAL'}      # and its names, where the title is too long: twelve letters
lst = [LIST.get(t, title.upper()) for t, n, title in SCALE]; assert all(len(x) < 13 for x in lst) and all(len(x) < 8 for x, _ in GROUPS)
starts = [[t for t, *_ in SCALE].index(f) for _, f in GROUPS] + [len(SCALE)]; assert starts == sorted(starts)
out += ['};', f'enum {{ SCALES = {len(SCALE)}, TUNES = {len(TUNE) + 1} }};', 'typedef struct { char name[6]; const char *title; u8 n; const u16 *at; } tune_t;      /* how many steps to its period; where they are, in tenths of a cent, the period last. No steps given: an octave in equal parts */']
out += ['static const char *const SC_LIST[SCALES] = {' + ', '.join(f'"{x}"' for x in lst) + '};      /* on the SCALE page */',
        f'enum {{ SC_GROUPS = {len(GROUPS)} }}; static const char *const SC_GROUP[SC_GROUPS] = {{' + ', '.join(f'"{x}"' for x, _ in GROUPS) + '}; static const u8 SC_FIRST[SC_GROUPS + 1] = {' + ','.join(map(str, starts)) + '};      /* its groups, and where each begins */']
rows = ['    {"OWN", "The scale\'s own", 0, 0},']
for t, n, title in TUNE:
    p = P[t]; assert len(n) < 6 and len(title) < 21, t
    if t in EDO: rows.append(f'    {{"{n}", "{title}", {len(p) - 1}, 0}},'); assert all(abs(x - 120000 * i / (len(p) - 1)) < 1 for i, x in enumerate(p)); continue
    c = 'T_' + re.sub(r'\W', '_', t); out.append(f'static const u16 {c}[] = {{{",".join(str(round(x / 10)) for x in p)}}};'); rows.append(f'    {{"{n}", "{title}", {len(p) - 1}, {c}}},')
out += ['static const tune_t TUNE_[TUNES] = {'] + rows + ['};']
TLIST = dict(zip([t for t, *_ in TUNE[:15]], ['JUST 12', 'JUST 7-LIM', 'HARM 16-32', 'PARTCH 43', 'PYTHAGOREAN', '1/4 MEANTONE', '1/3 MEANTONE', '1/6 MEANTONE', 'WERCKMEISTER', 'KIRNBERGER', 'VALLOTTI', 'YOUNG II', 'SHRUTI 22', 'BOHLEN JUST', 'BOHLEN EQUAL']))      # on the TUNING page: twelve letters
tl = ["SCALE'S OWN"] + [TLIST.get(t) or t[:-3] + ' EQUAL' for t, *_ in TUNE]; tg = [('OWN', 0), ('JUST', 1), ('HISTORY', 5), ('OTHER', 13), ('EQUAL', 16)]
assert len(tl) == len(TUNE) + 1 and all(len(x) < 13 for x in tl) and tl[5] == 'PYTHAGOREAN' and tl[13] == 'SHRUTI 22' and tl[16] == '9 EQUAL'
out += ['static const char *const TN_LIST[TUNES] = {' + ', '.join(f'"{x}"' for x in tl) + '};      /* on the TUNING page */',
        f'enum {{ TN_GROUPS = {len(tg)} }}; static const char *const TN_GROUP[TN_GROUPS] = {{' + ', '.join(f'"{x}"' for x, _ in tg) + '}; static const u8 TN_FIRST[TN_GROUPS + 1] = {' + ','.join(str(k) for _, k in tg) + f',{len(tl)}' + '};      /* its groups, and where each begins */']
(pathlib.Path(__file__).parent.parent / 'src/scales.h').write_text('\n'.join(out) + '\n')
