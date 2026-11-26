#!/bin/bash
# Testy vystupu prekladace IFJ26: preklad -> interpret IFJcode26 -> porovnani vystupu
# Pouziti: ./tests/run_output_tests.sh [prekladac] [interpret]
#   napr. ./tests/run_output_tests.sh ./compiler ./ic26int-linux-x86_64
# [AI] Skript a testovaci programy vygenerovany s pomoci Claude (Anthropic),
#      prompt: "napis testy vystupu pro generator IFJ26 a skript, ktery je prelozi,
#      spusti v interpretu a porovna vystup s ocekavanym"
#      (oficialni_* jsou ukazky z IFJ26_examples od vyucujicich)

COMPILER=${1:-./compiler}
INTERPRET=${2:-./ic26int-linux-x86_64}
DIR=$(dirname "$0")/vystup
TMP=$(mktemp -d)
pass=0
fail=0

for test in "$DIR"/*.ifj; do
    name=$(basename "$test" .ifj)
    input="$DIR/$name.in"
    [ -f "$input" ] || input=/dev/null

    if ! "$COMPILER" < "$test" > "$TMP/$name.code" 2> "$TMP/$name.err"; then
        fail=$((fail + 1))
        echo "FAIL $name: preklad skoncil kodem $? ($(head -1 "$TMP/$name.err"))"
        continue
    fi

    "$INTERPRET" "$TMP/$name.code" < "$input" > "$TMP/$name.got" 2> "$TMP/$name.ierr"
    if diff -q "$TMP/$name.got" "$DIR/$name.out" > /dev/null; then
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
        echo "FAIL $name: vystup se lisi"
        echo "  ocekavano: $(head -c 80 "$DIR/$name.out" | tr '\n' '|')"
        echo "  vraceno:   $(head -c 80 "$TMP/$name.got" | tr '\n' '|')"
    fi
done

rm -rf "$TMP"
echo "Uspesne: $pass, neuspesne: $fail"
[ "$fail" = 0 ]
