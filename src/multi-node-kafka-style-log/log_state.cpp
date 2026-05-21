#pragma once
#include <mutex>
#include <deque>
#include <map>
#include <string>
#include <vector>
#include <algorithm>

// Contains a kafka style log of messages for a single key
class LogState
{
public:
  int32_t appendMessage(int32_t message)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    _logs.emplace_back(_nextOffset, message);
    _nextOffset++;
    return _nextOffset - 1;
  }

  std::vector<std::pair<int32_t, int32_t>> getMessagesSince(int32_t offset)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    auto it = std::lower_bound(_logs.begin(), _logs.end(), offset,
                               [](const std::pair<int32_t, int32_t> &log, int32_t val)
                               {
                                 return log.first < val;
                               });
    return {it, _logs.end()};
  }

  void commitOffset(int32_t offset)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    _commitedOffset = offset;
  }

  int32_t getCommittedOffset()
  {
    std::lock_guard<std::mutex> lock(_mutex);
    return _commitedOffset;
  }

private:
  std::mutex _mutex;
  std::deque<std::pair<int32_t, int32_t>> _logs; // (offset, message)
  int32_t _commitedOffset = -1;
  int32_t _nextOffset = 0;
};

class LogStateManager
{
public:
  int32_t appendMessage(const std::string &key, int32_t message)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    return _logs[key].appendMessage(message);
  }

  std::map<std::string, std::vector<std::pair<int32_t, int32_t>>> getMessagesSince(const std::vector<std::pair<std::string, int32_t>> &keysAndOffsets)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    std::map<std::string, std::vector<std::pair<int32_t, int32_t>>> messagesByKey;
    for (const auto &keyAndOffset : keysAndOffsets)
    {
      const auto &key = keyAndOffset.first;
      int32_t offset = keyAndOffset.second;
      if (_logs.count(key) == 0)
      {
        continue;
      }
      auto messages = _logs[key].getMessagesSince(offset);
      messagesByKey[key] = messages;
    }
    return messagesByKey;
  }

  void commitOffset(const std::vector<std::pair<std::string, int32_t>> &keysAndOffsets)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    for (const auto &keyAndOffset : keysAndOffsets)
    {
      const auto &key = keyAndOffset.first;
      int32_t offset = keyAndOffset.second;
      if (_logs.count(key) == 0)
      {
        continue;
      }
      _logs[key].commitOffset(offset);
    }
  }

  std::vector<std::pair<std::string, int32_t>> listCommittedOffsets(const std::vector<std::string> &keys)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    std::vector<std::pair<std::string, int32_t>> result;
    for (const auto &key : keys)
    {
      if (_logs.count(key) == 0)
      {
        continue;
      }
      else
      {
        result.emplace_back(key, _logs[key].getCommittedOffset());
      }
    }
    return result;
  }

private:
  std::mutex _mutex;
  std::map<std::string, LogState> _logs; // key -> log state
};

std::string getKeyLeader(const std::vector<std::string> &nodeIds, const std::string &key)
{
  std::vector<std::string> sortedNodeIds = nodeIds;
  std::sort(sortedNodeIds.begin(), sortedNodeIds.end());
  std::hash<std::string> hasher;
  size_t hash = hasher(key);
  int leaderIndex = hash % sortedNodeIds.size();
  return sortedNodeIds[leaderIndex];
}