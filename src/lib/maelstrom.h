#pragma once

#include <boost/json.hpp>
#include <boost/optional.hpp>
#include <future>
#include <iostream>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

// Helper function for raising runtime errors.
template <typename... Args>
void raiseRuntimeError(Args &&...args)
{
  std::stringstream errorStream;
  (errorStream << ... << args);
  auto error = errorStream.str();
  throw std::runtime_error(error);
}

// Helper to print vectors.
template <typename T>
std::ostream &operator<<(std::ostream &os, const std::vector<T> &vec)
{
  os << "[";
  for (size_t i = 0; i < vec.size(); ++i)
  {
    os << vec[i] << (i == vec.size() - 1 ? "" : ", ");
  }
  os << "]";
  return os;
}

class Node;

/**
 * Message class that is used to encapsulate 'Maelstrom' messages.
 */
class Message
{
public:
  Message(const std::string &strMessage);

  Message(const std::string &sender, const std::string &recipient,
          const boost::json::object &body);

  // Returns the sender of the message.
  std::string getSender() const;

  // Returns the recipient of the message.
  std::string getRecipient() const;

  // Returns the type of the message (extracted from body).
  std::string getType() const;

  // Returns the body of the message.
  const boost::json::object &getBody() const;

  // Returns the message-id if present, otherwise returns 'boost::none'.
  boost::optional<int64_t> getMsgId() const;

  // Returns the reply message-id if present, otherwise returns 'boost::none'.
  boost::optional<int64_t> getInReplyTo() const;

private:
  // Sends the message to 'Maelstrom' (stdout).
  void send() const;

  std::string _sender;
  std::string _recipient;
  boost::json::object _body;

  friend class Node;
};

class Node;

/**
 * Abstract base class for writing custom message handlers.
 */
class MessageHandler
{
public:
  virtual ~MessageHandler() = default;

  // Returns the type of message associated with this handler.
  virtual std::string name() const = 0;

  // Handles the provided message.
  virtual void handle(Node &node, const Message &message) = 0;
};

using MessageHandlerPtr = std::unique_ptr<MessageHandler>;

/**
 * Node class that interacts with 'Maelstrom'.
 */
class Node
{
public:
  Node() = default;
  virtual ~Node() = default;

  // Starts receiving messages from 'Maelstrom' and dispatches them.
  void run();

  // Registers a message handler with the node.
  void registerMessageHandler(MessageHandlerPtr msgHandler);

  // Sends a message.
  void send(const Message &message) const;

  // Helper to send a reply to a request.
  void reply(const Message &request, boost::json::object responseBody) const;

  // Helper to send a message to all peers.
  void sendToPeers(boost::json::object responseBody) const;

  // Helper to send a message to a specific peer.
  void sendToPeer(const std::string &peerId, boost::json::object responseBody) const;

  // Helper to send a message to a specific client.
  void sendToClient(const std::string &clientId, boost::json::object responseBody) const;

  // Returns the Node ID.
  std::string nodeId() const;

  // Returns the Peer IDs.
  const std::vector<std::string> &peerIds() const;

  // Helper for thread-safe logging to stderr.
  template <typename... Args>
  void log(Args &&...args) const
  {
    std::lock_guard<std::mutex> lock(_logMutex);
    (std::cerr << ... << args) << std::endl;
  }

private:
  void _init(const Message &message);
  void handleMessage(const Message &message);

  std::unordered_map<std::string, MessageHandlerPtr> _messageHandlers;
  boost::optional<std::string> _nodeId;
  std::vector<std::string> _peerIds;

  // Futures of background tasks.
  mutable std::vector<std::future<void>> _futures;

  // Mutex for synchronizing stdout.
  mutable std::mutex _outputMutex;

  // Mutex for synchronizing stderr.
  mutable std::mutex _logMutex;
};
