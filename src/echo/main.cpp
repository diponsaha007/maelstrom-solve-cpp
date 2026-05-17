#include "echo_handler.cpp"

int main() {
  Node node;
  node.registerMessageHandler(std::make_unique<EchoHandler>());
  node.run();
  return 0;
}
