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
    if (_state.alreadyHaveMessage(message))
    {
      return;
    }
    _state.addMessage(message);

    boost::json::object broadcastBody;
    broadcastBody["type"] = "broadcast-receiver";
    broadcastBody["message"] = message;
    node.sendToPeers(broadcastBody);
  }

private:
  BroadcastState &_state;
};
