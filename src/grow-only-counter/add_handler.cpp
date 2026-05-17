#pragma once
#include <random>
#include "maelstrom.h"
#include "add_state.cpp"

int32_t generateRandomMessageId()
{
  static std::mt19937 rng(std::random_device{}());
  static std::uniform_int_distribution<int32_t> dist(1, std::numeric_limits<int32_t>::max());
  return dist(rng);
}

class AddHandler : public MessageHandler
{
public:
  AddHandler(AddState &state) : _state(state) {}
  std::string name() const final { return "add"; }

  void handle(Node &node, const Message &request) final
  {
    auto delta = request.getBody().at("delta").as_int64();

    // We need to generate random message IDs since the message IDs from the client may not be unique across different nodes
    auto msgId = generateRandomMessageId();
    
    _state.addDelta(msgId, delta);

    for (const auto &peerId : node.peerIds())
    {
      _state.addToPeer(peerId, msgId, delta);
    }

    boost::json::object responseBody;
    responseBody["type"] = "add_ok";
    node.reply(request, responseBody);
  }

private:
  AddState &_state;
};
