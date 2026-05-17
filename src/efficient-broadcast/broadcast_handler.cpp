#pragma once
#include "maelstrom.h"
#include "broadcast_state.cpp"

class BroadcastHandler : public MessageHandler
{
public:
  BroadcastHandler(BroadcastState &state) : _state(state) {}
  std::string name() const final { return "broadcast"; }

  void handle(Node &node, const Message &request) final
  {
    auto message = request.getBody().at("message").as_int64();
    _state.addMessage(message);

    for (const auto &peerId : node.peerIds())
    {
      _state.addToPeer(peerId, message);
    }

    boost::json::object responseBody;
    responseBody["type"] = "broadcast_ok";
    node.reply(request, responseBody);

    boost::json::object broadcastBody;
    broadcastBody["type"] = "message-receiver";
    broadcastBody["messages"] = boost::json::array({message});
    node.sendToPeers(broadcastBody);
  }

private:
  BroadcastState &_state;
};
