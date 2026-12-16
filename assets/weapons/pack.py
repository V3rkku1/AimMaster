# Repack a Poly Haven 1k glTF (CC0) into one small GLB: chosen nodes, diffuse texture at 512 px.
# python3 pack.py <dir> <name> <out.glb> <node1,node2,...>
import json, struct, sys, subprocess
src, name, out, keep = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4].split(',')
g = json.load(open(f'{src}/{name}_1k.gltf'))
binb = bytearray(open(f'{src}/{name}.bin', 'rb').read())
while len(binb) % 4: binb.append(0)
diff = [i for i, im in enumerate(g['images']) if 'diff' in im['uri']][0]
jpg = subprocess.run(['convert', f"{src}/{g['images'][diff]['uri']}", '-resize', '512x512', '-quality', '85', 'jpg:-'], capture_output=True, check=True).stdout
g['bufferViews'].append({'buffer': 0, 'byteOffset': len(binb), 'byteLength': len(jpg)})
binb += jpg
while len(binb) % 4: binb.append(0)
g['images'] = [{'bufferView': len(g['bufferViews']) - 1, 'mimeType': 'image/jpeg'}]
tex = [t for t in g['textures'] if t['source'] == diff][0]
g['textures'] = [{'source': 0, **({'sampler': tex['sampler']} if 'sampler' in tex else {})}]
for m in g['materials']:
    pbr = m.get('pbrMetallicRoughness', {})
    m.clear(); m['pbrMetallicRoughness'] = {'baseColorTexture': {'index': 0}, 'metallicFactor': 0, 'roughnessFactor': 1}
g['buffers'] = [{'byteLength': len(binb)}]
g['nodes'] = [n for n in g['nodes'] if n['name'] in keep] # raylib loads every node, not only the scene's
g['scenes'][0]['nodes'] = list(range(len(g['nodes'])))
g.pop('extensionsUsed', None); g.pop('extensionsRequired', None)
js = json.dumps(g, separators=(',', ':')).encode()
while len(js) % 4: js += b' '
with open(out, 'wb') as f:
    f.write(struct.pack('<III', 0x46546C67, 2, 12 + 8 + len(js) + 8 + len(binb)))
    f.write(struct.pack('<II', len(js), 0x4E4F534A) + js)
    f.write(struct.pack('<II', len(binb), 0x004E4942) + binb)
