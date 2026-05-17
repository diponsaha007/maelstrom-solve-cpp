#include "broadcast_state.cpp"
#include "broadcast_handler.cpp"
#include "read_handler.cpp"
#include "topology_handler.cpp"
#include "broadcast_receiver_handler.cpp"

int main() {
  Node node;
  BroadcastState state;
  node.registerMessageHandler(std::make_unique<BroadcastHandler>(state));
  node.registerMessageHandler(std::make_unique<BroadcastReceiverHandler>(state));
  node.registerMessageHandler(std::make_unique<ReadHandler>(state));
  node.registerMessageHandler(std::make_unique<TopologyHandler>());
  node.run();
  return 0;
}
