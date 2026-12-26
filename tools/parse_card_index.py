import struct, sys, json, datetime, collections

def read_varint(b, i):
    v = 0; s = 0
    while True:
        x = b[i]; i += 1
        v |= (x & 0x7f) << s
        if not x & 0x80: return v, i
        s += 7

def parse(b):
    """generic protobuf wire parse -> list of (field, wire, value)"""
    out = []; i = 0
    while i < len(b):
        try:
            k, i = read_varint(b, i)
        except IndexError:
            break
        f, w = k >> 3, k & 7
        if w == 0:
            v, i = read_varint(b, i); out.append((f, w, v))
        elif w == 2:
            n, i = read_varint(b, i)
            if i + n > len(b): break
            out.append((f, w, b[i:i+n])); i += n
        elif w == 5:
            out.append((f, w, struct.unpack('<I', b[i:i+4])[0])); i += 4
        elif w == 1:
            out.append((f, w, struct.unpack('<Q', b[i:i+8])[0])); i += 8
        else:
            break
    return out

def s(x):
    try: return x.decode('utf-8')
    except Exception: return repr(x)

data = open('/Volumes/Untitled/DCIM/fileinfo_list.list','rb').read()
entries = parse(data)
print('top-level fields:', collections.Counter(f for f,_,_ in entries))

recs = []
for f, w, v in entries:
    if f != 1 or w != 2: continue
    sub = parse(v)
    path = next((s(x) for ff,ww,x in sub if ff==1 and ww==2), None)
    meta_b = next((x for ff,ww,x in sub if ff==2 and ww==2), None)
    if meta_b is None: continue
    meta = parse(meta_b)
    d = {'path': path}
    for ff, ww, x in meta:
        if ff == 2 and ww == 2: d['model'] = s(x)
        elif ff == 3 and ww == 2: d['fw'] = s(x)
        elif ff == 7 and ww == 0: d['creation_time'] = x
        elif ff == 10 and ww == 0: d['total_time'] = x
        elif ff == 24 and ww == 0: d['first_frame_ts'] = x
        elif ff == 26 and ww == 2:
            g = parse(x)
            gi = {}
            for gf, gw, gx in g:
                if gf == 1: gi['type'] = gx
                elif gf == 2: gi['index'] = gx
                elif gf == 3: gi['identify'] = s(gx)
                elif gf == 4: gi['total'] = gx
            d['group'] = gi
        elif ff == 94 and ww == 0: d['b_continue_record'] = x
        elif ff == 98 and ww == 2:
            d.setdefault('continue_info', []).append(parse(x))
    recs.append(d)

print('entries:', len(recs))
print('models:', collections.Counter(r.get('model') for r in recs))
print('total_time distribution:', collections.Counter(r.get('total_time') for r in recs))
print('group type distribution:', collections.Counter(r.get('group',{}).get('type') for r in recs))
print('entries with group info:', sum(1 for r in recs if 'group' in r))
print('b_continue_record:', collections.Counter(r.get('b_continue_record') for r in recs))
print('entries with continue_info:', sum(1 for r in recs if 'continue_info' in r))

print('\n--- first 3 entries ---')
for r in recs[:3]:
    print(json.dumps(r, ensure_ascii=False, default=str)[:600])

# group by identify
groups = collections.defaultdict(list)
for r in recs:
    g = r.get('group')
    if g and g.get('identify'):
        groups[g['identify']].append(r)
print('\ndistinct identify groups:', len(groups))
sizes = collections.Counter(len(v) for v in groups.values())
print('group size distribution:', dict(sorted(sizes.items())))
# show a multi-segment group
for k, v in groups.items():
    if len(v) >= 3:
        print('\nexample group identify:', k)
        for r in sorted(v, key=lambda r: r['group'].get('index', 0))[:6]:
            print(' ', r['path'], 'index=', r['group'].get('index'), 'total=', r['group'].get('total'), 'dur=', r.get('total_time'))
        break
# check total field vs actual count
mismatch = [(k, len(v), v[0]['group'].get('total')) for k, v in groups.items() if v[0]['group'].get('total') not in (0, len(v))]
print('groups where total != count (and total != 0):', len(mismatch), mismatch[:5])

json.dump(recs, open('/tmp/card_index.json','w'), ensure_ascii=False, default=str)
print('\nsaved /tmp/card_index.json')