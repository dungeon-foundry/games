#!/bin/bash
set -e
cd "$(dirname "$0")/../../.."
exec /bin/bash handheld/godot/build.sh 'Quiver Deep'
