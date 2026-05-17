#pragma once
#include "maelstrom.h"
#include "broadcast_state.cpp"

class ReadHandler : public MessageHandler
{
public:
  ReadHandler(BroadcastState &state) : _state(state) {}
  std::string name() const final { return "read"; }

  void handle(Node &node, const Message &request) final
  {
    auto messages = _state.getMessages();

    boost::json::object responseBody;
    responseBody["type"] = "read_ok";
    boost::json::array msgsArray;
    for (auto m : messages)
      msgsArray.push_back(m);
    responseBody["messages"] = msgsArray;

    node.reply(request, responseBody);
  }

private:
  BroadcastState &_state;
};
