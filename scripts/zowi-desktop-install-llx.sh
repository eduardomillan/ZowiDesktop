#!/usr/bin/env bash
set -euo pipefail

usage() {
    echo "Usage: $0 [--help]"
    echo "Install Zowi Desktop on LliureX 23 or 25 using the EduTicTac repository."
}

if [[ ${1:-} == "--help" || ${1:-} == "-h" ]]; then
    usage
    exit 0
fi
if (( $# != 0 )); then
    usage >&2
    exit 2
fi

die() { echo "Error: $*" >&2; exit 1; }

command -v lliurex-version >/dev/null || die "LliureX is required (lliurex-version not found)."
version=$(lliurex-version -n) || die "Could not determine the LliureX version."
case "$version" in
    23|23.*) codename=jammy; suite=stable ;;
    25|25.*) codename=noble; suite=zowi-noble ;;
    *) die "Unsupported LliureX version: $version (only 23 and 25 are supported)." ;;
esac
[[ $(dpkg --print-architecture) == amd64 ]] || die "Only amd64 is supported."
command -v repoman-cli >/dev/null || die "RepoMan is required to enable Ubuntu repositories."

if (( EUID == 0 )); then
    admin=()
else
    command -v sudo >/dev/null || die "sudo is required."
    admin=(sudo)
fi

echo "LliureX $version detected; using the $codename package."
echo "Enabling Ubuntu repositories with RepoMan..."
if ! repoman-cli -u; then
    "${admin[@]}" repoman-cli -y -e "Ubuntu $codename"
    repoman-cli -u || die "Ubuntu repositories could not be enabled."
fi

if ! command -v curl >/dev/null || ! command -v gpg >/dev/null; then
    "${admin[@]}" apt-get update
    "${admin[@]}" apt-get install -y curl gnupg
fi

tmpdir=$(mktemp -d)
chmod 755 "$tmpdir"
cleanup() {
    local file
    for file in "$tmpdir"/zowi-desktop_*.deb; do
        [[ ! -e $file ]] || rm -f -- "$file"
    done
    rm -f -- "$tmpdir/key.gpg" "$tmpdir/stable.list" "$tmpdir/noble.list"
    rmdir -- "$tmpdir"
}
trap cleanup EXIT

curl -fsSL https://packages.edutictac.es/edutictac-archive-keyring.gpg -o "$tmpdir/key.gpg"
fingerprints=$(gpg --batch --show-keys --with-colons "$tmpdir/key.gpg" |
    awk -F: '$1 == "pub" { pubs++ } $1 == "fpr" && !fingerprint { fingerprint = $10 } END { if (pubs == 1) print fingerprint }')
[[ $fingerprints == 50328229CEB7D63B45A2192C85DBA563A93A03BB ]] ||
    die "The EduTicTac signing key has an unexpected fingerprint."

printf '%s\n' 'deb [arch=amd64 signed-by=/usr/share/keyrings/edutictac.gpg] https://packages.edutictac.es stable main' > "$tmpdir/stable.list"
printf '%s\n' 'deb [arch=amd64 signed-by=/usr/share/keyrings/edutictac.gpg] https://packages.edutictac.es zowi-noble main' > "$tmpdir/noble.list"
stable_list=/etc/apt/sources.list.d/edutictac.list
noble_list=/etc/apt/sources.list.d/edutictac-zowi-noble.list
for entry in "$tmpdir/stable.list:$stable_list" "$tmpdir/noble.list:$noble_list"; do
    source_file=${entry%%:*}
    target_file=${entry#*:}
    if [[ -e $target_file ]] && ! cmp -s "$source_file" "$target_file"; then
        die "$target_file already exists with different contents; review it before continuing."
    fi
done
if [[ $codename == jammy && -e $noble_list ]]; then
    die "The incompatible zowi-noble channel is enabled; disable it before continuing."
fi

"${admin[@]}" install -m 0644 "$tmpdir/key.gpg" /usr/share/keyrings/edutictac.gpg
[[ -e $stable_list ]] || "${admin[@]}" install -m 0644 "$tmpdir/stable.list" "$stable_list"
if [[ $codename == noble && ! -e $noble_list ]]; then
    "${admin[@]}" install -m 0644 "$tmpdir/noble.list" "$noble_list"
fi

if [[ $(dpkg-query -W -f='${db:Status-Abbrev}' lliurex-robotics 2>/dev/null || true) == "ii " ]]; then
    echo "LliureX Robotics is installed."
else
    echo "LliureX Robotics is not installed. Install it separately using Zero Center or LliureX Store for USB access."
fi

"${admin[@]}" apt-get update
echo "Downloading zowi-desktop from EduTicTac ($suite)..."
(
    cd "$tmpdir"
    apt-get download "zowi-desktop/$suite"
)
shopt -s nullglob
debs=("$tmpdir"/zowi-desktop_*.deb)
(( ${#debs[@]} == 1 )) || die "Expected exactly one downloaded zowi-desktop package."
deb_file=${debs[0]}
[[ $(dpkg-deb -f "$deb_file" Package) == zowi-desktop ]] || die "Unexpected package name."
[[ $(dpkg-deb -f "$deb_file" Architecture) == amd64 ]] || die "Unexpected package architecture."
deb_version=$(dpkg-deb -f "$deb_file" Version)
[[ $deb_version == *+"$codename" ]] || die "Package version $deb_version does not match $codename."
"${admin[@]}" apt-get install -y --no-install-recommends "$deb_file"
echo "Zowi Desktop $deb_version installed."
