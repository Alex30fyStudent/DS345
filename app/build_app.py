#!/usr/bin/env python3
"""Packs the plugin files into one offline page: app/DS345-Mapper.html."""
import base64, json, pathlib, re

root = pathlib.Path(__file__).resolve().parent.parent
ready = root / 'ps3_ready/plugins/ds45pad'
header = (root / 'src/kernel/ds5k.h').read_text()
cfg_off = int(re.search(r'#define DS5G_CTX_OFF\s+(0x[0-9A-Fa-f]+)', header).group(1), 0)

touch = (root / 'src/kernel/ds5g.bin').read_bytes()
assert len(touch) == 0x2000 and not any(touch[cfg_off:]), 'rebuild src/kernel/ds5g.bin'
plugin = (root / 'plugin/ds45pad_vsh.sprx').read_bytes()
# git checkouts do not keep times; this only catches a forgotten rebuild here
newest = max(f.stat().st_mtime for f in (root / 'src/native.c', root / 'src/kernel/ds5k.h', root / 'plugin/main.c'))
if (root / 'plugin/ds45pad_vsh.sprx').stat().st_mtime < newest:
    print('warning: plugin sources are newer than ds45pad_vsh.sprx, run make -C plugin')
assert plugin[:4] == b'SCE\0', 'plugin/ds45pad_vsh.sprx is not signed'

b64 = lambda b: base64.b64encode(b).decode()
read = lambda *names: {n: b64((ready / n).read_bytes()) for n in names}
files = {
    'touch': b64(touch),
    'light': {n + '.bin': b64((root / f'src/kernel/{n}l.bin').read_bytes()) for n in ('ds5k', 'ds4k')},
    'base': {'ds45pad_vsh.sprx': b64(plugin), **read('ds5k.bin', 'ds5p.bin', 'ds4k.bin', 'ds4p.bin')},
}

html = (root / 'app/template.html').read_text(encoding='utf-8')
for mark, val in (('/*FILES*/{}', json.dumps(files)), ('/*CFG_OFF*/0', str(cfg_off))):
    assert html.count(mark) == 1
    html = html.replace(mark, val)
out = root / 'app/DS345-Mapper.html'
out.write_text(html, encoding='utf-8', newline='\n')
print(out, len(html), 'bytes')
