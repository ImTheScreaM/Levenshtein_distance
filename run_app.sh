#!/bin/sh
cd "$(dirname "$0")"
[ -f build/libedit_distance.so ] || [ -f build/libedit_distance.dylib ] || make shared
exec python3 app/gui.py
