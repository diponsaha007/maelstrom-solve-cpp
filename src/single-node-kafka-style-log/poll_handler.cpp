#pragma once
#include "maelstrom.h"
#include "log_state.cpp"

class PollHandler : public MessageHandler
{
public:
  PollHandler(LogStateManager &state) : _state(state) {}
  std::string name() const final { return "poll"; }

  void handle(Node &node, const Message &request) final
  {
    auto keyOffsets = request.getBody().at("offsets").as_object();
    std::vector<std::pair<std::string, int32_t>> keysAndOffsets;
    for (const auto &keyOffset : keyOffsets)
    {
      keysAndOffsets.emplace_back(keyOffset.key_c_str(), keyOffset.value().as_int64());
    }
    auto results = _state.getMessagesSince(keysAndOffsets);

    auto jsonResults = boost::json::object();
    for (const auto &result : results)
    {
      auto key = result.first;
      auto messages = result.second;
      auto jsonMessages = boost::json::array();
      for (const auto &message : messages)
      {
        auto jsonMessage = boost::json::array();
        jsonMessage.push_back(message.first);
        jsonMessage.push_back(message.second);
        jsonMessages.push_back(jsonMessage);
      }
      jsonResults[key] = jsonMessages;
    }

    boost::json::object responseBody;
    responseBody["type"] = "poll_ok";
    responseBody["msgs"] = jsonResults;

    node.reply(request, responseBody);
  }

private:
  LogStateManager &_state;
};
