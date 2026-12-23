#!/bin/sh
# Tests the sketch on a PC (needs g++). With Python + Pillow it also draws the
# screen pages to test/out/screens.png.
set -e
cd "$(dirname "$0")"
mkdir -p out
g++ -std=c++17 -O2 -Wall -Ishim -o out/test test.cpp ../irrigation_controller/*.cpp
./out/test
python3 -c "import PIL" 2>/dev/null && python3 render.py || true
