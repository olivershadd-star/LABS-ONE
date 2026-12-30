# Starts the packaged program with only the folders of Maschine+: the loader
# and the C library are in /lib, there is no /lib64 (0.11.3 failed there), and
# nothing says that the system has fonts, freetype or ALSA: the cartridges
# bring them. Every machine is loaded and played.
set -e
r=$(mktemp -d)
mkdir -p "$r/lib" "$r/ni" "$r/tmp" "$r/dev" "$r/proc"
cp -r "$1" "$r/ni/labs-one"
chmod 755 "$r/ni/labs-one/LabsOne"
for l in ld-linux-x86-64.so.2 libc.so.6 libm.so.6 libdl.so.2 libpthread.so.0 librt.so.1; do
    cp -L "/lib/x86_64-linux-gnu/$l" "$r/lib/"
done
# Without /proc on purpose: the program finds its machines in LABS_HOME.
LABS_HOME=/ni/labs-one LABS_AUDIO=none chroot "$r" /ni/labs-one/LabsOne --mesure | tee "$r/journal"
machines=$(grep -c 'chargé en' "$r/journal") || true
echo "$machines machines ont joué"
if [ -d "$1/cartouches" ]; then test "$machines" -ge 7; fi
grep -q '^0 refus' "$r/journal"
rm -rf "$r"
