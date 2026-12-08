#!/usr/bin/env python3
"""Real X11 start/resume/focus regression on an isolated virtual desktop."""
import argparse
import gzip
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]


def fixture(path):
    # Entirely synthetic flat terrain; no external geographic data or downloads.
    n = 2048
    with gzip.open(path, 'wb') as out:
        out.write(struct.pack('<8sI7dI', b'DCMAP005', n, 2., 0., 4096., 0., 0., 2048., 2048., 0))
        out.write(bytes(n * n * 2))
        out.write(struct.pack('<H', 0x6b4d) * (n * n))
        out.write(bytes(n * n))
        out.write(struct.pack('<I', 0))


def stop(process):
    if process.poll() is None:
        process.terminate()
    try:
        process.wait(timeout=5)
    except subprocess.TimeoutExpired:
        process.kill()
        process.wait(timeout=5)


def run(binary):
    for tool in ('Xvfb', 'openbox', 'xdotool', 'xrandr', 'xprop'):
        if not shutil.which(tool):
            raise SystemExit('Missing X11 test dependency: ' + tool)
    with tempfile.TemporaryDirectory(prefix='frankenforce-focus-') as name:
        folder = Path(name)
        terrain = folder / 'synthetic.dcm.gz'
        fixture(terrain)
        with (folder / 'desktop.log').open('w') as log:
            xserver = subprocess.Popen(['Xvfb', '-displayfd', '1', '-screen', '0', '1024x768x24', '-nolisten', 'tcp', '-ac'], stdout=subprocess.PIPE, stderr=log, text=True)
            manager = None
            try:
                display = xserver.stdout.readline().strip()
                assert display.isdigit(), 'Xvfb did not start'
                env = dict(os.environ, SDL_AUDIODRIVER='dummy', FRANKENFORCE_MIDI_DEVICE='none', DISPLAY=':' + display, SDL_VIDEODRIVER='x11',
                           FRANKENFORCE_CONFIG=str(folder / 'settings.cfg'))
                manager = subprocess.Popen(['openbox', '--sm-disable'], env=env, stdout=log, stderr=log)
                time.sleep(.4)

                def xdo(*args):
                    return subprocess.run(['xdotool', *map(str, args)], env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, timeout=5)

                def window(process, logfile):
                    deadline = time.monotonic() + 5
                    while time.monotonic() < deadline:
                        assert process.poll() is None, ('Game stopped before showing a window', process.returncode, logfile.read_text())
                        result = xdo('search', '--onlyvisible', '--name', '^Frankenforce$')
                        if result.returncode == 0:
                            wid = result.stdout.splitlines()[0]
                            assert xdo('windowactivate', '--sync', wid).returncode == 0
                            return wid
                        time.sleep(.025)
                    raise AssertionError('No game window')

                for case in ('menus', 'focus_loss', 'resume', 'fullscreen'):
                    report = folder / (case + '.json')
                    with (folder / (case + '.log')).open('w') as output:
                        args = ['--menu'] if case == 'menus' else ['--quickstart']
                        process = subprocess.Popen([str(binary), *args, '--map', str(terrain), '--profile', 'low', '--seconds', '3', '--report', str(report)], cwd=ROOT, env=env, stdout=output, stderr=subprocess.STDOUT)
                        try:
                            wid = window(process, folder / (case + '.log'))
                            if case == 'fullscreen':
                                def query(*args):
                                    return subprocess.check_output(args,env=env,text=True,timeout=5)
                                layout=query('xrandr','--query')
                                original=xdo('getwindowgeometry','--shell',wid).stdout
                                for repeat in range(3):
                                    assert xdo('key','--clearmodifiers','F11').returncode==0
                                    time.sleep(.12)
                                    assert '_NET_WM_STATE_FULLSCREEN' in query('xprop','-id',wid,'_NET_WM_STATE')
                                    assert layout==query('xrandr','--query'),'Fullscreen changed display configuration'
                                    assert xdo('key','--clearmodifiers','F11').returncode==0
                                    time.sleep(.12)
                                    assert '_NET_WM_STATE_FULLSCREEN' not in query('xprop','-id',wid,'_NET_WM_STATE')
                                    assert layout==query('xrandr','--query'),'Leaving fullscreen changed display configuration'
                                assert original==xdo('getwindowgeometry','--shell',wid).stdout,'Window placement was not restored'
                            elif case == 'menus':
                                assert xdo('key', '--clearmodifiers', '--delay', '60', 'Return', 'Up', 'Up', 'Return', 'Down', 'Down', 'Down', 'Down', 'Return').returncode == 0
                                time.sleep(.15)
                            else:
                                assert xdo('windowminimize', wid).returncode == 0
                                time.sleep(.2)
                                assert xdo('windowmap', wid).returncode == 0
                                assert xdo('windowactivate', '--sync', wid).returncode == 0
                                time.sleep(.15)
                                if case == 'resume':
                                    assert xdo('key', '--clearmodifiers', 'Escape').returncode == 0
                                    time.sleep(.15)
                            if case != 'focus_loss':
                                assert xdo('keydown', 'w').returncode == 0
                                time.sleep(.35)
                                assert xdo('keyup', 'w').returncode == 0
                            assert process.wait(timeout=8) == 0
                        finally:
                            stop(process)
                    data = json.loads(report.read_text())
                    assert data['session_active'] and data['tick'] > 30, (case, data)
                    if case == 'focus_loss':
                        assert data['menu_page'] == 6 and not data['mouse_captured'], (case, data)
                    else:
                        assert data['menu_page'] == 0 and data['mouse_captured'] and data['distance'] > .7, (case, data)
                    print('X11 FOCUS PASS:', case, flush=True)
            finally:
                if manager is not None:
                    stop(manager)
                stop(xserver)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', type=Path, default=ROOT / 'frankenforce')
    run(parser.parse_args().binary.resolve())
