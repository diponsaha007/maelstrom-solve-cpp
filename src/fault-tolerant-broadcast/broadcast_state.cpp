#pragma once
#include <mutex>
#include <set>
#include <vector>

class BroadcastState
{
public:
  void addMessage(int64_t msg)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    _messages.insert(msg);
  }

  bool alreadyHaveMessage(int64_t msg)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    return _messages.count(msg) != 0;
  }

  std::vector<int64_t> getMessages()
  {
    std::lock_guard<std::mutex> lock(_mutex);
    return std::vector<int64_t>(_messages.begin(), _messages.end());
  }

private:
  std::set<int64_t> _messages;
  std::mutex _mutex;
};
