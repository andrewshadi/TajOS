#!/usr/bin/env python3
"""Boot the real image in QEMU; test keyboard, RTC, scheduler and shell.
Optional --http runs a local-only network test. No external internet needed.
"""
import argparse
import http.server
import json
import os
from pathlib import Path
import re
import select
import shutil
import socket
import subprocess
import tempfile
import threading
import time


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('image', type=Path)
    parser.add_argument('--http', action='store_true')
    parser.add_argument('--nic', choices=['rtl8139','e1000'], default='rtl8139')
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument('--iso', action='store_true')
    modes.add_argument('--usb', action='store_true')
    parser.add_argument('--expect-display', choices=['640x480','800x600'])
    args = parser.parse_args()
    qemu = shutil.which('qemu-system-i386')
    if not qemu:
        parser.exit(2, 'qemu-system-i386 is required; install qemu-system-x86.\n')
    transcript = bytearray()
    with tempfile.TemporaryDirectory(prefix='taj-') as temp:
        qmp = str(Path(temp) / 'qmp.sock')
        disk = Path(temp) / 'TajData.img'
        subprocess.check_call(['python3', str(Path(__file__).resolve().parents[1] / 'make_data_disk.py'), str(disk)])
        import_disk = Path(temp) / 'TajImport.img'
        subprocess.check_call(['python3', str(Path(__file__).resolve().parents[1] / 'make_fat_disk.py'), str(import_disk)])
        if args.usb:
            boot = ['-usb', '-drive', f'file={args.image.resolve()},format=raw,if=none,id=usbboot,snapshot=on',
                    '-device', 'usb-storage,drive=usbboot,bootindex=1']
        elif args.iso:
            boot = ['-cdrom', str(args.image.resolve()), '-boot', 'd']
        else:
            boot = ['-drive', f'file={args.image.resolve()},format=raw,if=floppy,snapshot=on', '-boot', 'a']
        proc = subprocess.Popen([
            qemu, '-drive', f'file={disk},format=raw,if=ide,index=0', '-drive', f'file={import_disk},format=raw,if=ide,index=1,snapshot=on', '-m', '32M', '-vga', 'std', '-display', 'none',
            *boot,
            '-rtc', 'base=localtime', '-nic', f'user,model={args.nic}' + (',net=10.33.0.0/24' if args.http else ''),
            '-serial', 'stdio', '-monitor', 'none', '-qmp', f'unix:{qmp},server=on,wait=off',
            '-no-reboot', '-no-shutdown',
        ], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        sock = None
        server = None
        try:
            def wait_for(pattern, start=0, timeout=20):
                deadline = time.monotonic() + timeout
                while time.monotonic() < deadline:
                    match = re.search(pattern, transcript[start:])
                    if match:
                        return match
                    if proc.poll() is not None:
                        raise RuntimeError(f'QEMU stopped with status {proc.returncode}')
                    if select.select([proc.stdout], [], [], 0.1)[0]:
                        data = os.read(proc.stdout.fileno(), 8192)
                        if not data:
                            raise RuntimeError('QEMU serial output closed')
                        transcript.extend(data)
                raise RuntimeError(f'Timed out waiting for {pattern!r}')

            def send(data):
                for value in data:
                    proc.stdin.write(bytes([value]))
                    proc.stdin.flush()
                    time.sleep(0.03)

            def command(text, expected):
                start = len(transcript)
                send(text.encode('ascii') + b'\n')
                wait_for(expected, start)
                wait_for(rb'taj> ', start)
                return re.search(expected, transcript[start:])

            wait_for(rb'TAJ_READY\r\n', timeout=60)
            assert b"TAJ_SPLASH_DONE" in transcript
            # Open the launcher through real PS/2 keyboard emulation.
            sock = socket.socket(socket.AF_UNIX)
            sock.settimeout(5)
            sock.connect(qmp)
            stream = sock.makefile('rwb')
            json.loads(stream.readline())
            def qmp_call(execute, arguments=None):
                message = {'execute': execute}
                if arguments is not None:
                    message['arguments'] = arguments
                stream.write(json.dumps(message).encode() + b'\n')
                stream.flush()
                while True:
                    line = stream.readline()
                    if not line:
                        raise RuntimeError('QMP connection closed')
                    result = json.loads(line)
                    if 'error' in result:
                        raise RuntimeError(result['error'])
                    if 'return' in result:
                        return result['return']
            qmp_call('qmp_capabilities')
            for key in ('meta_l', 't', 'e', 'r', 'ret'):
                qmp_call('human-monitor-command', {'command-line': f'sendkey {key}'})
                time.sleep(0.25)
            command('tajfetch', rb'Shell: TajShell')
            # Verify actual guest framebuffer, not just host geometry.
            def screen():
                path = str(Path(temp) / 'guest.ppm')
                qmp_call('screendump', {'filename': path})
                with open(path, 'rb') as f:
                    assert f.readline().strip() == b'P6'
                    size = tuple(map(int, f.readline().split()))
                    assert f.readline().strip() == b'255'
                    return size, f.read(3)
            def wait_corner(color):
                deadline = time.monotonic() + 5
                while time.monotonic() < deadline:
                    size, corner = screen()
                    if corner == color:
                        return size
                    time.sleep(0.1)
                raise AssertionError(f'Guest fullscreen corner did not become {color!r}')
            normal = wait_corner(bytes((24, 49, 111)))
            assert normal in ((1920,1080),(1600,900),(1280,720),(1280,1024),(1024,768),(800,600),(640,480))
            if args.expect_display:
                assert normal == tuple(map(int, args.expect_display.split('x')))
            qmp_call('human-monitor-command', {'command-line': 'sendkey f11'})
            assert wait_corner(bytes((15, 26, 44))) == normal
            qmp_call('human-monitor-command', {'command-line': 'sendkey esc'})
            assert wait_corner(bytes((24, 49, 111))) == normal
            print(f'PASS: actual guest F11 fullscreen and Escape restore at {normal[0]}x{normal[1]}', flush=True)
            # Actual PS/2 relative motion on floppy, ISO and USB-HDD boots.
            def pointer():
                m=command('mouseinfo', rb'Pointer: (\d+),(\d+)\r?\n')
                return tuple(map(int,m.groups()))
            x,y=pointer()
            qmp_call('input-send-event', {'events':[{'type':'rel','data':{'axis':'x','value':24}},{'type':'rel','data':{'axis':'y','value':12}}]})
            time.sleep(0.5)
            xx,yy=pointer()
            assert xx>x and yy>y, f'PS/2 pointer did not move: {(x,y)} -> {(xx,yy)}'
            qmp_call('human-monitor-command', {'command-line':'sendkey f9'})
            time.sleep(0.25)
            qmp_call('human-monitor-command', {'command-line':'sendkey right'})
            time.sleep(0.25)
            qmp_call('human-monitor-command', {'command-line':'sendkey f9'})
            time.sleep(0.25)
            assert pointer()[0]>xx, 'Keyboard pointer did not move'
            print('PASS: physical PS/2 emulation and keyboard pointer on guest', flush=True)
            loaded = command('bootinfo', rb'Checksum verified; kernel loaded \(sector padded\): (\d+) bytes')
            assert int(loaded.group(1)) > 458752, 'Expanded kernel did not cross old capacity'
            time_re = rb'(\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2}) \(RTC\)'
            first = bytes(command('date', time_re).group(1))
            time.sleep(1.3)
            second = bytes(command('date', time_re).group(1))
            assert first != second, 'RTC did not advance'
            command('worker start', rb'Prime worker started')
            time.sleep(0.8)
            command('ps', rb'Prime worker  runnable  [1-9]\d* ticks')
            command('worker stop', rb'Prime worker stopped')
            command('calc 12 * 5', rb'\r\n60\r\n')
            command('perf', rb'Dirty-span renderer')
            command('storage', rb'TajData: dedicated persistent ATA disk, LBA 0\r\n')
            command('open TajWrite', rb'Opening TajWrite')
            # Use the emulated PS/2 keyboard for document editing. Serial input
            # has no hardware flow control and can overrun while drawing.
            time.sleep(0.5)
            for ch in 'Smoke test document':
                name = 'spc' if ch == ' ' else ('shift-' + ch.lower() if ch.isupper() else ch)
                qmp_call('human-monitor-command', {'command-line': f'sendkey {name} 100'})
                time.sleep(0.25)
            qmp_call('human-monitor-command', {'command-line': 'sendkey ctrl-s 150'})
            time.sleep(1.0)
            qmp_call('human-monitor-command', {'command-line': 'sendkey f1 150'})
            time.sleep(0.5)
            command('files', rb'Document1\.txt  19 bytes')
            command('fatmount', rb'FAT32 mounted')
            command('fatls', rb'WELCOME\.TXT')
            command('fatrun DEMO.TJB', rb'42\r\nProgram exited normally')
            command('fatls DOCS', rb'NOTES\.TXT')
            command('native DEMO.TNA', rb'42\r\nNative program exited normally')
            command('native BADMEM.TNA', rb'Native program fault vector (13|14)')
            command('native HELLO.TNA', rb'Hello from a standalone C program!')
            command('fatcat DOCS/NOTES.TXT', rb'Nested FAT32 directory test')
            command('lspci', rb'class [0-9A-F]{6}')
            command('usbinfo', rb'Try usbmount for UHCI FAT storage')
            command('native BADIO.TNA', rb'Native program fault vector 13')
            command('native BADOP.TNA', rb'Native program fault vector 6')
            command('native LOOP.TNA', rb'Native program timed out')
            command('native DEMO.TNA', rb'42\r\nNative program exited normally')
            command('paging on', rb'Paging enabled')
            command('paging', rb'Paging active')
            command('native DEMO.TNA', rb'42\r\nNative program exited normally')
            command('native BADMEM.TNA', rb'Native program fault vector (13|14)')
            command('beep', rb'PC speaker: 880 Hz')
            command('soundoff', rb'PC speaker off')
            command('fatimport WELCOME.TXT', rb'taj> ')
            time.sleep(0.7)
            start = len(transcript)
            qmp_call('human-monitor-command', {'command-line': 'sendkey ctrl-s 150'})
            wait_for(rb'Saved to TajData disk', start, timeout=30)
            deadline = time.monotonic() + 5
            while b'This text was read from a real FAT32 volume.' not in disk.read_bytes():
                if time.monotonic() >= deadline:
                    raise AssertionError('Imported document was not saved by Ctrl+S')
                time.sleep(0.1)
            qmp_call('human-monitor-command', {'command-line': 'sendkey f1 150'})
            time.sleep(0.5)
            command('fatexport EXPORTED.TXT', rb'New FAT32 text file exported')
            command('fatls', rb'EXPORTED\.TXT')
            command('files', rb'Document2\.txt')
            if args.http:
                class Handler(http.server.BaseHTTPRequestHandler):
                    def do_GET(self):
                        import gzip
                        body = gzip.compress(b'<html><body><h1>TajOS local smoke test</h1></body></html>')
                        self.send_response(200)
                        self.send_header('Content-Type', 'text/html')
                        self.send_header('Content-Encoding', 'gzip')
                        self.send_header('Content-Length', str(len(body)))
                        self.end_headers()
                        self.wfile.write(body)
                    def log_message(self, *_):
                        pass
                server = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Handler)
                threading.Thread(target=server.serve_forever, daemon=True).start()
                start = len(transcript)
                send(b'\x15' + f'http://10.33.0.2:{server.server_port}/\n'.encode())
                result = wait_for(rb'TAJ_HTTP_(RESPONSE|ERROR)', start, timeout=30)
                assert result.group(1) == b'RESPONSE', 'Guest HTTP request failed'
                assert b'TAJ_DHCP_OK' in transcript[start:], 'Guest did not obtain a DHCP lease'
            # Test guest poweroff; QEMU is kept alive by -no-shutdown.
            qmp_call('human-monitor-command', {'command-line': 'sendkey f1'})
            time.sleep(0.25)
            start = len(transcript)
            send(b'shutdown\n')
            wait_for(rb'TAJ_SHUTDOWN', start)
            deadline = time.monotonic() + 5
            while time.monotonic() < deadline:
                if qmp_call('query-status')['status'] == 'shutdown':
                    break
                time.sleep(0.1)
            else:
                raise RuntimeError('Guest shutdown did not power off QEMU')
            assert b'This text was read from a real FAT32 volume.' in disk.read_bytes(), 'FAT32 import not persisted'
            assert b'Smoke test document' in disk.read_bytes(), 'Saved document absent on virtual disk'
            print('PASS: real QEMU boot, PS/2 launcher, RTC advancement, preemption and shell' + (' + local HTTP' if args.http else ''))
        except Exception:
            print(transcript.decode('ascii', errors='replace'))
            raise
        finally:
            if server:
                server.shutdown()
                server.server_close()
            if sock:
                sock.close()
            proc.terminate()
            try:
                proc.communicate(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.communicate()


if __name__ == '__main__':
    main()

