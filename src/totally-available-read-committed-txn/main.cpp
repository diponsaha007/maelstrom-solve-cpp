#include "key-value-store.cpp"
#include "txn_handler.cpp"

int main()
{
  Node node;
  KeyValueStore store;

  BackgroundSync backgroundSync(node, store, std::chrono::milliseconds(100));

  node.registerMessageHandler(std::make_unique<TxnHandler>(store));
  node.registerMessageHandler(std::make_unique<InternalSyncHandler>(store));
  node.registerMessageHandler(std::make_unique<InternalSyncOkHandler>(store));

  node.run();
  return 0;
}
