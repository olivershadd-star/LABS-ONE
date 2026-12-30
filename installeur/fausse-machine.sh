# A stand-in for Maschine+ in the checks: real shell, tar and SSH server with
# a password; only the commands of NI and systemd are simulated.
set -e
export DEBIAN_FRONTEND=noninteractive
command -v sshd >/dev/null || { apt-get update -qq; apt-get install -y -qq openssh-server >/dev/null; }
mkdir -p /ni /run/sshd
# As on Maschine+, where the loader is in /lib.
[ -e /lib/ld-linux-x86-64.so.2 ] || ln -s /lib64/ld-linux-x86-64.so.2 /lib/
ssh-keygen -A
echo "root:$1" | chpasswd
printf 'PermitRootLogin yes\nPasswordAuthentication yes\n' > /etc/ssh/sshd_config.d/00-essai.conf
for c in ni-mh1071-display systemctl journalctl; do
    printf '#!/bin/sh\necho "%s $*" >> /tmp/appels\n' $c > /usr/local/bin/$c
    chmod 755 /usr/local/bin/$c
done
echo 'echo "LABS ONE : journal simule"' >> /usr/local/bin/journalctl
