"""Package a clean local commit and a separately built Windows executable."""
from hashlib import sha256
from pathlib import Path
import os
import re
import subprocess
from zipfile import ZipFile, ZIP_DEFLATED

os.chdir(Path(__file__).resolve().parent)
def git(*args):
    return subprocess.check_output(['git', *args])

if git('status', '--porcelain'):
    raise SystemExit('Commit the pending changes before packaging.')
version = re.search(r'#define SF6_VERSION "(\d+\.\d+\.\d+(?:-preview)?)"',
                    Path('src/version.h').read_text()).group(1)
prefix = Path('release') / ('SF6Lite-v' + version)
exe = Path(str(prefix) + '.exe')
bundle, source, sums = [Path(str(prefix) + name) for name in
                         ('-Win64.zip', '-source.zip', '-SHA256.txt')]
if any(p.exists() for p in (bundle, source, sums)):
    raise SystemExit('Release already exists.')
data = exe.read_bytes()
if not data.startswith(b'MZ') or ('Lite v'+version+' ·').encode('utf-16le') not in data:
    raise SystemExit('Wrong executable version.')
if exe.name not in Path('LITE.md').read_text():
    raise SystemExit('Update LITE.md first.')
commit = git('rev-parse', 'HEAD').decode().strip()
git('archive', '--format=zip', '-o', str(source), commit)
with ZipFile(bundle, 'x', ZIP_DEFLATED) as z:
    z.write(exe, exe.name)
    z.write('LICENSE')
    z.write('LITE.en.md')
    z.writestr('使用说明.txt', Path('LITE.md').read_text().replace('\n','\r\n').encode('utf-8-sig'))
for path in (bundle, source):
    with ZipFile(path) as z:
        if z.testzip() or (path == bundle and z.read(exe.name) != data):
            raise SystemExit('Archive verification failed.')
with sums.open('x', encoding='ascii') as f:
    for path in (exe, bundle, source):
        print(sha256(path.read_bytes()).hexdigest(), '  ', path.name, sep='', file=f)
print(prefix, commit)
