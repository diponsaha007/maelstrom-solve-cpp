#include "broadcast_state.cpp"
#include "broadcast_handler.cpp"
#include "read_handler.cpp"
#include "topology_handler.cpp"
#include "sync_manager.cpp"
#include "broadcast_receiver_handler.cpp"

int main()
{
  Node node;
  BroadcastState state;
  SyncManager syncManager(node, state, std::chrono::milliseconds(500));
  node.registerMessageHandler(std::make_unique<BroadcastHandler>(state));
  node.registerMessageHandler(std::make_unique<ReadHandler>(state));
  node.registerMessageHandler(std::make_unique<TopologyHandler>());
  node.registerMessageHandler(std::make_unique<BroadcastReceiverHandler>(state));
  node.registerMessageHandler(std::make_unique<SyncHandler>(state));
  node.registerMessageHandler(std::make_unique<SyncOkHandler>(state));

  node.run();
  return 0;
}
