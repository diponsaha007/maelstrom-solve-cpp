#include "unique_id_handler.cpp"

int main() {
  Node node;
  node.registerMessageHandler(std::make_unique<UniqueIdHandler>());
  node.run();
  return 0;
}
