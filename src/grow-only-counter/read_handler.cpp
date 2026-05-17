#pragma once
#include "maelstrom.h"
#include "add_state.cpp"

class ReadHandler : public MessageHandler
{
public:
  ReadHandler(AddState &state) : _state(state) {}
  std::string name() const final { return "read"; }

  void handle(Node &node, const Message &request) final
  {
    boost::json::object responseBody;
    responseBody["type"] = "read_ok";
    responseBody["value"] = _state.getSum();

    node.reply(request, responseBody);
  }

private:
  AddState &_state;
};
