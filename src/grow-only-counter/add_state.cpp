#pragma once
#include <mutex>
#include <set>
#include <map>
#include <string>
#include <vector>

class AddState
{
public:
  bool addDelta(int32_t msdId, int32_t delta)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    if (_messages.count(msdId) > 0)
    {
      return false;
    }
    _messages[msdId] = delta;
    _sum += delta;
    return true;
  }

  void addToPeer(const std::string &peerId, int32_t msdId, int32_t delta)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    _pendingPeerMessages[peerId].insert(std::make_pair(msdId, delta));
  }

  void removePendingMessageForPeer(const std::string &peerId, int32_t msdId, int32_t delta)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    _pendingPeerMessages[peerId].erase(std::make_pair(msdId, delta));
  }

  int64_t getSum()
  {
    std::lock_guard<std::mutex> lock(_mutex);
    return _sum;
  }

  std::map<std::string, std::set<std::pair<int32_t, int32_t>>> getPendingMessagesForPeers()
  {
    std::lock_guard<std::mutex> lock(_mutex);
    return _pendingPeerMessages;
  }

private:
  std::map<int32_t, int32_t> _messages;
  int64_t _sum = 0;
  std::mutex _mutex;
  std::map<std::string, std::set<std::pair<int32_t, int32_t>>> _pendingPeerMessages;
};
