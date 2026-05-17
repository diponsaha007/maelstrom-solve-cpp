#pragma once
#include "maelstrom.h"
#include "broadcast_state.cpp"

class MessageReceiverHandler : public MessageHandler
{
public:
  MessageReceiverHandler(BroadcastState &state) : _state(state) {}
  std::string name() const final { return "message-receiver"; }

  void handle(Node &node, const Message &request) final
  {
    auto messages = request.getBody().at("messages").as_array();

    boost::json::object ackResponseBody;
    ackResponseBody["type"] = "message-receiver_ok";
    ackResponseBody["messages"] = messages;
    node.reply(request, ackResponseBody);

    auto sender = request.getSender();

    std::set<int64_t> uniqueMessages;
    for (const auto &message : messages)
    {
      int64_t msg = message.as_int64();
      if (!_state.addMessage(node, msg))
      {
        continue;
      }
      uniqueMessages.insert(msg);
    }

    if(uniqueMessages.empty()) {
      return;
    }

    for (const auto &msg : uniqueMessages)
    {
      _state.removePendingMessageForPeer(sender, msg);
    }

    boost::json::object broadcastBody;
    broadcastBody["type"] = "message-receiver";
    broadcastBody["messages"] = boost::json::array(uniqueMessages.begin(), uniqueMessages.end());
    for(auto &peerId : node.peerIds()) {
      if(peerId == sender) {
        continue;
      }
      node.sendToPeer(peerId, broadcastBody);
    }
  }

private:
  BroadcastState &_state;
};


class MessageReceiverOkHandler : public MessageHandler
{
public:
  MessageReceiverOkHandler(BroadcastState &state) : _state(state) {}
  std::string name() const final { return "message-receiver_ok"; }

  void handle(Node &node, const Message &request) final
  {
    auto messages = request.getBody().at("messages").as_array();
    auto sender = request.getSender();
    for (const auto &message : messages)
    {
      int64_t msg = message.as_int64();
      _state.removePendingMessageForPeer(sender, msg);
    }
  }

private:
  BroadcastState &_state;
};