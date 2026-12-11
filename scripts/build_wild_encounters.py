#!/usr/bin/env python3
"""Builds the wild encounter archives from data/WildEncounters.json (the encounter overhaul, WILD_ENCOUNTER_LISTS in
include/config.h).

    build_wild_encounters.py encounters <json> <out a037 narc>
    build_wild_encounters.py headbutt <json> <in headbutt narc (from data/Headbutt.c)> <out headbutt narc>
    build_wild_encounters.py check <json>

a/0/3/7 (encounters): members 0..N-1 are the game's own 0xC4-byte tables, one per encounter table id
(include/constants/encounter_tables.h); the game, the Pokégear radio, phone swarm calls and the Bug Contest read them.
Their 12/5/2-slot lists are made from the full lists (the most common Pokémon), so they only matter for those
readers and as a fallback. Members N + id hold the full lists ("WX" format below), read by src/field/encounter_check.c.

a/2/5/2 (headbutt): data/Headbutt.c keeps the tree positions; its slot lists are replaced here from the JSON
(fallback only), and members 540 + map hold the full lists ("WH" format).

JSON (data/WildEncounters.json, edited with the HG Pokemon Editor):
  {"format": 1,
   "tables": [{"name": "ENCDATA_R29_ROUTE_29",
               "rates": {"walk": 20, "surf": 0, "rockSmash": 0, "oldRod": 0, "goodRod": 0, "superRod": 0},
               "walk": {"allDay": false, "morning": [slot...], "day": [slot...], "night": [slot...]},
                        (allDay true: only "day")
               "surf": [slot...], "rockSmash": [...], "oldRod": [...], "goodRod": [...], "superRod": [...],
               "landSwarm": {"species", "min", "max"}, "surfSwarm": {...},
               "fishSwarm": {"species", "oldRod": [min, max], "goodRod": [..], "superRod": [..]},
               "nightFish": {"species", "goodRod": [min, max], "superRod": [min, max]},
               "hoennSound": [{"species", "min", "max"} x2], "sinnohSound": [x2]}],
   "headbutt": [{"map": 9, "title": "Route 1", "trees": [slot...], "special": [slot...]}]}
  slot = {"species": "SPECIES_PIDGEY" or "MON_WITH_FORM(SPECIES_RATTATA, 1)", "min": 2, "max": 4, "rate": 12.5}
  A list has 0-32 slots; rates are percent in 0.1 steps and a non-empty list adds up to exactly 100.
  Swarms, radio and night fishing take the game's own shares when active (src/field/encounter_check.c).
"""
import json
import os
import re
import struct
import subprocess
import sys
import tempfile

MAX_SLOTS = 32
LISTS = ('surf', 'rockSmash', 'oldRod', 'goodRod', 'superRod')
TIMES = ('morning', 'day', 'night')
RATE_KEYS = ('walk', 'surf', 'rockSmash', 'oldRod', 'goodRod', 'superRod')
VANILLA_LAND = [20, 20, 10, 10, 10, 10, 5, 5, 4, 4, 1, 1]
VANILLA_SURF = [60, 30, 5, 4, 1]
VANILLA_FISH = [40, 30, 15, 10, 5]
VANILLA_ROCK = [80, 20]
VANILLA_HEADBUTT = [50, 15, 15, 10, 5, 5]
EXT_MAGIC = 0x5857      # "WX"
HB_MAGIC = 0x4857       # "WH"
HEADBUTT_EXT_FIRST = 540
SPECIES_RE = re.compile(r'^(SPECIES_\w+|MON_WITH_FORM\(\s*SPECIES_\w+\s*,\s*\d+\s*\))$')


# ---------- reading and checking ----------

def permille(rate):
    v = round(rate * 10)
    return v if abs(rate * 10 - v) < 1e-6 else None


def table_lists(t):
    """(label, slots) of every list in a table."""
    w = t['walk']
    out = [('walking (all day)', w.get('day', []))] if w.get('allDay') else [('walking ' + k, w.get(k, [])) for k in TIMES]
    return out + [(k, t.get(k, [])) for k in LISTS]


