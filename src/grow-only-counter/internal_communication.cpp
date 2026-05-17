#pragma once
#include "maelstrom.h"
#include "add_state.cpp"

class InternalAddSyncHandler : public MessageHandler
{
public:
  InternalAddSyncHandler(AddState &state) : _state(state) {}
  std::string name() const final { return "internal-add-sync"; }

  void handle(Node &node, const Message &request) final
  {
    auto pendingMsgIds = request.getBody().at("pending-msg-ids").as_array();
    auto pendingDeltas = request.getBody().at("pending-deltas").as_array();
    std::vector<std::pair<int32_t, int32_t>> messages;
    for (size_t i = 0; i < pendingMsgIds.size(); ++i)
    {
      int32_t msgId = pendingMsgIds[i].as_int64();
      int32_t delta = pendingDeltas[i].as_int64();
      messages.emplace_back(msgId, delta);
    }

    boost::json::object ackResponseBody;
    ackResponseBody["type"] = "internal-add-sync_ok";
    ackResponseBody["pending-msg-ids"] = boost::json::array(pendingMsgIds.begin(), pendingMsgIds.end());
    ackResponseBody["pending-deltas"] = boost::json::array(pendingDeltas.begin(), pendingDeltas.end());
    node.reply(request, ackResponseBody);

    for (const auto &[msgId, delta] : messages)
    {
      _state.addDelta(msgId, delta);
    }
  }

private:
  AddState &_state;
};

class InternalAddSyncOkHandler : public MessageHandler
{
public:
  InternalAddSyncOkHandler(AddState &state) : _state(state) {}
  std::string name() const final { return "internal-add-sync_ok"; }

  void handle(Node &node, const Message &request) final
  {
    auto pendingMsgIds = request.getBody().at("pending-msg-ids").as_array();
    auto pendingDeltas = request.getBody().at("pending-deltas").as_array();
    assert (pendingMsgIds.size() == pendingDeltas.size());
    auto sender = request.getSender();
    for (size_t i = 0; i < pendingMsgIds.size(); ++i)
    {
      int32_t msgId = pendingMsgIds[i].as_int64();
      int32_t delta = pendingDeltas[i].as_int64();
      _state.removePendingMessageForPeer(sender, msgId, delta);
    }
  }

private:
  AddState &_state;
};