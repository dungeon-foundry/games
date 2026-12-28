#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
work=$(mktemp -d "$PWD/build/Space Check.XXXXXX")
game="$work/A Different Parent/pocket-digger"
mkdir -p "$game"
cp -R .gitignore src packaging tests build.sh package.sh README.md PLAY.md LICENSE SDL3-LICENSE.txt "$game/"
(
  cd "$game"
  test ! -e dist && test ! -e build && test ! -e evidence
  echo 'Started with source only in A Different Parent/pocket-digger'
  ./build.sh
  ./tests/check.sh
  ./tests/routes.sh
  ./tests/run.sh > evidence/replay.log
  tail -n 2 evidence/replay.log
  ./package.sh
  ./tests/unpack.sh
  echo 'PASS. Source-only build, tests, package, clean extraction and launch.'
)
