#!/bin/bash
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" &> /dev/null && pwd)
ROOT_DIR=$(cd "$SCRIPT_DIR/../.." &> /dev/null && pwd)

cd "$ROOT_DIR"
make clean && make && ./maelstrom/maelstrom test -w kafka --bin ./build/bin/single-node-kafka-style-log --node-count 1 --concurrency 2n --time-limit 20 --rate 1000
