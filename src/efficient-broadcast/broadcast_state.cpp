#pragma once
#include <mutex>
#include <set>
#include <map>
#include <string>
#include <vector>

class BroadcastState
{
public:
  bool addMessage(int64_t msg)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    if (_messages.count(msg) > 0)
    {
      return false;
    }
    _messages.insert(msg);
    return true;
  }

  void addToPeer(const std::string &peerId, int64_t msg)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    _pendingPeerMessages[peerId].insert(msg);
  }

  void addPeers(const std::vector<std::string> &peerIds)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    for (const auto &peerId : peerIds)
    {
      if (_pendingPeerMessages.count(peerId) == 0)
      {
        _pendingPeerMessages[peerId] = std::set<int64_t>();
      }
    }
  }

  void removePendingMessageForPeer(const std::string &peerId, int64_t msg)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    _pendingPeerMessages[peerId].erase(msg);
  }

  std::vector<int64_t> getMessages()
  {
    std::lock_guard<std::mutex> lock(_mutex);
    return std::vector<int64_t>(_messages.begin(), _messages.end());
  }

  std::map<std::string, std::set<int64_t>> getPendingMessagesForPeers()
  {
    std::lock_guard<std::mutex> lock(_mutex);
    return _pendingPeerMessages;
  }

private:
  std::set<int64_t> _messages;
  std::mutex _mutex;
  std::map<std::string, std::set<int64_t>> _pendingPeerMessages;
};
