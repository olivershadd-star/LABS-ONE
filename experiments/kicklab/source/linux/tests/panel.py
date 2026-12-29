#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Plays the panel of Maschine+: sends its USB reports to LABS ONE, checks what the program does and what it lights."""
import os, re, shutil, subprocess, sys, time

program, kit, work = sys.argv[1:4]
shutil.rmtree(work, ignore_errors=True)
os.makedirs(work + "/home")
shutil.copytree(kit, work + "/home/demo-kit")
BUTTON = dict(PLAY=45, STEP=27, PAD_MODE=24, SHIFT=6, B=9, MIXER=52, CHANNEL=56, BUTTON_1=64, BUTTON_5=68, BUTTON_8=7,
              PUSH=0, RIGHT=3, MUTE=37, STOP=47, KEYBOARD=25)
down, knobs, encoder, strip = set(), [990] + [500] * 7, 0, 0  # encoder 1 crosses its wrap
lines = []


def controls(wait=60):
    data = bytearray(41)
    for b in down:
        data[b // 8] |= 1 << b % 8
    data[10] = encoder & 15
    for i, k in enumerate(knobs):
        data[11 + 2 * i], data[12 + 2 * i] = k % 1000 & 255, k % 1000 >> 8
    data[29], data[30] = strip & 255, strip >> 8
    lines.append(" ".join("%02x" % b for b in [1, *data]))
    lines.append("wait %d" % wait)


def press(name, wait=60):
    down.add(BUTTON[name]); controls(20)
    down.discard(BUTTON[name]); controls(wait)


def turn(steps):
    global encoder
    for _ in range(abs(steps)):
        encoder += 1 if steps > 0 else -1
        controls(20)


def knob(index, amount):  # thousandths of a turn, in small reports as on the machine
    for _ in range(abs(amount) // 20):
        knobs[index] += 20 if amount > 0 else -20
        controls(5)
    controls(50)


def pad(number, velocity=3000):
    ident = [12, 13, 14, 15, 8, 9, 10, 11, 4, 5, 6, 7, 0, 1, 2, 3][number - 1]
    for kind, value in ((0, 0), (1, velocity), (4, 900), (2, 0), (3, 0)):
        if ident == 0 and kind == 0 and value == 0:
            continue
        lines.append("02 %02x %02x %02x 00 00 00" % (ident, kind << 4 | value >> 8, value & 255))
        lines.append("wait 20")
    lines.append("wait 40")


controls(300)                       # first report: the reference, no command
press("STEP"); pad(1); pad(9)       # two steps
press("PLAY", 900); press("STOP")
press("CHANNEL")
press("BUTTON_1", 100); turn(1); press("PUSH", 150)   # + PISTE, second row: Sampler
down.add(BUTTON["SHIFT"]); controls(); press("B"); down.discard(BUTTON["SHIFT"]); controls()
press("BUTTON_5", 100)              # AJOUTER
turn(1); press("PUSH"); turn(1); press("PUSH", 120)    # Disto, second model
knob(0, 200)
press("CHANNEL", 200)
open(work + "/reports", "w").write("\n".join(lines) + "\n")
fifo = work + "/controls"
os.mkfifo(fifo)
env = dict(os.environ, LABS_HOME=work + "/home", LABS_AUDIO="raw:" + work + "/sound.raw")
process = subprocess.Popen([program, "--control", fifo, "--panel-file", work + "/reports"], env=env,
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
time.sleep(sum(int(l.split()[1]) for l in lines if l.startswith("wait")) / 1000 + 1.5)
with open(fifo, "w") as f:
    f.write("print\nshot %s/displays.png\nbutton file\nturn 3\nbutton push\nwait 300\nbutton soft4\nwait 300\nquit\n" % work)
output, _ = process.communicate(timeout=30)
print(output)
failures = []


def check(condition, text):
    if not condition:
        failures.append(text)


check(process.returncode == 0, "le programme s'est arrêté en erreur")
saved = [f for f in os.listdir(work + "/home") if f.endswith(".labsone")]
check(saved, "projet non enregistré")
project = open(work + "/home/" + saved[0], encoding="utf-8").read() if saved else ""
check(project.startswith("LABSONE 1\nTRACKS 2\n"), "la seconde piste n'existe pas")
second = re.search(r'^TRACK 1 (\d+) "([^"]*)" [^\n]*\nMODULES 6\n([^\n]*)', project, re.M)
check(second and second.group(1) == "1" and second.group(2) == "Sampler", "la piste 2 n'est pas un Sampler")
module = second.group(3).split() if second else []
check(module[:3] == ["2", "1", "1"], "le module Disto n'est pas chargé : %s" % module[:3])
check(module and 0.55 < float(module[4]) < 0.75, "l'encodeur 1 n'a pas réglé le drive : %s" % module[4:5])
drum = re.search(r"^DRUM (\d+)", project, re.M)
check(drum and int(drum.group(1)) == (1 | 1 << 8), "les pas 1 et 9 ne sont pas programmés : %s" % (drum and drum.group(1)))
sound = open(work + "/sound.raw", "rb").read()
check(len(sound.replace(b"\0", b"")) > 1000, "aucun son")
out = [[int(b, 16) for b in l.split()] for l in open(work + "/reports.out")]
check(out[0][:4] == [0xF4, 1, 0x40, 2] and len(out[0]) == 33, "le mode autonome n'est pas demandé")
check(all(len(r) == 63 for r in out if r[0] == 0x80) and all(len(r) == 42 for r in out if r[0] == 0x81),
      "taille des rapports de lumières")
bright = lambda report, led: report[1 + led] & 3 == 2 and report[1 + led] >> 2
check(any(r[0] == 0x80 and bright(r, 41) for r in out), "PLAY ne s'allume pas")
check(any(r[0] == 0x80 and bright(r, 49) for r in out), "STEP ne s'allume pas")
# Pad 1 is the bottom left pad, id 12; its light is number 87 + 12 = 99, 37 in the second report.
check(any(r[0] == 0x81 and bright(r, 99 - 62) for r in out), "le pad 1 ne s'allume pas")
check(out[-1][1:] == [0] * (len(out[-1]) - 1), "les lumières restent allumées à l'arrêt")
print("\n".join("ECHEC : " + f for f in failures) or "PASS : pads, boutons, encodeurs et lumieres de Maschine+")
sys.exit(bool(failures))
