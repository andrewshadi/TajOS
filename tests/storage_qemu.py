#!/usr/bin/env python3
"""Cold-boot storage regression on secondary IDE and native AHCI in QEMU."""
import argparse, json, os, re, select, shutil, socket, subprocess, tempfile, time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

def boot(image, disk, import_disk, bus, second, folder):
    qmp = str(folder/'storage.sock')
    if os.path.exists(qmp):
        os.unlink(qmp)
    if bus == 'vdi':
        drives = ['-drive', f'file={disk},format=vdi,if=ide,index=0']
        expected = b'persistent ATA partition, LBA 8192'
    elif bus == 'usb':
        drives = ['-device','piix3-usb-uhci,id=uhci',
                  '-drive',f'if=none,file={import_disk},format=raw,id=stick,readonly=on',
                  '-device','usb-storage,drive=stick,bus=uhci.0']
    elif bus == 'ahci':
        drives = ['-device', 'ich9-ahci,id=sata',
                  '-drive', f'file={disk},format=raw,if=none,id=store',
                  '-device', 'ide-hd,bus=sata.0,drive=store',
                  '-drive', f'file={import_disk},format=raw,if=none,id=import,snapshot=on',
                  '-device', 'ide-hd,bus=sata.1,drive=import']
        expected = b'dedicated persistent AHCI disk'
        data_drive, import_drive = 4, 5
    else:
        drives = ['-drive', f'file={disk},format=raw,if=ide,index=2',
                  '-drive', f'file={import_disk},format=raw,if=ide,index=3,snapshot=on']
        expected = b'IDE secondary master'
        data_drive, import_drive = 2, 3
    boot_drives = ['-boot','c'] if bus == 'vdi' else ['-drive',f'file={image},format=raw,if=floppy,snapshot=on','-boot','a']
    proc = subprocess.Popen([shutil.which('qemu-system-i386'), '-m','32M','-vga','std','-display','none',
        *boot_drives,*drives,'-nic','none',
        '-serial','stdio','-monitor','none','-qmp',f'unix:{qmp},server=on,wait=off','-no-reboot'],
        stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
    transcript=bytearray()
    sock=None
    def wait(pattern,start=0,timeout=25):
        end=time.monotonic()+timeout
        while time.monotonic()<end:
            if re.search(pattern,transcript[start:]):
                return
            if proc.poll() is not None:
                raise RuntimeError(f'QEMU exited: {proc.returncode}')
            if select.select([proc.stdout],[],[],0.1)[0]:
                data=os.read(proc.stdout.fileno(),8192)
                if not data:
                    raise RuntimeError('Serial output closed')
                transcript.extend(data)
        raise AssertionError(f'Timed out waiting for {pattern!r}')
    def command(cmd,expected):
        start=len(transcript)
        for b in (cmd+'\n').encode():
            proc.stdin.write(bytes([b]));proc.stdin.flush();time.sleep(.04)
        wait(expected,start);wait(rb'taj> ',start)
    try:
        wait(rb'TAJ_READY\r\n',timeout=60)
        sock=socket.socket(socket.AF_UNIX);sock.settimeout(5);sock.connect(qmp)
        stream=sock.makefile('rwb');json.loads(stream.readline())
        def qmp_call(name,args=None):
            msg={'execute':name}
            if args is not None:msg['arguments']=args
            stream.write(json.dumps(msg).encode()+b'\n');stream.flush()
            while True:
                reply=json.loads(stream.readline())
                if 'error' in reply:raise RuntimeError(reply['error'])
                if 'return' in reply:return reply['return']
        qmp_call('qmp_capabilities')
        def key(name):
            qmp_call('human-monitor-command',{'command-line':f'sendkey {name} 100'});time.sleep(.25)
        key('f1')
        if bus == 'usb':
            command('usbinfo',b'UHCI')
            command('usbmount',b'USB FAT32 mounted read-only')
            command('fatls',b'WELCOME.TXT')
            command('fatcat WELCOME.TXT',b'This text was read from a real FAT32 volume')
            assert b'TAJ_KERNEL_FAULT' not in transcript
            return
        if bus != 'vdi' and not second:
            command('storage',b'RAM only')
            command('storage setup',rb'storage setup N CONFIRM')
            command('write Cold reboot note',b'RAM only')
            command(f'storage setup {data_drive} CONFIRM',b'TajData ready. Saves persist on disk.')
            command('ls',rb'note\.txt \(TajData\)')
        command('storage',expected)
        command('disks',b'TajData')
        if bus == 'vdi':
            if second:
                command('settings status',b'Settings restored from TajData')
                command('theme',rb'\* Light')
                command('wallpaper',rb'\* Lagoon')
                command('settings status',b'Smooth: Off')
                command('read',rb'\r\nCold reboot note edited\r\n')
                command('files',rb'Document1\.txt  11 bytes')
            else:
                command('write Cold reboot note',b'Note saved to TajData')
                command('open Notes',b'Opening Notes')
                for ch in b' edited':
                    proc.stdin.write(bytes([ch]));proc.stdin.flush();time.sleep(.12)
                key('f1')
                command('read',rb'\r\nCold reboot note edited\r\n')
                key('f4')
                time.sleep(1)
                # Send the same Settings key events as real keyboard use.
                for ch in b'tws':
                    proc.stdin.write(bytes([ch]));proc.stdin.flush();time.sleep(1)
                key('f1')
                command('settings status',b'Settings saved to TajData')
                command('theme',rb'\* Light')
                command('wallpaper',rb'\* Lagoon')
                command('settings status',b'Smooth: Off')
                command('open TajWrite',b'Opening TajWrite')
                time.sleep(1)
                for ch in b'hello world':
                    proc.stdin.write(bytes([ch]));proc.stdin.flush();time.sleep(.25)
                start=len(transcript)
                proc.stdin.write(b'\x1d');proc.stdin.flush()
                wait(rb'Saved to TajData disk',start)
                time.sleep(1);key('f1')
                command('files',rb'Document1\.txt  11 bytes')
            assert b'TAJ_KERNEL_FAULT' not in transcript
            return
        command(f'fatmount {import_drive}',b'FAT32 mounted')
        command('fatcat WELCOME.TXT',b'This text was read from a real FAT32 volume')
        if second:
            command('files',rb'Document1\.txt  11 bytes')
            command('read',b'Cold reboot note')
            command('wallpaper',rb'\* Stars')
            command('theme',rb'\* Light')
        else:
            command('wallpaper Stars',b'Wallpaper changed')
            command('theme Light',b'Theme changed')
            command('open TajWrite',b'Opening TajWrite')
            # Test the same editor key handler via paced serial input, avoiding
            # dropped PS/2 key events on busy CI runners. PS/2 is tested separately.
            time.sleep(1)
            for ch in b'hello world':
                proc.stdin.write(bytes([ch]));proc.stdin.flush();time.sleep(.25)
            start=len(transcript)
            proc.stdin.write(b'\x1d');proc.stdin.flush()  # Ctrl+S in TajOS
            wait(rb'Saved to TajData disk',start)
            time.sleep(1);key('f1')
            command('files',rb'Document1\.txt  11 bytes')
            # Require a successful marked demo disk write through this controller.
            command('fatexport SATAFILE.TXT',b'New FAT32 text file exported')
            command('fatcat SATAFILE.TXT',b'hello world')
        assert b'TAJ_KERNEL_FAULT' not in transcript
    except Exception:
        print(transcript.decode('ascii','replace'))
        raise
    finally:
        if sock:sock.close()
        proc.terminate()
        try:proc.communicate(timeout=5)
        except subprocess.TimeoutExpired:proc.kill();proc.communicate()

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('image',type=Path);p.add_argument('--bus',choices=['ide','ahci','usb','vdi'],required=True);a=p.parse_args()
    with tempfile.TemporaryDirectory(prefix='taj-storage-') as temp:
        folder=Path(temp);disk=folder/'TajData.img';import_disk=folder/'TajImport.img'
        if a.bus == 'vdi':
            disk=folder/'TajOS-VM-test.vdi'
            shutil.copyfile(a.image,disk)
            for second in (False,True):boot(None,disk,None,a.bus,second,folder)
            print('PASS: bootable VDI with automatic settings, saved notes and documents surviving cold restart')
            return
        with disk.open('xb') as blank:
            blank.truncate(4*1024*1024)
        subprocess.check_call(['python3',str(ROOT/'make_fat_disk.py'),str(import_disk)])
        if a.bus == 'usb':
            boot(a.image.resolve(),disk,import_disk,a.bus,False,folder)
            print("PASS: UHCI read-only USB FAT32 directory and file contents")
            return
        for second in (False,True):boot(a.image.resolve(),disk,import_disk,a.bus,second,folder)
        import sys
        sys.path.insert(0,str(ROOT));from export_files import records
        with disk.open('rb') as store:
            assert ('Document1.txt',b'hello world') in list(records(store.read(2048*512)))
        print(f'PASS: {a.bus} guest disk setup, save, export and cold reboot restore')

if __name__=='__main__':main()
