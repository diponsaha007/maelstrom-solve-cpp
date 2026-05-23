#!/bin/bash
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" &> /dev/null && pwd)
ROOT_DIR=$(cd "$SCRIPT_DIR/../.." &> /dev/null && pwd)

cd "$ROOT_DIR"
make clean && make && ./maelstrom/maelstrom test -w txn-rw-register --bin ./build/bin/single-node-totally-available-txn --node-count 1 --time-limit 20 --rate 1000 --concurrency 2n --consistency-models read-uncommitted --availability total
