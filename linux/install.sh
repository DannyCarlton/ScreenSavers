#!/bin/sh
# Installs (or with --uninstall removes) the Ops Console and QTerm screensavers for XScreenSaver.
#
#   sh install.sh               copy the programs and their settings files into XScreenSaver's folders
#                               (asks for your password through sudo) and add both to your ~/.xscreensaver list
#   sh install.sh --uninstall   remove them again
#
# Run it from the folder that holds opsconsole, qterm, opsconsole.xml and qterm.xml
# (a release download), or from the repository after "make linux".
set -e

here=$(cd "$(dirname "$0")" && pwd)
names="opsconsole qterm"

# where the programs are: next to this script (release download) or in build/linux (repository)
bin=""
for d in "$here" "$here/../build/linux"; do
    if [ -x "$d/opsconsole" ] && [ -x "$d/qterm" ]; then bin=$(cd "$d" && pwd); break; fi
done
xml=""
for d in "$here" "$here/../linux"; do
    if [ -f "$d/opsconsole.xml" ] && [ -f "$d/qterm.xml" ]; then xml=$(cd "$d" && pwd); break; fi
done

# XScreenSaver keeps its screensavers in a different folder on different distributions
hackdir=""
for d in /usr/libexec/xscreensaver /usr/lib/xscreensaver /usr/lib64/xscreensaver /usr/local/libexec/xscreensaver; do
    if [ -d "$d" ]; then hackdir=$d; break; fi
done
confdir=""
for d in /usr/share/xscreensaver/config /usr/local/share/xscreensaver/config; do
    if [ -d "$d" ]; then confdir=$d; break; fi
done

if [ -z "$hackdir" ] || [ -z "$confdir" ]; then
    echo "XScreenSaver does not seem to be installed. Install it first, for example:"
    echo "  Debian / Ubuntu / Mint:  sudo apt install xscreensaver"
    echo "  Fedora:                  sudo dnf install xscreensaver"
    echo "  Arch:                    sudo pacman -S xscreensaver"
    exit 1
fi

sudo=""
[ "$(id -u)" -ne 0 ] && sudo=sudo
rc="$HOME/.xscreensaver"

if [ "$1" = "--uninstall" ]; then
    for n in $names; do
        $sudo rm -f "$hackdir/$n" "$confdir/$n.xml"
    done
    if [ -f "$rc" ]; then
        cp "$rc" "$rc.bak"
        grep -v -E '^[[:space:]-]*(opsconsole|qterm)[[:space:]]+--root' "$rc.bak" > "$rc" || true
    fi
    echo "Removed. (Your previous ~/.xscreensaver was saved as ~/.xscreensaver.bak)"
    exit 0
fi

if [ -z "$bin" ]; then
    echo "Cannot find the opsconsole and qterm programs. In the repository, run \"make linux\" first."
    exit 1
fi
if [ -z "$xml" ]; then
    echo "Cannot find opsconsole.xml and qterm.xml."
    exit 1
fi

echo "Copying the programs to $hackdir and their settings files to $confdir"
for n in $names; do
    $sudo install -m 755 "$bin/$n" "$hackdir/$n"
    $sudo install -m 644 "$xml/$n.xml" "$confdir/$n.xml"
done

# XScreenSaver only offers screensavers named in the "programs:" list of ~/.xscreensaver
if [ ! -f "$rc" ]; then
    echo
    echo "~/.xscreensaver does not exist yet. Open XScreenSaver's settings once (xscreensaver-settings,"
    echo "or xscreensaver-demo on older versions), close it, then run this script again to add"
    echo "Ops Console and QTerm to the list."
    exit 0
fi
if ! grep -q '^programs:' "$rc"; then
    echo "Could not find the programs: list in ~/.xscreensaver. Add these two lines to it by hand:"
    echo "    opsconsole --root \\n\\"
    echo "    qterm --root \\n\\"
    exit 0
fi
cp "$rc" "$rc.bak"
add=""
for n in $names; do
    grep -q -E "^[[:space:]-]*$n[[:space:]]+--root" "$rc" || add="$add $n"
done
if [ -n "$add" ]; then
    awk -v add="$add" '
        { print }
        /^programs:/ && !done {
            n = split(add, a, " ")
            for (i = 1; i <= n; i++) printf "\t\t\t\t%s --root\t\t\t\t    \\n\\\n", a[i]
            done = 1
        }' "$rc.bak" > "$rc"
fi
echo "Done. Open XScreenSaver's settings and pick \"Ops Console\" or \"QTerm Workstation\"."
echo "(Your previous ~/.xscreensaver was saved as ~/.xscreensaver.bak)"
