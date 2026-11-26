#!/bin/bash
# Spouštění testů překladače IFJ26 (kontrola návratového kódu)
# Použití: ./tests/run_tests.sh [cesta_k_prekladaci]
# [AI] Skript a testovací vstupy vygenerovány s pomocí Claude (Anthropic),
#      prompt: "napiš testy semantiky a vyrazu pro IFJ26 a skript, ktery kontroluje navratovy kod"

COMPILER=${1:-./compiler}
DIR=$(dirname "$0")
pass=0
fail=0

for test in "$DIR"/*/*.ifj; do
    [ -f "${test%.ifj}.code" ] || continue
    expected=$(cat "${test%.ifj}.code")
    "$COMPILER" < "$test" > /dev/null 2>&1
    got=$?

    if [ "$got" = "$expected" ]; then
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
        echo "FAIL ${test#$DIR/}: ocekavano $expected, vraceno $got"
    fi
done

echo "Uspesne: $pass, neuspesne: $fail"
[ "$fail" = 0 ]