def validate_slots(where, slots, problems):
    if not isinstance(slots, list):
        problems.append('%s: not a list' % where)
        return
    if len(slots) > MAX_SLOTS:
        problems.append('%s: %d slots (at most %d)' % (where, len(slots), MAX_SLOTS))
    total = 0
    for i, s in enumerate(slots):
        w = '%s slot %d' % (where, i + 1)
        if not SPECIES_RE.match(str(s.get('species', ''))) or s['species'] == 'SPECIES_NONE':
            problems.append('%s: species %r' % (w, s.get('species')))
        for k in ('min', 'max'):
            if not isinstance(s.get(k), int) or not 1 <= s[k] <= 100:
                problems.append('%s: %s level %r is not 1-100' % (w, k, s.get(k)))
        if isinstance(s.get('min'), int) and isinstance(s.get('max'), int) and s['min'] > s['max']:
            problems.append('%s: min level above max level' % w)
        pm = permille(s.get('rate', 0)) if isinstance(s.get('rate'), (int, float)) else None
        if pm is None or pm <= 0:
            problems.append('%s: rate %r must be above 0 in 0.1 steps' % (w, s.get('rate')))
        else:
            total += pm
    if slots and total != 1000:
        problems.append('%s: rates add up to %s%%, not 100%%' % (where, total / 10))


def validate_one(where, o, problems, levels=('min', 'max')):
    sp = o.get('species')
    if not SPECIES_RE.match(str(sp)):
        problems.append('%s: species %r' % (where, sp))
        return
    if sp == 'SPECIES_NONE':
        return
    for k in levels:
        v = o.get(k)
        vals = v if isinstance(v, list) else [v]
        if not all(isinstance(x, int) and 1 <= x <= 100 for x in vals) or (isinstance(v, list) and (len(v) != 2 or v[0] > v[1])):
            problems.append('%s: %s levels %r' % (where, k, v))
    if levels == ('min', 'max') and isinstance(o.get('min'), int) and isinstance(o.get('max'), int) and o['min'] > o['max']:
        problems.append('%s: min level above max level' % where)


def validate(data):
    problems = []
    if data.get('format') != 1:
        problems.append('format must be 1')
    names = set()
    for t in data.get('tables', []):
        n = t.get('name', '?')
        if n in names:
            problems.append('%s: listed twice' % n)
        names.add(n)
        rates = t.get('rates', {})
        for k in RATE_KEYS:
            if not isinstance(rates.get(k), int) or not 0 <= rates[k] <= 100:
                problems.append('%s: encounter rate %s %r is not 0-100' % (n, k, rates.get(k)))
        w = t.get('walk', {})
        if w.get('allDay'):
            if 'morning' in w or 'night' in w:
                problems.append('%s: walking is all day but has morning/night lists' % n)
        elif not all(k in w for k in TIMES):
            problems.append('%s: walking needs morning, day and night lists (or allDay)' % n)
        for label, slots in table_lists(t):
            validate_slots('%s: %s' % (n, label), slots, problems)
        for label, key in (('walking', 'walk'),) + tuple((k, k) for k in LISTS):
            lists = [s for lab, s in table_lists(t) if lab.startswith(label)]
            if rates.get(key) and not any(lists):
                problems.append('%s: %s has an encounter rate but no Pokémon' % (n, label))
        validate_one('%s: landSwarm' % n, t.get('landSwarm', {}), problems)
        validate_one('%s: surfSwarm' % n, t.get('surfSwarm', {}), problems)
        validate_one('%s: fishSwarm' % n, t.get('fishSwarm', {}), problems, ('oldRod', 'goodRod', 'superRod'))
        validate_one('%s: nightFish' % n, t.get('nightFish', {}), problems, ('goodRod', 'superRod'))
        for key in ('hoennSound', 'sinnohSound'):
            v = t.get(key)
            if not isinstance(v, list) or len(v) != 2:
                problems.append('%s: %s needs 2 entries' % (n, key))
            else:
                for i, o in enumerate(v):
                    validate_one('%s: %s %d' % (n, key, i + 1), o, problems)
    maps = set()
    for m in data.get('headbutt', []):
        where = 'Headbutt map %s (%s)' % (m.get('map'), m.get('title'))
        if not isinstance(m.get('map'), int) or not 0 <= m['map'] < HEADBUTT_EXT_FIRST or m['map'] in maps:
            problems.append(where + ': bad or repeated map number')
        maps.add(m.get('map'))
        validate_slots(where + ': trees', m.get('trees', []), problems)
        validate_slots(where + ': special trees', m.get('special', []), problems)
    return problems


def dumps(data):
    """JSON with one slot per line (small diffs when one slot changes)."""
    def fmt(v, ind):
        flat = json.dumps(v, ensure_ascii=False)
        if not isinstance(v, (dict, list)) or len(flat) <= 96 and not (isinstance(v, list) and v and isinstance(v[0], dict) and len(v) > 2):
            return flat
        pad = '  ' * (ind + 1)
        if isinstance(v, dict):
            items = ['%s%s: %s' % (pad, json.dumps(k), fmt(x, ind + 1)) for k, x in v.items()]
            return '{\n' + ',\n'.join(items) + '\n' + '  ' * ind + '}'
        return '[\n' + ',\n'.join(pad + fmt(x, ind + 1) for x in v) + '\n' + '  ' * ind + ']'
    return fmt(data, 0) + '\n'


