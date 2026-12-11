"""Static asset validation. No Windows build or third-party dependency."""
import json, struct, xml.etree.ElementTree as ET
from pathlib import Path
root=Path(__file__).resolve().parents[1]
src=root/'src'
qrc=ET.parse(src/'resources.qrc').getroot()
groups={g.attrib['prefix']:g for g in qrc.findall('qresource')}
assert '/ui' in groups and '/themes/teal_gold' in groups
aliases={f.attrib['alias']:src/f.text for f in groups['/themes/teal_gold'].findall('file')}
assert len(aliases)==len(groups['/themes/teal_gold'].findall('file'))
for path in aliases.values(): assert path.is_file(),path
tokens=json.loads(aliases['tokens.json'].read_text(encoding='utf-8'))
a=tokens['atlas']
assert sorted(a['icons'].values())==list(range(len(a['icons'])))
png=aliases['icons/atlas.png'].read_bytes()
assert png[:8]==b'\x89PNG\r\n\x1a\n'
assert struct.unpack('>II',png[16:24])==(a['columns']*a['tile'],a['rows']*a['tile'])
for name in a['icons']:
    ET.parse(aliases['icons/'+name+'.svg'])
for name in ('branding/mark.png','backgrounds/castle.png','dashboard/townhall.png'):
    assert aliases[name].read_bytes()[:8]==b'\x89PNG\r\n\x1a\n'
assert 'TealGold' not in (src/'main.cpp').read_text(encoding='utf-8')
assert 'TealGold::stylesheet()' in (src/'MainWindow.cpp').read_text(encoding='utf-8')
print('PASS: staged resource files, icon atlas geometry, SVG source, active native shell')
