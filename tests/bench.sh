#!/bin/sh
# Banc de mesure (3.32) :
#   ./bench.sh equiv ROM          état du jeu relevé à chaque trame logique
#                                 (6 parties ordinateur contre ordinateur) :
#                                 une optimisation doit donner les mêmes
#                                 empreintes avant et après
#   ./bench.sh profil ROM [SURF]  double en perspective : images rattrapées,
#                                 cycles par fonction (moyenne, images lourdes)
cd "$(dirname "$0")"
n=$(grep -n "^if (sec(" emu_test.mjs | head -1 | cut -d: -f1)
export BENCH_HEAD="$PWD/_bench_head_$$.mjs"   # (un fichier par processus : bancs en parallèle)
head -$((n - 1)) emu_test.mjs > "$BENCH_HEAD"
echo "export { boot, toMenu, setOpts, MODE, scr, SS, app, AS, runUntil, allCpu };" >> "$BENCH_HEAD"
what=$1; shift
node "$what.mjs" "$@"
r=$?
rm -f "$BENCH_HEAD"
exit $r
