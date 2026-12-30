# Starts the packaged program with only the folders of Maschine+: the loader
# and the libraries are in /lib, and there is no /lib64. 0.11.3 failed there.
set -e
r=$(mktemp -d)
mkdir -p "$r/lib" "$r/ni" "$r/tmp" "$r/dev" "$r/proc"
cp -r "$1" "$r/ni/labs-one"
chmod 755 "$r/ni/labs-one/LabsOne"
for l in ld-linux-x86-64.so.2 libc.so.6 libm.so.6; do
    cp -L "/lib/x86_64-linux-gnu/$l" "$r/lib/"
done
LABS_HOME=/ni/labs-one LABS_AUDIO=none chroot "$r" /ni/labs-one/LabsOne --mesure
rm -rf "$r"
