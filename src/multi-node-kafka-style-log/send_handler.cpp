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

    auto leaderId = getKeyLeader(node.peerIds(), key);
    if (node.nodeId() == leaderId)
    {
      int32_t offset = _state.appendMessage(key, message);

      boost::json::object responseBody;
      responseBody["type"] = "send_ok";
      responseBody["offset"] = offset;

      node.reply(request, responseBody);
    }
    else
    {
      boost::json::object responseBody;
      responseBody["type"] = "send_forward";
      responseBody["key"] = key;
      responseBody["msg"] = message;
      responseBody["forward_original_sender"] = request.getSender();
      responseBody["forward_msg_id"] = request.getMsgId().value_or(-1);

      node.sendToPeer(leaderId, responseBody);
    }
  }

private:
  LogStateManager &_state;
};

class ForwardedSendHandler : public MessageHandler
{
public:
  ForwardedSendHandler(LogStateManager &state) : _state(state) {}
  std::string name() const final { return "send_forward"; }

  void handle(Node &node, const Message &request) final
  {
    auto key = request.getBody().at("key").as_string().c_str();
    auto message = request.getBody().at("msg").as_int64();
    auto originalSender = request.getBody().at("forward_original_sender").as_string().c_str();
    auto forwardMsgId = request.getBody().at("forward_msg_id").as_int64();

    assert(node.nodeId() == getKeyLeader(node.peerIds(), key));
    int32_t offset = _state.appendMessage(key, message);

    boost::json::object responseBody;
    responseBody["type"] = "send_forward_ok";
    responseBody["offset"] = offset;
    responseBody["forward_original_sender"] = originalSender;
    responseBody["forward_msg_id"] = forwardMsgId;

    node.reply(request, responseBody);
  }

private:
  LogStateManager &_state;
};

class ForwardedSendReplyHandler : public MessageHandler
{
public:
  ForwardedSendReplyHandler() {}
  std::string name() const final { return "send_forward_ok"; }

  void handle(Node &node, const Message &request) final
  {
    auto originalSender = request.getBody().at("forward_original_sender").as_string().c_str();
    auto forwardMsgId = request.getBody().at("forward_msg_id").as_int64();
    auto offset = request.getBody().at("offset").as_int64();

    boost::json::object responseBody;
    responseBody["type"] = "send_ok";
    responseBody["offset"] = offset;
    responseBody["in_reply_to"] = forwardMsgId;

    node.sendToClient(originalSender, responseBody);
  }
};