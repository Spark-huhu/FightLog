"""Exercise the recording graph and mux with synthetic input on any FFmpeg host."""
import json, subprocess as sp, tempfile, pathlib, re, shlex
source=(pathlib.Path(__file__).parents[1]/'src/main.c').read_text()
def args(index):
    parts=source.split('swprintf(cmd,4096,')[index].split('",\n' if index==1 else '",vid,')[0]+'"'
    return ''.join(json.loads(x) for x in re.findall(r'L("(?:[^"\\]|\\.)*")',parts))
with tempfile.TemporaryDirectory() as d:
    def run(cmd):
        return sp.check_output(cmd,cwd=d,timeout=45)
    cmd=args(1).replace('%ls','clip.video.mkv')
    cmd=re.sub('gfxcapture=.*?scale_aspect','testsrc2=size=1920x1080:rate=60:duration=4',cmd)
    cmd=cmd.replace('hwdownload,format=bgra,','')
    assert '-rc vbr -b:v 12M -maxrate:v 18M -bufsize:v 24M' in cmd and '-cq ' not in cmd
    cmd=cmd.replace('h264_nvenc -preset p4 -rc vbr','libx264 -preset veryfast').replace('-rc-lookahead 0 ','')
    preview=run(shlex.split(cmd))
    assert len(preview)==8*320*180,len(preview)
    run('ffmpeg -v error -f lavfi -i sine=frequency=440:duration=4 -ar 48000 -ac 2 -f s16le clip.pcm'.split())
    cmd=args(2).replace('%ls','clip.video.mkv',1).replace('%ls','clip.pcm',1).replace('%ls','out.mp4').replace('%.6f','0.125')
    run(shlex.split(cmd))
    v,a=json.loads(run('ffprobe -v error -show_streams -of json out.mp4'.split()))['streams']
    assert (v['width'],v['height'],v['r_frame_rate'],v['codec_name'],v['nb_frames'])==(1920,1080,'60/1','h264','240')
    assert (a['codec_name'],a['channels'],a['sample_rate'])==('aac',2,'48000')
    assert abs(float(a['duration'])-4)<0.05
    import array
    audio=array.array('h',run('ffmpeg -v error -i out.mp4 -f s16le -'.split()))
    assert max(audio)>100
    print('OK: 8 previews, 240 video frames, 1080p60 H.264, stereo AAC, durations',v['duration'],a['duration'])
