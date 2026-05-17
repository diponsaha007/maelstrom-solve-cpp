#!/bin/bash
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" &> /dev/null && pwd)
ROOT_DIR=$(cd "$SCRIPT_DIR/../.." &> /dev/null && pwd)

cd "$ROOT_DIR"
make clean && make && ./maelstrom/maelstrom test -w broadcast --bin ./build/bin/fault-tolerant-broadcast --node-count 5 --time-limit 20 --rate 10 --nemesis partition
