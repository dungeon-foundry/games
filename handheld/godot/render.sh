#!/bin/bash
# Build and sync must agree on every byte of the launcher.
set -eu
title=$1
hash=$2
game=$(echo "${title// /}" | tr 'A-Z' 'a-z')
# Printed X is SDL Y on the stock pad. Keep Quiver's two-button map intact.
case $title in
    'Cairn Key') filter='' ;;
    'Quiver Deep') filter='/^y = x$/d' ;;
    *) exit 1 ;;
esac
sed -e "$filter" -e "s/@sha256@/$hash/;s/@game@/$game/g;s/@title@/$title/;s/@pack@/${title// /}/" "$(dirname "$0")/launcher.sh"
