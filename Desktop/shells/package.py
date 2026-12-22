"""Build installable shell widgets using the repository's shared geography."""
from pathlib import Path
import json
import re
import shutil
import sys
from collections import defaultdict

here = Path(__file__).resolve().parent
shared = here.parents[1] / 'Shared' / 'Resources'
output = Path(sys.argv[1]).resolve()
output.mkdir(parents=True, exist_ok=True)


def key(name):
    return re.sub(r' (міська|сільська|селищна|територіальна)(?= )', '', name.replace('’', "'").replace('ʼ', "'"))


geo = json.loads((shared / 'geo.json').read_text())
districts = defaultdict(list)
for item in json.loads((shared / 'hromady.json').read_text()):
    districts[key(item['name'])].append(key(item['raion']))
places = defaultdict(list)
for name, areas in districts.items():
    if len(areas) == 1:
        places[areas[0]].append(name)
for group in ['oblasts', 'raions', 'cities']:
    for shape in geo[group]:
        shape.pop('hi', None)
        shape['id'] = key(shape['name'])
        shape['state'] = key(shape.get('oblast', ''))
        shape['places'] = places.get(shape['id'], [])
data = json.dumps(geo, ensure_ascii=False, separators=(',', ':'))
folder = output / 'org.advascript.uaalert'
shutil.copytree(here / 'plasma', folder, dirs_exist_ok=True)
ui = folder / 'contents' / 'ui'
shutil.copy(here / 'model.js', ui)
(ui / 'geo.js').write_text('.pragma library\nvar data = JSON.parse(\'' + data.replace("'", "\\'") + '\')\n')
shutil.make_archive(str(folder), 'zip', folder)
folder.with_suffix('.uaalert.zip').replace(output / 'UA-Alert.plasmoid')

for shell, entry in [('cinnamon','desklet.js'), ('gnome','extension.js')]:
    package = output / shell / 'ua-alert@advascript'
    shutil.copytree(here / shell, package, dirs_exist_ok=True)
    with (package / entry).open('a') as script:
        script.write('\nconst geoData = ' + data + '\n')
        for part in ['model.js', 'clutter.js']:
            script.write((here / part).read_text() + '\n')
    if shell == 'cinnamon':
        shutil.copy(shared.parents[1] / 'docs/icon.png', package)
    shutil.make_archive(str(output / ('UA-Alert-' + shell)), 'zip',
                        package.parent if shell == 'cinnamon' else package)
