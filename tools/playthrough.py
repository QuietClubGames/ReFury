"""Silent arcade playthroughs (no window, no sound): one fighter per run, to see every ending.

    END=42000 python tools/playthrough.py 0,1,2,...,11

Coins up, starts, skips How to play, moves the select cursor (0-5 top row from Terry, 6-11 the bottom row with
the Li Xiangfei unlock on), picks, then mashes attacks. FATFURWA_POKE keeps player 1's health full
(0x8009D468 / 0x8009D572) and the CPU's at 1 (0x8009F8DC / 0x8009F9E6, the same layout 0x2474 further on), so
any hit wins. Pictures every 120 frames into D:/tmp/play/kNN. Changes the game: for tests only.
"""
import subprocess, os, sys, random
from concurrent.futures import ThreadPoolExecutor
recomp = r'D:\Fatal Fury Wild Ambition\recomp'
END = int(os.environ.get('END', '60000'))
def script(k):
    s = ['3100=p1coin', '3106=', '3500=p1start', '3506=', '3600=p1b1', '3605=']
    t = 3900
    moves = ['p1right'] * k if k < 6 else ['p1down'] + ['p1right'] * (k - 6)
    for m in moves: s += ['%d=%s' % (t, m), '%d=' % (t + 4)]; t += 30
    s += ['4400=p1b1', '4405=']
    r = random.Random(k); f = 4500
    acts = ['p1b1', 'p1b3', 'p1right,p1b1', 'p1left,p1b3', 'p1b2', 'p1right,p1b3', 'p1b1']
    while f < END - 10:
        s.append('%d=%s' % (f, r.choice(acts))); s.append('%d=' % (f + 3)); f += 8
    return ';'.join(s)
def run(k):
    d = os.path.join(r'D:\tmp\play', 'k%02d' % k); os.makedirs(d, exist_ok=True)
    for x in os.listdir(d): os.remove(os.path.join(d, x))
    env = dict(os.environ)
    env['FATFURWA_POKE'] = ('4450-%d:8009D468=0170;4450-%d:8009D572=0170;4450-%d:8009F8DC=0001;4450-%d:8009F9E6=0001'
                            % (END, END, END, END))
    sp = os.path.join(d, 'script.txt'); open(sp, 'w').write(script(k))
    cmd = [os.path.join(recomp, 'fatfurwa.exe'), '--headless', '--no-sound', '--no-nvram', '--bios', 'bios_us.bin',
           '--set', 'unlock_xiangfei=1', '--frames', str(END), '--dump-dir', d, '--dump-every', '120',
           '--input-script', '@' + sp]
    r = subprocess.run(cmd, cwd=recomp, stdout=subprocess.DEVNULL, stderr=open(os.path.join(d, 'log.txt'), 'w'), env=env, timeout=3600)
    return k, r.returncode
ks = [int(x) for x in sys.argv[1].split(',')]
with ThreadPoolExecutor(len(ks)) as ex:
    for k, rc in ex.map(run, ks): print('fighter slot', k, 'exit', rc, flush=True)
