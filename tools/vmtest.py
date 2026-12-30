#!/usr/bin/env python3
"""Boot the image headless, click things, take screenshots.

usage: vmtest.py OUTDIR [ACTION...]   actions: wait:SECS click:X,Y shot:NAME type:LINE dclick:X,Y
The VM runs with -snapshot, so the image is not modified.
"""
import json, os, shutil, socket, subprocess, sys, tempfile, time

W, H = 1280, 800
out = os.path.abspath(sys.argv[1])
os.makedirs(out, exist_ok=True)
images = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "output", "images")
sock = os.path.join(tempfile.mkdtemp(), "qmp")
vars_copy = os.path.join(out, "efi-vars.fd")
shutil.copy("/usr/share/edk2/x64/OVMF_VARS.4m.fd", vars_copy)
vm = subprocess.Popen(
    ["qemu-system-x86_64", "-machine", "q35", "-enable-kvm", "-cpu", "host",
     "-smp", "4", "-m", "4G", "-snapshot",
     "-drive", "if=pflash,format=raw,readonly=on,file=/usr/share/edk2/x64/OVMF_CODE.4m.fd",
     "-drive", "if=pflash,format=raw,file=" + vars_copy,
     "-drive", "file=disk.img,if=none,id=disk,format=raw",
     "-device", "nvme,drive=disk,serial=pane", "-device", "virtio-vga", "-display", "none",
     "-device", "qemu-xhci", "-device", "usb-kbd", "-device", "usb-tablet",
     "-nic", "user,model=e1000e", "-audiodev", "none,id=snd",
     "-device", "ich9-intel-hda", "-device", "hda-duplex,audiodev=snd",
     "-chardev", "socket,id=con,path=%s,server=on,wait=off,logfile=%s" % (sock + "c", os.path.join(out, "serial.log")),
     "-serial", "chardev:con",
     "-qmp", "unix:%s,server=on,wait=off" % sock],
    cwd=images)
time.sleep(1)
s = socket.socket(socket.AF_UNIX)
s.connect(sock)
f = s.makefile("rw")
f.readline()

def qmp(cmd, **args):
    f.write(json.dumps({"execute": cmd, "arguments": args}) + "\n")
    f.flush()
    while True:
        line = f.readline()
        if not line:
            return None
        r = json.loads(line)
        if "return" in r or "error" in r:
            return r

def event(*events):
    qmp("input-send-event", events=list(events))
    time.sleep(0.3)

qmp("qmp_capabilities")
con = socket.socket(socket.AF_UNIX)
con.connect(sock + "c")
con.setblocking(False)
for action in sys.argv[2:]:
    kind, _, arg = action.partition(":")
    if kind == "wait":
        end = time.time() + float(arg)
        while time.time() < end:  # drain the console so the guest never blocks
            try:
                con.recv(65536)
            except BlockingIOError:
                time.sleep(0.2)
    elif kind == "type":
        con.sendall((arg + "\n").encode())
    elif kind == "click":
        x, y = map(int, arg.split(","))
        event({"type": "abs", "data": {"axis": "x", "value": x * 32767 // W}},
              {"type": "abs", "data": {"axis": "y", "value": y * 32767 // H}})
        for down in (True, False):
            event({"type": "btn", "data": {"button": "left", "down": down}})
    elif kind == "dclick":
        x, y = map(int, arg.split(","))
        qmp("input-send-event", events=[{"type": "abs", "data": {"axis": "x", "value": x * 32767 // W}},
                                        {"type": "abs", "data": {"axis": "y", "value": y * 32767 // H}}])
        time.sleep(0.3)
        for down in (True, False, True, False):
            qmp("input-send-event", events=[{"type": "btn", "data": {"button": "left", "down": down}}])
            time.sleep(0.05)
    elif kind == "shot":
        print(arg, qmp("screendump", filename=os.path.join(out, arg + ".png"), format="png"))
print("vm still running:", vm.poll() is None)
if vm.poll() is None:
    vm.kill()
