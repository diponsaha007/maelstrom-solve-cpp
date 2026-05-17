#!/bin/bash
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" &> /dev/null && pwd)
ROOT_DIR=$(cd "$SCRIPT_DIR/../.." &> /dev/null && pwd)

cd "$ROOT_DIR"
make clean && make && ./maelstrom/maelstrom test -w g-counter --bin ./build/bin/grow-only-counter --node-count 3 --rate 100 --time-limit 20 --nemesis partition