def load(path):
    with open(path, encoding='utf-8') as f:
        data = json.load(f)
    problems = validate(data)
    if problems:
        sys.exit('%s:\n  ' % path + '\n  '.join(problems[:50]) + ('\n  ... %d more' % (len(problems) - 50) if len(problems) > 50 else ''))
    return data


# ---------- constants ----------

def resolve_species(names):
    """Species strings -> numbers, through the C preprocessor (species.h has expressions)."""
    names = sorted(set(names))
    cc = os.environ.get('CPP_CMD', 'arm-none-eabi-gcc -E -P -x c')
    with tempfile.NamedTemporaryFile('w', suffix='.c', delete=False) as f:
        f.write('#include "constants/species.h"\n')
        for n in names:
            f.write('@@ %s\n' % n)
        path = f.name
    try:
        out = subprocess.run(cc.split() + ['-Iinclude', path], capture_output=True, text=True, check=True).stdout
    finally:
        os.unlink(path)
    vals = [line[3:] for line in out.splitlines() if line.startswith('@@ ')]
    if len(vals) != len(names):
        sys.exit('build_wild_encounters.py: preprocessing species gave %d values for %d names' % (len(vals), len(names)))
    res = {}
    for n, v in zip(names, vals):
        if not re.fullmatch(r'[\d\s()+\-*<>|x&]+', v):
            sys.exit('build_wild_encounters.py: unknown species %s (%s)' % (n, v))
        res[n] = eval(v) & 0xFFFF
    return res


def encounter_ids():
    text = open('include/constants/encounter_tables.h', encoding='utf-8').read()
    return {k: int(v) for k, v in re.findall(r'^\s*(ENCDATA_\w+)\s*=\s*(\d+)', text, re.M)}


def all_species(data):
    for t in data['tables']:
        for _, slots in table_lists(t):
            for s in slots:
                yield s['species']
        for key in ('landSwarm', 'surfSwarm', 'fishSwarm', 'nightFish'):
            yield t[key]['species']
        for key in ('hoennSound', 'sinnohSound'):
            for o in t[key]:
                yield o['species']
    for m in data['headbutt']:
        for s in m['trees'] + m['special']:
            yield s['species']
    yield 'SPECIES_NONE'


# ---------- the game's own fixed-slot copies ----------

def fill(slots, odds):
    """Fixed slots with the given odds from a free list: each slot takes the Pokémon with most share left."""
    left = [[permille(s['rate']), s] for s in slots]
    out = []
    for o in odds:
        if not left:
            out.append(None)
            continue
        best = max(left, key=lambda x: x[0])
        out.append(best[1])
        best[0] -= o * 10
    return out


def vanilla_table(t, sp):
    w = t['walk']
    lists = {k: w['day'] if w.get('allDay') else w[k] for k in TIMES}
    land = {k: fill(lists[k], VANILLA_LAND) for k in TIMES}
    levels = [s['max'] if s else 0 for s in land['day']]
    r = t['rates']
    b = struct.pack('<6B2x', r['walk'], r['surf'], r['rockSmash'], r['oldRod'], r['goodRod'], r['superRod'])
    b += bytes(levels)
    for k in TIMES:
        b += struct.pack('<12H', *[sp[s['species']] if s else 0 for s in land[k]])
    for key in ('hoennSound', 'sinnohSound'):
        b += struct.pack('<2H', *[sp[o['species']] for o in t[key]])
    for key, odds in (('surf', VANILLA_SURF), ('rockSmash', VANILLA_ROCK), ('oldRod', VANILLA_FISH),
                      ('goodRod', VANILLA_FISH), ('superRod', VANILLA_FISH)):
        for s in fill(t[key], odds):
            b += struct.pack('<BBH', s['min'], s['max'], sp[s['species']]) if s else bytes(4)
    for key in ('landSwarm', 'surfSwarm', 'nightFish', 'fishSwarm'):
        b += struct.pack('<H', sp[t[key]['species']])
    assert len(b) == 0xC4, len(b)
    return b


def ext_slots(slots, sp):
    return b''.join(struct.pack('<HBBH', sp[s['species']], s['min'], s['max'], permille(s['rate'])) for s in slots)


def one(o, sp):
    return struct.pack('<HBB', sp[o['species']], o.get('min', 0), o.get('max', 0))


