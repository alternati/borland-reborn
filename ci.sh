#!/bin/bash
# One part of the decompiler's checks, from an encrypted package. Nothing of the package is printed: only counts and exit codes.
#   CI_KEY=... ci.sh open PACKAGE.age     the only step that has the key; it goes to age on its standard input
#   ci.sh run PART                        the package's own script
#   ci.sh close RECIPIENT OUT.age         the results, encrypted for the owner; then everything opened is deleted
#   ci.sh wipe                            deletes it, whatever happened before
set -uo pipefail; umask 077; D=/home/juez
case ${1:-} in
open)
  [ -n "${CI_KEY:-}" ] || { echo "no key"; exit 1; }
  sudo mkdir -p $D && sudo chown "$(id -u):$(id -g)" $D && chmod 700 $D || exit 1
  printf '%s\n' "$CI_KEY" | age -d -i - "$2" 2>/dev/null | tar -xzf - -C $D 2>/dev/null || { echo "the package does not open"; exit 1; }
  unset CI_KEY; cd $D && sha256sum -c --quiet SHA256SUMS >/dev/null 2>&1 || { echo "a file is not as packed"; exit 1; }
  echo "opened: $(wc -l < SHA256SUMS) files as packed";;
run)
  [ -z "${CI_KEY:-}" ] || { echo "the key must not be here"; exit 1; }
  cd $D || exit 1; mkdir -p r; s=$(date +%s); bash juez/trozo.sh "$2" "$(cat base.txt)" > r/salida.txt 2>&1; e=$?
  echo "part $2: exit $e, $(($(date +%s) - s)) s"; exit $e;;
close)
  [ -d $D/r ] || { echo "nothing to close"; exit 1; }
  tar -C $D -czf - r 2>/dev/null | age -r "$2" -o "$3" 2>/dev/null; e=$?; sudo rm -rf $D; echo "closed: exit $e, $(stat -c %s "$3" 2>/dev/null || echo 0) bytes"; exit $e;;
wipe) sudo rm -rf $D; [ ! -e $D ] && echo "wiped";;
*) sed -n 2,6p "$0"; exit 2;; esac
