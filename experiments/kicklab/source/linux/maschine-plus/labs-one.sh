#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-or-later
# Installs and controls LABS ONE on the Maschine+ developer image (USB drive).
# It writes to that drive only and never to the internal storage.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
unit=/etc/systemd/system/labs-one.service
home=/data/labs-one
stock="ni-maschine-plus-demo ni-mh1071-console"

usage() {
    echo "sh labs-one.sh installer    copie LABS ONE sur la cle et le lance"
    echo "sh labs-one.sh demarrage    lance LABS ONE a chaque allumage"
    echo "sh labs-one.sh arreter      arrete LABS ONE et rend la machine a la demo NI"
    echo "sh labs-one.sh journal      messages en cas de probleme"
    echo "sh labs-one.sh mesure       temps de dessin des ecrans"
}

check() {
    [ "$(id -u)" = 0 ] || { echo "A lancer en root sur la Maschine+."; exit 1; }
    # Only the developer image has this demo.
    [ -e /usr/bin/ni-maschine-plus-demo ] || {
        echo "Ce n'est pas l'image developpeur de la Maschine+ : rien n'a ete modifie."
        exit 1
    }
}

case "${1:-}" in
    installer)
        check
        systemctl stop labs-one 2>/dev/null || true
        mkdir -p "$home"
        # Projects, kits and samples already on the drive stay.
        cp "$here/LabsOne" "$home/"
        chmod 755 "$home/LabsOne"
        cp "$here/LABS-ONE-Demo.labsone" "$home/"
        [ -d "$home/demo-kit" ] || cp -r "$here/demo-kit" "$home/"
        cp "$here/labs-one.service" "$unit"
        systemctl daemon-reload
        systemctl start labs-one
        sleep 3
        if systemctl is-active --quiet labs-one; then
            echo "LABS ONE tourne."
            journalctl -u labs-one -n 5 --no-pager | grep "LABS ONE :" || true
        else
            echo "LABS ONE n'a pas demarre :"
            journalctl -u labs-one -n 20 --no-pager
            exit 1
        fi
        ;;
    demarrage)
        check
        systemctl disable $stock
        systemctl enable labs-one
        ;;
    arreter)
        check
        systemctl disable --now labs-one
        systemctl enable --now ni-mh1071-console ni-maschine-plus-demo
        ;;
    journal)
        journalctl -u labs-one -n 60 --no-pager
        ;;
    mesure)
        LABS_HOME="$home" LABS_AUDIO=none "$here/LabsOne" --mesure
        ;;
    *)
        usage
        ;;
esac
