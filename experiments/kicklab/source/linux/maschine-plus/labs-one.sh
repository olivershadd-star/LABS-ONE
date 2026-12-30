#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-or-later
# Installs and controls LABS ONE on Maschine+, on either system:
# - the system of the machine, with SSH Access on. Everything goes to /ni, the
#   folder NI gives to programs of the user. The system partition is never
#   changed: the service lives in /run and is gone after a restart;
# - the developer image on a USB drive. Everything goes to that drive.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
card=/run/media/mmcblk0p1
developer=non
if grep -q developer /etc/os-release 2>/dev/null; then developer=oui; fi
if [ $developer = oui ]; then
    home=/data/labs-one
    unit=/etc/systemd/system/labs-one.service
else
    home=/ni/labs-one
    unit=/run/systemd/system/labs-one.service
fi

usage() {
    echo "sh labs-one.sh installer    copie LABS ONE dans la machine et le lance"
    echo "sh labs-one.sh lancer       lance LABS ONE"
    echo "sh labs-one.sh arreter      arrete LABS ONE et rend la machine a NI"
    echo "sh labs-one.sh demarrage    lance LABS ONE a chaque allumage (cle USB seulement)"
    echo "sh labs-one.sh journal      messages en cas de probleme"
    echo "sh labs-one.sh mesure       temps de dessin des ecrans"
}

check() {
    [ "$(id -u)" = 0 ] || { echo "A lancer en root sur la Maschine+."; exit 1; }
    if [ $developer = oui ]; then return; fi
    if [ ! -d /ni ] || ! command -v ni-mh1071-display >/dev/null; then
        echo "Ce n'est pas le systeme 2.4 de la Maschine+ : rien n'a ete modifie."
        exit 1
    fi
}

write_unit() {
    if [ $developer = oui ]; then
        cp "$home/labs-one.service" "$unit"
    else
        mkdir -p /run/systemd/system
        cp "$home/labs-one-interne.service" "$unit"
    fi
    systemctl daemon-reload
}

start() {
    write_unit
    systemctl reset-failed labs-one 2>/dev/null || true
    echo "Lancement..."
    systemctl start labs-one || true
    sleep 5
    if systemctl is-active --quiet labs-one; then
        echo "LABS ONE tourne."
        journalctl -u labs-one -n 8 --no-pager | grep "LABS ONE :" || true
    else
        echo "LABS ONE n'a pas demarre :"
        journalctl -u labs-one -n 30 --no-pager
        exit 1
    fi
}

release_card() {
    if grep -q " $home/samples/Carte.040SD " /proc/mounts; then
        umount "$home/samples/Carte SD" || umount -l "$home/samples/Carte SD" || true
    fi
}

case "${1:-}" in
    installer)
        check
        systemctl stop labs-one 2>/dev/null || true
        release_card
        mkdir -p "$home"
        # Projects, kits and samples already there stay.
        cp "$here/LabsOne" "$home/LabsOne.nouveau"
        chmod 755 "$home/LabsOne.nouveau"
        mv "$home/LabsOne.nouveau" "$home/LabsOne"
        rm -rf "$home/cartouches.nouveau"
        cp -r "$here/cartouches" "$home/cartouches.nouveau"
        rm -rf "$home/cartouches"
        mv "$home/cartouches.nouveau" "$home/cartouches"
        cp "$here/LABS-ONE-Demo.labsone" "$here/labs-one.sh" "$here/labs-one.service" \
            "$here/labs-one-interne.service" "$home/"
        [ -d "$home/demo-kit" ] || cp -r "$here/demo-kit" "$home/"
        start
        ;;
    lancer)
        check
        start
        ;;
    prepare)
        # Called by the service. Maschine stops and its displays become ours.
        # The hardware watchdog needs another feeder meanwhile.
        systemctl start ni-system-tools-watchdog || true
        ni-mh1071-display on dual
        ready=non
        for i in 1 2 3 4 5 6 7 8 9 10; do
            if grep -qs ni_mh1071 /sys/class/graphics/fb*/name; then ready=oui; break; fi
            sleep 1
        done
        [ $ready = oui ] || { echo "Les ecrans n'ont pas repondu."; exit 1; }
        # Detach the text console, or it draws over LABS ONE.
        for vt in /sys/class/vtconsole/vtcon*; do
            if grep -q "frame buffer" "$vt/name"; then echo 0 > "$vt/bind"; fi
        done
        # The folder "LABS ONE" of the SD card, for reading only.
        release_card
        if [ -d "$card/LABS ONE" ]; then
            mkdir -p "$home/samples/Carte SD"
            if mount --bind "$card/LABS ONE" "$home/samples/Carte SD"; then
                mount -o remount,ro,bind "$home/samples/Carte SD" || release_card
            fi
        fi
        ;;
    rendre)
        # Called by the service when LABS ONE ends, for whatever reason.
        release_card
        ni-mh1071-display off
        ;;
    demarrage)
        check
        if [ $developer = non ]; then
            echo "Seulement sur la cle USB pour l'instant."
            exit 1
        fi
        write_unit
        systemctl disable ni-maschine-plus-demo ni-mh1071-console
        systemctl enable labs-one
        ;;
    arreter)
        check
        if [ $developer = oui ]; then
            systemctl disable --now labs-one
            systemctl enable --now ni-mh1071-console ni-maschine-plus-demo
        else
            systemctl stop labs-one
        fi
        ;;
    journal)
        journalctl -u labs-one -n 60 --no-pager
        ;;
    mesure)
        LABS_HOME="$home" LABS_AUDIO=none "$home/LabsOne" --mesure
        ;;
    *)
        usage
        ;;
esac
