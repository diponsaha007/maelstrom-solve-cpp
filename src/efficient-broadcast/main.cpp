#include "broadcast_state.cpp"
#include "broadcast_handler.cpp"
#include "read_handler.cpp"
#include "topology_handler.cpp"
#include "sync_manager.cpp"
#include "internal_communication.cpp"

int main()
{
  Node node;
  BroadcastState state;
  SyncManager syncManager(node, state, std::chrono::milliseconds(2000));
  node.registerMessageHandler(std::make_unique<BroadcastHandler>(state));
  node.registerMessageHandler(std::make_unique<ReadHandler>(state));
  node.registerMessageHandler(std::make_unique<TopologyHandler>());
  node.registerMessageHandler(std::make_unique<MessageReceiverHandler>(state));
  node.registerMessageHandler(std::make_unique<MessageReceiverOkHandler>(state));

  node.run();
  return 0;
}
