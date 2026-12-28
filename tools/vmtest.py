#!/usr/bin/env python3
"""Boot the image headless, click things, take screenshots.

usage: vmtest.py OUTDIR [ACTION...]   actions: wait:SECS click:X,Y shot:NAME
The VM runs with -snapshot, so the image is not modified.
"""
import json, os, socket, subprocess, sys, tempfile, time

W, H = 1280, 800
out = os.path.abspath(sys.argv[1])
os.makedirs(out, exist_ok=True)
images = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "output", "images")
sock = os.path.join(tempfile.mkdtemp(), "qmp")
vm = subprocess.Popen(
    ["qemu-system-x86_64", "-enable-kvm", "-cpu", "host", "-smp", "4", "-m", "2G",
     "-snapshot", "-kernel", "bzImage", "-append", "root=/dev/vda rw console=ttyS0 quiet",
     "-drive", "file=rootfs.ext4,if=virtio,format=raw", "-device", "virtio-vga",
     "-display", "none", "-device", "virtio-keyboard-pci", "-device", "virtio-tablet-pci",
     "-nic", "user", "-serial", "file:" + os.path.join(out, "serial.log"),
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
for action in sys.argv[2:]:
    kind, _, arg = action.partition(":")
    if kind == "wait":
        time.sleep(float(arg))
    elif kind == "click":
        x, y = map(int, arg.split(","))
        event({"type": "abs", "data": {"axis": "x", "value": x * 32767 // W}},
              {"type": "abs", "data": {"axis": "y", "value": y * 32767 // H}})
        for down in (True, False):
            event({"type": "btn", "data": {"button": "left", "down": down}})
    elif kind == "shot":
        print(arg, qmp("screendump", filename=os.path.join(out, arg + ".png"), format="png"))
print("vm still running:", vm.poll() is None)
if vm.poll() is None:
    vm.kill()
