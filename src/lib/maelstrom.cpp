#include "maelstrom.h"
#include <algorithm>
#include <chrono>
#include <iostream>

//
//  Message
//
Message::Message(const std::string &strMessage)
{
  auto jsonValue = boost::json::parse(strMessage);
  if (!jsonValue.is_object())
  {
    raiseRuntimeError("Invalid message: ", strMessage);
  }

  auto jsonObject = jsonValue.as_object();
  _sender = jsonObject.at("src").as_string().c_str();
  _recipient = jsonObject.at("dest").as_string().c_str();
  _body = jsonObject.at("body").as_object();
}

Message::Message(const std::string &sender, const std::string &recipient,
                 const boost::json::object &body)
    : _sender(sender), _recipient(recipient), _body(body) {}

std::string Message::getSender() const { return _sender; }
std::string Message::getRecipient() const { return _recipient; }
const boost::json::object &Message::getBody() const { return _body; }

std::string Message::getType() const
{
  return _body.at("type").as_string().c_str();
}

boost::optional<int64_t> Message::getMsgId() const
{
  if (_body.contains("msg_id"))
  {
    return _body.at("msg_id").as_int64();
  }
  return boost::none;
}

boost::optional<int64_t> Message::getInReplyTo() const
{
  if (_body.contains("in_reply_to"))
  {
    return _body.at("in_reply_to").as_int64();
  }
  return boost::none;
}

void Message::send() const
{
  boost::json::object jsonMessage;
  jsonMessage["src"] = _sender;
  jsonMessage["dest"] = _recipient;
  jsonMessage["body"] = _body;
  std::cout << jsonMessage << std::endl;
}

//
//  Node
//
void Node::run()
{
  std::string inputLine;
  while (std::getline(std::cin, inputLine))
  {
    if (inputLine.empty())
      continue;
    try
    {
      Message request{inputLine};
      handleMessage(request);
    }
    catch (const std::exception &e)
    {
      log("Error handling message: ", e.what());
    }
  }
}

void Node::registerMessageHandler(MessageHandlerPtr msgHandler)
{
  _messageHandlers[msgHandler->name()] = std::move(msgHandler);
}

void Node::send(const Message &message) const
{
  std::lock_guard<std::mutex> lock(_outputMutex);
  message.send();
}

void Node::reply(const Message &request, boost::json::object responseBody) const
{
  if (auto msgId = request.getMsgId())
  {
    responseBody["in_reply_to"] = *msgId;
  }
  Message response(nodeId(), request.getSender(), responseBody);
  send(response);
}

void Node::sendToPeers(boost::json::object responseBody) const
{
  for (const auto &peerId : peerIds())
  {
    Message response(nodeId(), peerId, responseBody);
    send(response);
  }
}

void Node::sendToPeer(const std::string &peerId, boost::json::object responseBody) const
{
  Message response(nodeId(), peerId, responseBody);
  send(response);
}

void Node::sendToClient(const std::string &clientId, boost::json::object responseBody) const
{
  Message response(nodeId(), clientId, responseBody);
  send(response);
}

std::string Node::nodeId() const
{
  if (!_nodeId)
    raiseRuntimeError("Node not initialized");
  return *_nodeId;
}

const std::vector<std::string> &Node::peerIds() const
{
  return _peerIds;
}

void Node::handleMessage(const Message &request)
{
  auto msgType = request.getType();

  if (msgType == "init")
  {
    _init(request);
    return;
  }

  if (auto handlersIter = _messageHandlers.find(msgType);
      handlersIter != _messageHandlers.end())
  {
    // Cleanup finished futures
    _futures.erase(std::remove_if(_futures.begin(), _futures.end(),
                                  [](const std::future<void> &f)
                                  {
                                    return f.wait_for(std::chrono::seconds(0)) ==
                                           std::future_status::ready;
                                  }),
                   _futures.end());

    _futures.push_back(std::async(std::launch::async, [this, request, handler = handlersIter->second.get()]()
                                  {
      try {
        handler->handle(*this, request);
      } catch (const std::exception &e) {
        log("Exception in handler ", handler->name(), ": ", e.what());
      } }));
  }
  else
  {
    log("No handler found for message type: ", msgType);
  }
}

void Node::_init(const Message &request)
{
  if (_nodeId)
  {
    raiseRuntimeError("Node already initialized");
  }

  auto body = request.getBody();
  _nodeId = body.at("node_id").as_string().c_str();

  auto peers = body.at("node_ids").as_array();
  for (const auto &peer : peers)
  {
    _peerIds.push_back(peer.as_string().c_str());
  }
  sort(_peerIds.begin(), _peerIds.end());

  boost::json::object replyBody;
  replyBody["type"] = "init_ok";
  reply(request, replyBody);
}