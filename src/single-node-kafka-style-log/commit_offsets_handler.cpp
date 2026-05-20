#pragma once
#include "maelstrom.h"
#include "log_state.cpp"

class CommitOffsetsHandler : public MessageHandler
{
public:
  CommitOffsetsHandler(LogStateManager &state) : _state(state) {}
  std::string name() const final { return "commit_offsets"; }

  void handle(Node &node, const Message &request) final
  {
    auto keyOffsets = request.getBody().at("offsets").as_object();
    std::vector<std::pair<std::string, int32_t>> keysAndOffsets;
    for (const auto &keyOffset : keyOffsets)
    {
      keysAndOffsets.emplace_back(keyOffset.key_c_str(), keyOffset.value().as_int64());
    }
    _state.commitOffset(keysAndOffsets);

    boost::json::object responseBody;
    responseBody["type"] = "commit_offsets_ok";
    node.reply(request, responseBody);
  }

private:
  LogStateManager &_state;
};

class ListCommittedOffsetsHandler : public MessageHandler
{
public:
  ListCommittedOffsetsHandler(LogStateManager &state) : _state(state) {}
  std::string name() const final { return "list_committed_offsets"; }

  void handle(Node &node, const Message &request) final
  {
    auto keyOffsets = request.getBody().at("keys").as_object();
    std::vector<std::string> keys;
    for (const auto &keyOffset : keyOffsets)
    {
      keys.push_back(keyOffset.key_c_str());
    }
    auto results = _state.listCommittedOffsets(keys);
    auto jsonResults = boost::json::object();
    for (const auto &result : results)
    {
      auto key = result.first;
      auto offset = result.second;
      jsonResults[key] = offset;
    }

    boost::json::object responseBody;
    responseBody["type"] = "list_committed_offsets_ok";
    responseBody["offsets"] = jsonResults;

    node.reply(request, responseBody);
  }

private:
  LogStateManager &_state;
};