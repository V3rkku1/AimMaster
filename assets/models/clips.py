# Adds clips of the "Universal Animation Library" (Quaternius, CC0, same rig) to bot.glb:  python3 clips.py AnimationLibrary_Godot_Standard.glb
# Fingers, scales and tracks that never leave the rest pose stay out: the game takes those from the aiming clip.
import json, os, struct, sys
import numpy as np
WANT = ['Jog_Fwd_Loop', 'Sprint_Loop', 'Crouch_Idle_Loop', 'Crouch_Fwd_Loop', 'Jump_Loop']
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'bot.glb')


def load(f):
    d = open(f, 'rb').read()
    n = struct.unpack('<I', d[12:16])[0]
    return json.loads(d[20:20 + n]), bytearray(d[28 + n:])


def read(g, b, i):
    a = g['accessors'][i]
    v = g['bufferViews'][a['bufferView']]
    w = {'SCALAR': 1, 'VEC3': 3, 'VEC4': 4}[a['type']]
    return np.frombuffer(bytes(b), 'f4', a['count'] * w, v.get('byteOffset', 0) + a.get('byteOffset', 0)).reshape(a['count'], w)


src, sb = load(sys.argv[1])
dst, db = load(OUT)
at = {n.get('name'): i for i, n in enumerate(dst['nodes'])}
have = {a['name'] for a in dst['animations']}


def put(a, ty):
    db.extend(b'\0' * (-len(db) % 4))
    dst['bufferViews'].append({'buffer': 0, 'byteOffset': len(db), 'byteLength': a.nbytes})
    db.extend(a.astype('f4').tobytes())
    dst['accessors'].append({'bufferView': len(dst['bufferViews']) - 1, 'componentType': 5126, 'count': len(a), 'type': ty, 'min': a.min(0).tolist(), 'max': a.max(0).tolist()})
    return len(dst['accessors']) - 1


for a in src['animations']:
    if a['name'] not in WANT or a['name'] in have: continue
    ch, sm, times = [], [], {}
    for c in a['channels']:
        name, path, s = src['nodes'][c['target']['node']]['name'], c['target']['path'], a['samplers'][c['sampler']]
        if path == 'scale' or 'f_' in name or 'thumb' in name or name not in at: continue
        v = read(src, sb, s['output'])
        rest = np.array(dst['nodes'][at[name]].get(path, [0, 0, 0] if path == 'translation' else [0, 0, 0, 1]))
        if np.abs(v - rest).max() < 1e-4: continue
        if s['input'] not in times: times[s['input']] = put(read(src, sb, s['input']), 'SCALAR')
        sm.append({'input': times[s['input']], 'output': put(v, 'VEC3' if path == 'translation' else 'VEC4'), 'interpolation': 'LINEAR'})
        ch.append({'sampler': len(sm) - 1, 'target': {'node': at[name], 'path': path}})
    dst['animations'].append({'name': a['name'], 'channels': ch, 'samplers': sm})
    print(a['name'], len(ch), 'tracks')
db.extend(b'\0' * (-len(db) % 4))
dst['buffers'][0]['byteLength'] = len(db)
js = json.dumps(dst, separators=(',', ':')).encode()
js += b' ' * (-len(js) % 4)
with open(OUT, 'wb') as f: f.write(struct.pack('<III', 0x46546C67, 2, 28 + len(js) + len(db)) + struct.pack('<II', len(js), 0x4E4F534A) + js + struct.pack('<II', len(db), 0x004E4942) + db)
print(os.path.getsize(OUT) // 1024, 'KB')
