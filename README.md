# Maelstrom distributed systems challenges in C++17

This repository contains C++17 solutions for the Fly.io distributed systems challenges. These exercises involve implementing various distributed protocols from scratch, including partition-tolerant gossip networks, replicated counters, partitioned logs, and transactional key-value stores.

Testing and verification are handled by Jepsen's Maelstrom, a toy coordinator that runs the compiled node binaries, injects network faults like packet loss and partitions, and executes Jepsen model checkers to verify safety and liveness properties. To interface with Maelstrom's standard input/output protocol, this project features a lightweight, multithreaded C++ framework (`src/lib`) that processes messages concurrently using standard asynchronous dispatches and handles robust thread-safe output.

---

## Project architecture

The codebase is divided into the core framework and individual challenge implementations:

```
├── Makefile                    # build system
├── boost_1_91_0/               # Boost library
├── src/
│   ├── lib/                    # Core C++ Maelstrom library
│   │   ├── maelstrom.h         # Node and Message definitions
│   │   └── maelstrom.cpp       # Node and Message logic
│   │
│   # --- Challenges ---
│   ├── echo/                   # Challenge 1: Echo
│   ├── unique-id/              # Challenge 2: Unique ID Generator
│   │
│   ├── single-node-broadcast/  # Challenge 3a: Single-Node Broadcast
│   ├── multi-node-broadcast/   # Challenge 3b: Multi-Node Broadcast
│   ├── fault-tolerant-broadcast/# Challenge 3c: Partition-Resilient Gossip
│   ├── efficient-broadcast/    # Challenge 3d: Gossip Batching
│   ├── efficient-broadcast-two/# Challenge 3e: Maximum Efficiency Broadcast
│   │
│   ├── grow-only-counter/      # Challenge 4: Replicated G-Counter CRDT
│   │
│   ├── single-node-kafka-style-log/ # Challenge 5a: Single-Node Kafka Log
│   ├── multi-node-kafka-style-log/  # Challenge 5b-c: Key-Partitioned Federated Log
│   │
│   ├── single-node-totally-available-txn/    # Challenge 6a: Single-Node Transactions
│   ├── totally-available-read-uncommitted-txn/ # Challenge 6b: Eventual Read-Uncommitted Txns
│   └── totally-available-read-committed-txn/   # Challenge 6c: Eventual Read-Committed Txns
```

---

## Custom C++ Maelstrom framework

Maelstrom interacts with nodes by running them as subprocesses and passing JSON messages over stdin and stdout. This project uses a custom C++17 framework located in `src/lib` to handle this communication:

* Message represents a JSON packet. It uses the Boost.JSON library for parsing and serialization.
* Node handles the initial handshake (processing `init` and replying with `init_ok`) and dispatches incoming messages.
* To prevent blocking, Node processes message handlers concurrently using `std::async(std::launch::async, ...)`.
* Output operations to stdout and diagnostic logs to stderr are protected by mutexes to avoid corruption when multiple threads reply simultaneously.

### Message dispatch sequence

```mermaid
sequenceDiagram
    autonumber
    participant Maelstrom
    participant Node as "Node (Main Loop)"
    participant ThreadPool as "ThreadPool (std::async)"
    participant Handler as "Handler (MessageHandler)"

    Maelstrom->>Node: JSON message via stdin
    Node->>Node: Parse into Message (Boost.JSON)
    alt Message is "init"
        Node->>Node: Initialize Node ID & Peer IDs
        Node->>Maelstrom: Send "init_ok" reply via stdout
    else Custom Message Type
        Node->>ThreadPool: Dispatch handler asynchronously
        activate ThreadPool
        ThreadPool->>Handler: handle(Node, Message)
        activate Handler
        Handler->>Node: reply(...) / send(...)
        Node->>Maelstrom: JSON message via stdout (synchronized)
        deactivate Handler
        deactivate ThreadPool
    end
```

---

## High-level solutions for each challenge

### 1. Echo
Echo is the initial sanity check. It registers a handler that returns the client's request payload with the type changed to `echo_ok`.

### 2. Unique ID generator
This node generates globally unique 64-bit IDs under concurrent load. It uses `std::mt19937` seeded with `std::random_device` to generate IDs.

