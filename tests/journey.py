"""Exercise the keyboard route with the original private 960x544 clip."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
import sys

clip = Path(sys.argv[1]).resolve()
root = Path(__file__).resolve().parents[1]
with TemporaryDirectory() as tmp:
    exe = Path(tmp) / 'journey'
    run(['cc', '-Wall', '-Werror', '-O2', str(root / 'tests/journey.c'), '-o', exe], check=True)
    # Test resampling separately from the template extraction path. Use
    # the same BGRA -> gray conversion as the Windows preview.
    layouts = ['null', 'scale=1920:1080,format=bgra']
    layouts += [f'crop=960:540,scale={w}:{h},format=bgra,scale=1920:1080,format=bgra'
                for w, h in [(1280, 720), (1920, 1080), (2560, 1440)]]
    for layout in layouts:
        print(layout, flush=True)
        frames = Path(tmp) / 'frames.gray'
        run(['ffmpeg', '-v', 'error', '-y', '-i', str(clip), '-vf',
             f'fps=5,{layout},scale=320:180,format=gray', '-an', '-f', 'rawvideo', frames], check=True)
        with frames.open('rb') as data:
            run([exe], cwd=tmp, stdin=data, check=True)
