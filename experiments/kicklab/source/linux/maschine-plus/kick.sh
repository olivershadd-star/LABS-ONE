#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-or-later
# Installs and controls KICK on the Maschine+ developer image (USB drive).
# It writes to that drive only and never to the internal storage.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
unit=/etc/systemd/system/kick.service
controls=${KICK_CONTROLS:-/run/kick-controls}
stock="ni-maschine-plus-demo ni-mh1071-console"

usage() {
    echo "sh kick.sh installer    copie KICK dans /data/kick et le lance"
    echo "sh kick.sh essai        programme quatre kicks et lance la lecture"
    echo "sh kick.sh demarrage    lance KICK a chaque allumage"
    echo "sh kick.sh arreter      arrete KICK et rend les ecrans a la demo NI"
    echo "sh kick.sh journal      affiche les messages de KICK"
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
        systemctl stop kick 2>/dev/null || true
        mkdir -p /data/kick
        # Projects and samples already in /data/kick stay.
        cp "$here/KickLab-Linux" /data/kick/
        chmod 755 /data/kick/KickLab-Linux
        [ -d /data/kick/demo-kit ] || cp -r "$here/demo-kit" /data/kick/
        cp "$here/kick.service" "$unit"
        systemctl daemon-reload
        systemctl start kick
        sleep 3
        systemctl is-active kick && echo "KICK tourne." || journalctl -u kick -n 20 --no-pager
        ;;
    essai)
        [ -p "$controls" ] || { echo "KICK ne tourne pas."; exit 1; }
        {
            echo "button step"
            for pad in 1 5 9 13; do
                echo "pad $pad 110"
                echo "pad $pad 0"
            done
            echo "button play"
        } > "$controls"
        ;;
    demarrage)
        check
        systemctl disable $stock
        systemctl enable kick
        ;;
    arreter)
        check
        systemctl disable --now kick
        systemctl enable --now ni-mh1071-console ni-maschine-plus-demo
        ;;
    journal)
        journalctl -u kick -n 60 --no-pager
        ;;
    *)
        usage
        ;;
esac
