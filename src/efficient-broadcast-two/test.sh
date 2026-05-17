#!/bin/bash
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" &> /dev/null && pwd)
ROOT_DIR=$(cd "$SCRIPT_DIR/../.." &> /dev/null && pwd)

cd "$ROOT_DIR"
make clean && make && ./maelstrom/maelstrom test -w broadcast --bin ./build/bin/efficient-broadcast-two --node-count 25 --time-limit 20 --rate 100 --latency 100

