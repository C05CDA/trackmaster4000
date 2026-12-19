#!/bin/sh
set -eu
em++ -std=c++17 -O3 -fexceptions -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=2097152 -sENVIRONMENT=worker -sSINGLE_FILE=1 -sMODULARIZE=1 -sEXPORT_NAME=DriftModule -sEXPORTED_RUNTIME_METHODS=FS engine/web.cpp engine/decode.cpp -o module.js
python3 assemble.py
