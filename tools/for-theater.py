#!/usr/bin/env python3
"""Makes a film or an episode fit Theater on the 3DS. Needs ffmpeg and ffprobe.

  python3 for-theater.py episode.mkv                     flat, about 6 MB a minute
  python3 for-theater.py --small *.mkv                   about 3.5 MB a minute
  python3 for-theater.py --3d side film.mkv              two eyes next to each other, each squeezed
  python3 for-theater.py --3d side-full film.mkv         two eyes next to each other, full width
  python3 for-theater.py --3d stack film.mkv             two eyes above each other, each squeezed
  python3 for-theater.py --3d stack-full film.mkv        two eyes above each other, full height

Each file lands next to the first one as NAME.avi, or NAME 3D.avi. Put them in sd:/Videos.
"""
import argparse, json, pathlib, subprocess

a = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
a.add_argument('files', nargs='+', type=pathlib.Path)
a.add_argument('--3d', dest='three', choices=['side', 'side-full', 'stack', 'stack-full'])
a.add_argument('--small', action='store_true')
a.add_argument('--crop', help='cut black bars first, as ffmpeg writes it, like 1920:800:0:140')
a.add_argument('--audio', default='0', help='which sound track, counting from 0')
o = a.parse_args()

for f in o.files:
    s = json.loads(subprocess.check_output(['ffprobe', '-v', 'error', '-select_streams', 'v:0', '-show_entries',
        'stream=width,height,sample_aspect_ratio,avg_frame_rate', '-of', 'json', str(f)]))['streams'][0]
    w, h = s['width'], s['height']
    if o.crop: w, h = map(int, o.crop.split(':')[:2])
    n, d = map(int, (s.get('sample_aspect_ratio') or '1:1').replace('N/A', '1:1').split(':'))
    wide = w * (n / d if n and d else 1) / h                # how wide one eye should look
    if o.three == 'side-full': wide /= 2
    if o.three == 'stack-full': wide *= 2
    W, H = (400, round(400 / wide / 8) * 8) if wide >= 400 / 240 else (round(240 * wide / 16) * 16, 240)
    fps = eval(s['avg_frame_rate'], {'__builtins__': {}}) if set(s['avg_frame_rate']) <= set('0123456789/') else 24
    chain = ['bwdif=deint=interlaced'] + ([f'crop={o.crop}'] if o.crop else [])
    rate_out = s['avg_frame_rate'] if 10 < fps <= 30.5 else '25' if abs(fps - 50) < .1 else '30'
    chain.append(f'fps={rate_out}')
    if o.three and o.three.startswith('side'):
        g = f'[0:v:0]{",".join(chain)},split[a][b];[a]crop=iw/2:ih:0:0,scale={W}:{H}[l];[b]crop=iw/2:ih:iw/2:0,scale={W}:{H}[r];[l][r]vstack,setsar=1[v]'
    elif o.three:
        g = f'[0:v:0]{",".join(chain)},split[a][b];[a]crop=iw:ih/2:0:0,scale={W}:{H}[l];[b]crop=iw:ih/2:0:ih/2,scale={W}:{H}[r];[l][r]vstack,setsar=1[v]'
    else:
        g = f'[0:v:0]{",".join(chain)},scale={W}:{H}:flags=lanczos,setsar=1[v]'
    rate = (600 if o.small else 1000) if o.three else (400 if o.small else 700)
    out = f.with_name(f.stem + (' 3D.avi' if o.three else '.avi'))
    if out == f: out = f.with_name(f.stem + ' (3DS).avi')
    print(f'{f.name}: {W} by {H}{" for each eye" if o.three else ""}, to {out.name}')
    subprocess.check_call(['ffmpeg', '-v', 'error', '-stats', '-y', '-i', str(f), '-filter_complex', g, '-map', '[v]',
        '-map', f'0:a:{o.audio}?', '-pix_fmt', 'yuv420p', '-c:v', 'mpeg4', '-vtag', 'XVID', '-bf', '0', '-g', '72', '-mbd', 'rd', '-trellis', '1',
        '-b:v', f'{rate}k', '-maxrate', f'{rate * 2}k', '-bufsize', f'{rate * 2}k',
        '-c:a', 'libmp3lame', '-ac', '2', '-ar', '44100', '-b:a', '64k' if o.small else '96k', str(out)])
