#pragma once
#include "maelstrom.h"
#include "broadcast_state.cpp"

class BroadcastReceiverHandler : public MessageHandler
{
public:
  BroadcastReceiverHandler(BroadcastState &state) : _state(state) {}
  std::string name() const final { return "broadcast-receiver"; }

  void handle(Node &node, const Message &request) final
  {
    auto message = request.getBody().at("message").as_int64();
    _state.addMessage(message);
  }

private:
  BroadcastState &_state;
};
