#!/bin/sh
# uso: pc/probar.sh <carpeta tests del apuntador, donde esta gas_server.js>
set -e
cd "$(dirname "$0")/.."; T=$(mktemp -d); G=$1
CF="-g -fsanitize=address,undefined -Wall -Wextra -DHOY_FIJO -Iinclude"
gcc $CF -o $T/datos pc/datos_test.c source/datos.c source/sinc.c source/hoja.c source/red.c source/cJSON.c -lcurl -lm
mkdir $T/sd; echo '{"sync":{"url":"http://127.0.0.1:18090/exec","token":"secreto"}}' > $T/sd/config.json
(cd "$G" && exec node gas_server.js 18090 >/dev/null) & P=$!; trap "kill $P" EXIT; sleep 1
python3 - "$G/../device" > $T/prime.csv <<'P'
import sys; sys.path.insert(0, sys.argv[1]); import prime
for e in ("Press", "Remo bajo"):
    for s in range(1, 6):
        for k in range(1, 90):
            r = prime.prime_split(s, k*2.5, e); print(f"{e};{s};{k*2.5};{r['mid']};{r['top']}")
P
ASAN_OPTIONS=detect_leaks=0 $T/datos $T/sd $T/prime.csv