### 3. Broadcast
* Single-node and multi-node: Stores messages in a thread-safe `std::vector` protected by a mutex. The multi-node version immediately forwards new messages to all peers.
* Fault-tolerant: Implements a gossip protocol to handle network partitions. Each node queues unacknowledged messages for each peer. A background thread in `SyncManager` periodically sends these queued messages. The recipient replies with an acknowledgment to clear the sender's queue. To reduce duplicate traffic, when a node receives a message, it immediately records that the sender has acknowledged it.
* Efficient broadcast: Instead of forwarding client messages immediately, they are only queued in the pending state. The periodic background thread in `SyncManager` then batches all pending messages into a single packet, reducing the message count to meet network limits.

```mermaid
graph TD
    Client -->|1. broadcast| NodeA[Node A]
    NodeA -->|2. queue| StateA[(Pending Queue)]
    Sync[SyncManager Thread] -->|3. read| StateA
    Sync -->|4. batch gossip| NodeB[Node B]
    NodeB -->|5. merge| StateB[(Local State)]
    NodeB -->|6. ack| NodeA
    NodeA -->|7. evict| StateA
```

**Example execution flow:**
1. A client issues a `broadcast` request with a new value to **Node A**.
2. **Node A** saves the message locally and enqueues it as a pending update for all known peers in **State A**.
3. A background thread running **SyncManager** wakes up periodically and reads the pending update set.
4. **SyncManager** batches multiple pending updates together and sends an `internal-add-sync` request to **Node B**.
5. **Node B** receives the batch, merges any unseen message values into its own local state database, and responds with a confirmation.
6. The synchronization acknowledgment (`internal-add-sync_ok`) is returned back to **Node A**.
7. **Node A** processes the acknowledgment and evicts the successfully replicated updates from its pending queue.

### 4. Grow-only counter
This is a replicated grow-only counter (G-counter) implemented as a conflict-free replicated data type (CRDT) that operates without Maelstrom's sequential key-value service. When a node receives an add request, it generates a unique ID for the delta, registers it locally, and queues it. Nodes periodically exchange their list of delta IDs and values. The counter value is computed by summing all unique deltas.

### 5. Kafka-style log
* Single-node: Manages append-only logs for multiple keys in memory using a `std::deque`. Logs are trimmed when offsets are committed to save memory.
* Multi-node: Partitioned log where each key is assigned to a single leader node using a consistent hash function (`hash(key) % node_count`). When a node receives a request, it determines the leader node. If it is the leader, it processes the request locally. Otherwise, it forwards the request to the leader. For poll requests involving multiple keys, nodes query the respective leaders, merge the results, and reply to the client.

```mermaid
sequenceDiagram
    autonumber
    participant Client
    participant NodeA as Node A (Follower)
    participant NodeB as Node B (Leader for "key_x")

    Client->>NodeA: send(key: "key_x", msg: 42)
    NodeA->>NodeA: Determine Leader of "key_x" via hash("key_x") -> Node B
    NodeA->>NodeB: send_forward(key: "key_x", msg: 42)
    NodeB->>NodeB: Append to local log of "key_x" -> offset: 12
    NodeB->>NodeA: send_forward_ok(offset: 12)
    NodeA->>Client: send_ok(offset: 12)
```

### 6. Transactions
* Single-node: Executes transactions sequentially under a global lock to ensure serializability.
* Multi-node: Implements eventual transaction consistency using a Last-Write-Wins element set (LWW-Element-Set) key-value store. Each transaction write has a nanosecond-precision timestamp. Completed writes are applied locally and gossiped asynchronously using background sync threads. Reads resolve keys by returning the write with the highest timestamp. Transactions execute immediately without blocking, satisfying total availability.

---

## How to build and test

### Prerequisites
* **Compiler**: A C++17 compatible compiler (such as `g++` or `clang++`).
* **Build tools**: `make` for executing the compilation targets.
* **Runtime platform**: Java 11 or newer (required to run Jepsen's Maelstrom coordinator orchestrator).
* **Libraries & Services**:
  - **Boost**: Headers for `Boost.JSON`, `Boost.UUID`, and `Boost.Optional` (fully embedded out-of-the-box in the local `boost_1_91_0/` directory).
  - **Maelstrom Binary**: Pre-configured within the local `./maelstrom/` directory.

### Building the project
Compile the framework and all challenge binaries by running `make`:
```bash
make -j$(nproc)
```
The compiled binaries are placed in `build/bin/`.

### Running tests
Each challenge directory has a `test.sh` script that rebuilds the project and executes the corresponding Maelstrom test suite. For example, to test the fault-tolerant broadcast:
```bash
cd src/fault-tolerant-broadcast
./test.sh
```

To remove build artifacts, run:
```bash
make clean
```
