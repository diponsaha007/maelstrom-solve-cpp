#include "key-value-store.cpp"
#include "txn_handler.cpp"

int main()
{
  Node node;
  KeyValueStore store;
  node.registerMessageHandler(std::make_unique<TxnHandler>(store));

  node.run();
  return 0;
}
