"""Run with python3 tests/history.py /path/to/录像测试.mp4 (the calibration clip)."""
from pathlib import Path
from tempfile import TemporaryDirectory
from subprocess import run
import sys

clip = Path(sys.argv[1]).resolve()
root = Path(__file__).resolve().parents[1]
with TemporaryDirectory() as tmp:
    cwd = Path(tmp)
    exe = cwd / 'history'
    run(['cc','-O2','-Wall','-Wextra',str(root/'tests/history.c'),'-o',exe],check=True)
    movie = cwd/'SF6_Spark_20261214_231211_042.mp4'
    hist = cwd/'SF6-history.dat'
    run(['ffmpeg','-v','error','-ss','80','-i',clip,'-t','1','-c','copy',movie],check=True)
    original=movie.read_bytes()
    for idx,scale in enumerate(['scale=320:180:force_original_aspect_ratio=decrease,pad=320:180:(ow-iw)/2:(oh-ih)/2',
                                'scale=1920:1080,format=bgra,scale=320:180']):
        frames=cwd/f'{idx}.gray'
        run(['ffmpeg','-v','error','-i',clip,'-vf',"setpts=PTS-STARTPTS,fps=60,select='not(mod(n,12))',"+scale+',format=gray',
             '-fps_mode','passthrough','-an','-f','rawvideo',frames],check=True)
        def step(mode):
            with frames.open('rb') as f:
                run([exe,mode,movie.name],cwd=cwd,stdin=f,check=True)
        step('absent')
        step('store')
        step('lookup')
        second=cwd/'SF6_Spark_20261214_231212_043.mp4'
        second.write_bytes(original)
        step('navigate')
        step('two')
        movie.unlink()
        step('absent')
        movie.write_bytes(original[:100])
        step('absent')
        movie.write_bytes(original)
        step('lookup')
        data=hist.read_bytes()
        assert len(data)==1104
        hist.write_bytes(data[:240])
        step('absent')
        step('store')
        step('lookup')
        hist.write_bytes(bytes(1104))
        step('absent')
        hist.unlink()
        print('OK: new process per operation, restart, skip, missing/truncated MP4, damaged history, layout',idx,flush=True)
