#include "add_state.cpp"
#include "add_handler.cpp"
#include "read_handler.cpp"
#include "sync_manager.cpp"
#include "internal_communication.cpp"

int main()
{
  Node node;
  AddState state;
  SyncManager syncManager(node, state, std::chrono::milliseconds(500));
  node.registerMessageHandler(std::make_unique<AddHandler>(state));
  node.registerMessageHandler(std::make_unique<ReadHandler>(state));
  node.registerMessageHandler(std::make_unique<InternalAddSyncHandler>(state));
  node.registerMessageHandler(std::make_unique<InternalAddSyncOkHandler>(state));

  node.run();
  return 0;
}
