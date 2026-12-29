#!/bin/sh
# Construit la page d'essai des styles dans $1. Demande emscripten (emcc) dans le PATH.
set -e
cd "$(dirname "$0")"
mkdir -p "$1/modeles"
emcc -std=c++20 -O2 -sWASM=0 -sENVIRONMENT=web -sEXPORTED_RUNTIME_METHODS=ccall,HEAPF32 -sMODULARIZE -sEXPORT_NAME=ArcAnim \
	pont.cpp ../../Source/Arcanes/ArcHeroPose.cpp -o "$1/anim.js"
cp index.html jeu.js "$1/"
for h in guerrier mage clerc archer necromancien musicien gobelin; do cp ../../Art/personnages/$h.glb "$1/modeles/"; done
cp ../../Art/butin/coffre.glb ../../Art/decor/mur.glb ../../Art/decor/caisse.glb ../../Art/decor/brasero.glb ../../Art/decor/tonneaux.glb "$1/modeles/"