def ext_table(t, sp):
    """WX: u16 magic, u8 version 1, u8 flags (bit 0 all day), u8 counts[8] (walk morning/day/night, surf, rock
    smash, old/good/super rod), 40 bytes of swarm/radio/night-fishing Pokémon, then the slots (u16 species, u8 min,
    u8 max, u16 rate in 0.1 %)."""
    w = t['walk']
    walk = [[], w['day'], []] if w.get('allDay') else [w[k] for k in TIMES]
    lists = walk + [t[k] for k in LISTS]
    b = struct.pack('<HBB', EXT_MAGIC, 1, 1 if w.get('allDay') else 0) + bytes(len(x) for x in lists)
    b += one(t['landSwarm'], sp) + one(t['surfSwarm'], sp)
    b += b''.join(one(o, sp) for o in t['hoennSound']) + b''.join(one(o, sp) for o in t['sinnohSound'])
    fs, nf = t['fishSwarm'], t['nightFish']
    z = [0, 0]
    b += struct.pack('<H6B', sp[fs['species']], *(fs.get('oldRod') or z), *(fs.get('goodRod') or z), *(fs.get('superRod') or z))
    b += struct.pack('<H4B2x', sp[nf['species']], *(nf.get('goodRod') or z), *(nf.get('superRod') or z))
    assert len(b) == 0x34, len(b)
    for x in lists:
        b += ext_slots(x, sp)
    return b


def build_encounters(data, out_path):
    import ndspy.narc
    ids = encounter_ids()
    sp = resolve_species(all_species(data))
    count = max(ids[t['name']] for t in data['tables']) + 1
    vanilla, ext = [None] * count, [b''] * count
    for t in data['tables']:
        if t['name'] not in ids:
            sys.exit('build_wild_encounters.py: unknown table %s' % t['name'])
        vanilla[ids[t['name']]] = vanilla_table(t, sp)
        ext[ids[t['name']]] = ext_table(t, sp)
    for i in range(count):
        if vanilla[i] is None:
            sys.exit('build_wild_encounters.py: encounter table %d is missing' % i)
    check_first('WILD_EXT_FIRST_MEMBER', count)
    narc = ndspy.narc.NARC.fromFilesAndNames(vanilla + ext)
    with open(out_path, 'wb') as f:
        f.write(narc.save())


def check_first(name, value):
    """The member numbers src/field/encounter_check.c reads must match."""
    text = open('include/wild_encounters.h', encoding='utf-8').read()
    m = re.search(r'#define %s (\d+)' % name, text)
    if not m or int(m.group(1)) != value:
        sys.exit('build_wild_encounters.py: include/wild_encounters.h %s must be %d' % (name, value))


def build_headbutt(data, in_path, out_path):
    import ndspy.narc
    with open(in_path, 'rb') as f:
        narc = ndspy.narc.NARC(f.read())
    files = list(narc.files)
    if len(files) != HEADBUTT_EXT_FIRST:
        sys.exit('build_wild_encounters.py: headbutt archive has %d members, expected %d' % (len(files), HEADBUTT_EXT_FIRST))
    check_first('HEADBUTT_EXT_FIRST_MEMBER', HEADBUTT_EXT_FIRST)
    sp = resolve_species(all_species(data))
    ext = [struct.pack('<HBBBB2x', HB_MAGIC, 1, 0, 0, 0)] * HEADBUTT_EXT_FIRST   # no lists: no Pokémon in its trees
    for m in data['headbutt']:
        mem = bytearray(files[m['map']])
        if len(mem) < 4 + 18 * 4:
            sys.exit('build_wild_encounters.py: Headbutt.c member %d (%s) has no slot lists' % (m['map'], m['title']))
        trees = fill(m['trees'], VANILLA_HEADBUTT + VANILLA_HEADBUTT)
        special = fill(m['special'], VANILLA_HEADBUTT)
        for i, s in enumerate(trees + special):
            struct.pack_into('<HBB', mem, 4 + 4 * i, *((sp[s['species']], s['min'], s['max']) if s else (0, 0, 0)))
        files[m['map']] = bytes(mem)
        ext[m['map']] = struct.pack('<HBBBB2x', HB_MAGIC, 1, 0, len(m['trees']), len(m['special'])) + \
            ext_slots(m['trees'], sp) + ext_slots(m['special'], sp)
    out = ndspy.narc.NARC.fromFilesAndNames(files + ext)
    with open(out_path, 'wb') as f:
        f.write(out.save())


def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else ''
    if cmd == 'check' and len(sys.argv) == 3:
        load(sys.argv[2])
        print('ok')
    elif cmd == 'encounters' and len(sys.argv) == 4:
        build_encounters(load(sys.argv[2]), sys.argv[3])
    elif cmd == 'headbutt' and len(sys.argv) == 5:
        build_headbutt(load(sys.argv[2]), sys.argv[3], sys.argv[4])
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
