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
    _messages.push_back(msg);
  }

  std::vector<int64_t> getMessages()
  {
    std::lock_guard<std::mutex> lock(_mutex);
    return _messages;
  }

private:
  std::vector<int64_t> _messages;
  std::mutex _mutex;
};
