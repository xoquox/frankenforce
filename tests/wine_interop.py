#!/usr/bin/env python3
"""Exercise native POSIX <-> Win32/Winsock UDP using Wine and a local real map."""
import argparse
import json
import os
from pathlib import Path
import shutil
import socket
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]


def wine_path(path):
    return 'Z:' + str(Path(path).resolve()).replace('/', '\\')


def run(windows_exe):
    with tempfile.TemporaryDirectory(prefix='frankenforce-interop-') as name:
        temp = Path(name)
        executable = temp / 'frankenforce.exe'
        shutil.copy2(windows_exe, executable)
        shutil.copy2(windows_exe.parent / 'SDL.dll', temp / 'SDL.dll')
        env = dict(os.environ, WINEDEBUG='-all', WINEDLLOVERRIDES='mscoree,mshtml=',
                   FRANKENFORCE_CONFIG=wine_path(temp / 'settings.cfg'))
        for windows_server in (True, False):
            server_report, client_report = temp / 'server.json', temp / 'client.json'
            for path in (server_report, client_report, temp / 'stdout.txt'):
                path.unlink(missing_ok=True)
            with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
                probe.bind(('127.0.0.1', 0))
                port = str(probe.getsockname()[1])

            def command(windows, args, report):
                common = ['--map', wine_path(ROOT / 'data/stettfeld.dcm.gz') if windows else str(ROOT / 'data/stettfeld.dcm.gz'),
                          '--report', wine_path(report) if windows else str(report)]
                return (['wine', str(executable)] if windows else [str(ROOT / 'frankenforce')]) + args + common

            with (temp / 'host.log').open('w') as log:
                host = subprocess.Popen(command(windows_server, ['--server', '--mission', '2', '--seconds', '5', '--port', port], server_report), cwd=ROOT, env=env, stdout=log, stderr=subprocess.STDOUT)
                try:
                    ready_log = temp / ('stdout.txt' if windows_server else 'host.log')
                    deadline = time.monotonic() + 15
                    while not ready_log.exists() or 'SERVER READY' not in ready_log.read_text(errors='replace'):
                        assert host.poll() is None, (temp / 'host.log').read_text()
                        assert time.monotonic() < deadline, 'Server did not start'
                        time.sleep(.025)
                    client = subprocess.run(command(not windows_server, ['--headless', '--connect', '127.0.0.1', '--port', port, '--autopilot', '--weapon', '1', '--kit', '1', '--seconds', '2'], client_report), cwd=ROOT, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=15)
                    assert client.returncode == 0, client.stdout
                    assert host.wait(timeout=10) == 0
                    report = json.loads(client_report.read_text())
                    assert report['connected'] and report['mission'] == 2 and report['weapon'] == 1 and report['kit'] == 1, report
                    assert report['distance'] > 3 and report['tick'] > 90, report
                    report = json.loads(server_report.read_text())
                    assert report['peers'] == 0, report
                finally:
                    if host.poll() is None:
                        host.terminate()
                        host.wait(timeout=5)
            print('INTEROP PASS:', 'Win32 host / POSIX client' if windows_server else 'POSIX host / Win32 client')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--windows-exe', type=Path, default=ROOT / 'build/windows/frankenforce.exe')
    args = parser.parse_args()
    run(args.windows_exe.resolve())
