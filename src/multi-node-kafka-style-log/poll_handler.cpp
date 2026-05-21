#pragma once
#include "maelstrom.h"
#include <set>
#include "log_state.cpp"

boost::json::object getPollResultsToJson(const std::map<std::string, std::vector<std::pair<int32_t, int32_t>>> results)
{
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
  return jsonResults;
}

class PollHandler : public MessageHandler
{
public:
  PollHandler(LogStateManager &logState) : _logState(logState) {}
  std::string name() const final { return "poll"; }

  void handle(Node &node, const Message &request) final
  {
    auto keyOffsets = request.getBody().at("offsets").as_object();
    std::vector<std::pair<std::string, int32_t>> keysAndOffsets;
    for (const auto &keyOffset : keyOffsets)
    {
      keysAndOffsets.emplace_back(keyOffset.key_c_str(), keyOffset.value().as_int64());
    }

    std::set<std::string> leadersForKeys;
    for (const auto &keyAndOffset : keysAndOffsets)
    {
      const auto &key = keyAndOffset.first;
      std::string leader = getKeyLeader(node.peerIds(), key);
      leadersForKeys.insert(leader);
    }

    leadersForKeys.erase(node.nodeId());
    if (!leadersForKeys.empty())
    {
      assert(leadersForKeys.size() == 1); // There's only two nodes in the system.
      auto otherLeader = *leadersForKeys.begin();
      auto msgId = request.getMsgId().value_or(-1);

      boost::json::object forwardRequestBody;
      forwardRequestBody["type"] = "poll_forward";
      forwardRequestBody["offsets"] = keyOffsets;
      forwardRequestBody["forward_original_sender"] = request.getSender();
      forwardRequestBody["forward_msg_id"] = msgId;

      node.sendToPeer(otherLeader, forwardRequestBody);
    }
    else
    {
      auto results = _logState.getMessagesSince(keysAndOffsets);
      auto jsonResults = getPollResultsToJson(results);

      boost::json::object responseBody;
      responseBody["type"] = "poll_ok";
      responseBody["msgs"] = jsonResults;

      node.reply(request, responseBody);
    }
  }

private:
  LogStateManager &_logState;
};

class PollForwardHandler : public MessageHandler
{
public:
  PollForwardHandler(LogStateManager &logState) : _logState(logState) {}
  std::string name() const final { return "poll_forward"; }

  void handle(Node &node, const Message &request) final
  {
    auto keyOffsets = request.getBody().at("offsets").as_object();
    std::vector<std::pair<std::string, int32_t>> keysAndOffsets;
    for (const auto &keyOffset : keyOffsets)
    {
      keysAndOffsets.emplace_back(keyOffset.key_c_str(), keyOffset.value().as_int64());
    }
    std::vector<std::pair<std::string, int32_t>> filteredKeysAndOffsets;
    for (const auto &keyAndOffset : keysAndOffsets)
    {
      const auto &key = keyAndOffset.first;
      std::string leader = getKeyLeader(node.peerIds(), key);
      if (leader == node.nodeId())
      {
        filteredKeysAndOffsets.push_back(keyAndOffset);
      }
    }

    auto results = _logState.getMessagesSince(filteredKeysAndOffsets);

    auto jsonResults = getPollResultsToJson(results);

    boost::json::object responseBody;
    responseBody["type"] = "poll_forward_ok";
    responseBody["msgs"] = jsonResults;
    responseBody["offsets"] = keyOffsets;
    responseBody["forward_original_sender"] = request.getBody().at("forward_original_sender").as_string();
    responseBody["forward_msg_id"] = request.getBody().at("forward_msg_id").as_int64();

    node.reply(request, responseBody);
  }

private:
  LogStateManager &_logState;
};

class PollForwardOkHandler : public MessageHandler
{
public:
  PollForwardOkHandler(LogStateManager &logState) : _logState(logState) {}
  std::string name() const final { return "poll_forward_ok"; }

  void handle(Node &node, const Message &request) final
  {
    auto keyOffsets = request.getBody().at("offsets").as_object();
    auto originalSender = request.getBody().at("forward_original_sender").as_string().c_str();
    auto forwardMsgId = request.getBody().at("forward_msg_id").as_int64();
    auto jsonResultsOfOtherLeader = request.getBody().at("msgs").as_object();

    std::vector<std::pair<std::string, int32_t>> filteredKeysAndOffsets;
    for (const auto &keyOffset : keyOffsets)
    {
      if (getKeyLeader(node.peerIds(), keyOffset.key_c_str()) == node.nodeId())
      {
        filteredKeysAndOffsets.emplace_back(keyOffset.key_c_str(), keyOffset.value().as_int64());
      }
    }

    auto results = _logState.getMessagesSince(filteredKeysAndOffsets);
    auto jsonResultsOfThisLeader = getPollResultsToJson(results);

    // Merge the results from this leader and the other leader.
    for (const auto &keyAndMessages : jsonResultsOfOtherLeader)
    {
      const auto &key = keyAndMessages.key_c_str();
      const auto &messages = keyAndMessages.value().as_array();
      jsonResultsOfThisLeader[key] = messages;
    }

    boost::json::object responseBody;
    responseBody["type"] = "poll_ok";
    responseBody["msgs"] = jsonResultsOfThisLeader;
    responseBody["in_reply_to"] = forwardMsgId;

    node.sendToClient(originalSender, responseBody);
  }

private:
  LogStateManager &_logState;
};