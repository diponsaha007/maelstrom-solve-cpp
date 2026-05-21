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
    std::vector<std::pair<std::string, int32_t>> myKeysAndOffsets;
    std::vector<std::pair<std::string, int32_t>> otherNodesKeysAndOffsets;
    std::string otherNodeId;
    for (const auto &keyOffset : keyOffsets)
    {
      auto leaderId = getKeyLeader(node.peerIds(), keyOffset.key_c_str());
      if (leaderId == node.nodeId())
      {
        myKeysAndOffsets.emplace_back(keyOffset.key_c_str(), keyOffset.value().as_int64());
      }
      else
      {
        otherNodeId = leaderId;
        otherNodesKeysAndOffsets.emplace_back(keyOffset.key_c_str(), keyOffset.value().as_int64());
      }
    }
    _state.commitOffset(myKeysAndOffsets);

    if (!otherNodesKeysAndOffsets.empty())
    {
      boost::json::object forwardRequestBody;
      forwardRequestBody["type"] = "commit_offsets_forward";
      auto jsonOffsets = boost::json::object();
      for (const auto &keyOffset : otherNodesKeysAndOffsets)
      {
        jsonOffsets[keyOffset.first] = keyOffset.second;
      }
      forwardRequestBody["offsets"] = jsonOffsets;

      node.sendToPeer(otherNodeId, forwardRequestBody);
    }

    boost::json::object responseBody;
    responseBody["type"] = "commit_offsets_ok";
    node.reply(request, responseBody);
  }

private:
  LogStateManager &_state;
};

class CommitOffsetsForwardHandler : public MessageHandler
{
public:
  CommitOffsetsForwardHandler(LogStateManager &state) : _state(state) {}
  std::string name() const final { return "commit_offsets_forward"; }

  void handle(Node &node, const Message &request) final
  {
    auto keyOffsets = request.getBody().at("offsets").as_object();
    std::vector<std::pair<std::string, int32_t>> keysAndOffsets;
    for (const auto &keyOffset : keyOffsets)
    {
      auto leaderId = getKeyLeader(node.peerIds(), keyOffset.key_c_str());
      if (leaderId == node.nodeId())
      {
        keysAndOffsets.emplace_back(keyOffset.key_c_str(), keyOffset.value().as_int64());
      }
    }
    _state.commitOffset(keysAndOffsets);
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
    auto keys = request.getBody().at("keys").as_array();
    std::vector<std::string> myKeys;
    std::vector<std::string> otherNodesKeys;
    std::string otherNodeId;
    for (const auto &keyValue : keys)
    {
      auto key = keyValue.as_string().c_str();
      auto leaderId = getKeyLeader(node.peerIds(), key);
      if (leaderId == node.nodeId())
      {
        myKeys.push_back(key);
      }
      else
      {
        otherNodeId = leaderId;
        otherNodesKeys.push_back(key);
      }
    }

    if (otherNodesKeys.empty())
    {
      auto results = _state.listCommittedOffsets(myKeys);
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
    else
    {
      boost::json::object forwardRequestBody;
      forwardRequestBody["type"] = "list_committed_offsets_forward";
      forwardRequestBody["keys"] = keys;
      forwardRequestBody["forward_original_msg_id"] = request.getMsgId().value_or(-1);
      forwardRequestBody["forward_original_sender"] = request.getSender();

      node.sendToPeer(otherNodeId, forwardRequestBody);
    }
  }

private:
  LogStateManager &_state;
};

class ListCommittedOffsetsForwardHandler : public MessageHandler
{
public:
  ListCommittedOffsetsForwardHandler(LogStateManager &state) : _state(state) {}
  std::string name() const final { return "list_committed_offsets_forward"; }

  void handle(Node &node, const Message &request) final
  {
    auto keys = request.getBody().at("keys").as_array();
    std::vector<std::string> keysVec;
    for (const auto &keyValue : keys)
    {
      auto key = keyValue.as_string().c_str();
      auto leaderId = getKeyLeader(node.peerIds(), key);
      if (leaderId != node.nodeId())
      {
        continue;
      }
      keysVec.push_back(key);
    }
    auto results = _state.listCommittedOffsets(keysVec);
    auto jsonResults = boost::json::object();
    for (const auto &result : results)
    {
      auto key = result.first;
      auto offset = result.second;
      jsonResults[key] = offset;
    }

    boost::json::object responseBody;
    responseBody["type"] = "list_committed_offsets_forward_ok";
    responseBody["keys"] = keys;
    responseBody["offsets"] = jsonResults;
    responseBody["forward_original_msg_id"] = request.getBody().at("forward_original_msg_id").as_int64();
    responseBody["forward_original_sender"] = request.getBody().at("forward_original_sender").as_string();

    node.reply(request, responseBody);
  }

private:
  LogStateManager &_state;
};

class ListCommittedOffsetsForwardOkHandler : public MessageHandler
{
public:
  ListCommittedOffsetsForwardOkHandler(LogStateManager &state) : _state(state) {}
  std::string name() const final { return "list_committed_offsets_forward_ok"; }

  void handle(Node &node, const Message &request) final
  {
    auto otherOffsets = request.getBody().at("offsets").as_object();
    auto keys = request.getBody().at("keys").as_array();

    std::vector<std::pair<std::string, int32_t>> keysAndOffsets;
    std::vector<std::string> myKeys;
    for (const auto &keyValue : keys)
    {
      auto key = keyValue.as_string().c_str();
      auto leaderId = getKeyLeader(node.peerIds(), key);
      if (leaderId == node.nodeId())
      {
        myKeys.push_back(key);
      }
      else
      {
        if (otherOffsets.contains(key))
        {
          auto offset = otherOffsets.at(key).as_int64();
          keysAndOffsets.emplace_back(key, offset);
        }
      }
    }
    auto results = _state.listCommittedOffsets(myKeys);
    auto jsonResults = boost::json::object();
    for (const auto &result : results)
    {
      auto key = result.first;
      auto offset = result.second;
      jsonResults[key] = offset;
    }
    for (const auto &keyAndOffset : keysAndOffsets)
    {
      auto key = keyAndOffset.first;
      auto offset = keyAndOffset.second;
      jsonResults[key] = offset;
    }

    boost::json::object responseBody;
    responseBody["type"] = "list_committed_offsets_ok";
    responseBody["offsets"] = jsonResults;
    responseBody["in_reply_to"] = request.getBody().at("forward_original_msg_id").as_int64();
    auto originalSender = request.getBody().at("forward_original_sender").as_string().c_str();
    node.sendToClient(originalSender, responseBody);
  }

private:
  LogStateManager &_state;
};
