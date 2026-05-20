#pragma once
#include <random>
#include "maelstrom.h"
#include "log_state.cpp"

class SendHandler : public MessageHandler
{
public:
  SendHandler(LogStateManager &state) : _state(state) {}
  std::string name() const final { return "send"; }

  void handle(Node &node, const Message &request) final
  {
    auto key = request.getBody().at("key").as_string().c_str();
    auto message = request.getBody().at("msg").as_int64();

    int32_t offset = _state.appendMessage(key, message);

    boost::json::object responseBody;
    responseBody["type"] = "send_ok";
    responseBody["offset"] = offset;

    node.reply(request, responseBody);
  }

private:
  LogStateManager &_state;
};
