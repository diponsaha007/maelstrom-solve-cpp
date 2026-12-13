#pragma once
#include <boost/json.hpp>
#include <boost/uuid/uuid.hpp>
#include <boost/uuid/uuid_generators.hpp>
#include <boost/uuid/uuid_io.hpp>
#include <boost/optional.hpp>
#include <mutex>
#include <map>
#include <string>
#include <set>
#include <vector>
#include <chrono>

int64_t getTimeSinceEpochInNs()
{
  return std::chrono::duration_cast<std::chrono::nanoseconds>(
             std::chrono::system_clock::now().time_since_epoch())
      .count();
}

std::string generateUuid()
{
  // generate a uuid using boost
  boost::uuids::uuid uuid = boost::uuids::random_generator()();
  return boost::uuids::to_string(uuid);
}

struct Operation
{
  std::string operationId; // unique identifier for the operation
  std::string type;        // "r" or "w"
  int32_t key;
  int64_t timestamp;              // for ordering between multiple transactions
  boost::optional<int32_t> value; // only for "w"

  Operation(const std::string &operationId, const std::string &type, int32_t key, int64_t timestamp, boost::optional<int32_t> value = boost::none)
      : operationId(operationId), type(type), key(key), timestamp(timestamp), value(value) {}

  int32_t getValueForce() const
  {
    if (!value)
      throw std::runtime_error("Value is not set for write operation");
    return *value;
  }
};

class KeyValueStore
{
public:
  std::vector<Operation> applyTxn(const std::vector<Operation> &txn)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    std::vector<Operation> results;
    for (const auto &op : txn)
    {
      if (op.type == "r")
      {
        boost::optional<int32_t> value = _store.count(op.key) ? boost::optional<int32_t>(_store[op.key].second) : boost::optional<int32_t>();
        results.push_back({op.operationId, "r", op.key, op.timestamp, value});
      }
      else if (op.type == "w")
      {
        if (_store.count(op.key) == 0 || _store[op.key].first <= op.timestamp)
          _store[op.key] = std::make_pair(op.timestamp, op.getValueForce());
        results.push_back({op.operationId, "w", op.key, op.timestamp, op.value});
      }
    }
    return results;
  }

  boost::json::array toJson(const std::vector<Operation> &txn, bool includeTimestamp = false, bool includeOperationId = false)
  {
    boost::json::array jsonTxn;
    for (const auto &op : txn)
    {
      boost::json::array jsonOp;
      if (includeOperationId)
        jsonOp.push_back(boost::json::value(op.operationId));
      jsonOp.push_back(boost::json::value(op.type));
      jsonOp.push_back(op.key);
      if (op.value)
        jsonOp.push_back(*op.value);
      else
        jsonOp.push_back(nullptr);
      if (includeTimestamp)
        jsonOp.push_back(op.timestamp);
      jsonTxn.push_back(jsonOp);
    }
    return jsonTxn;
  }

  std::vector<Operation> fromClientJson(const boost::json::array &jsonTxn)
  {
    std::vector<Operation> txn;
    int64_t timestamp = getTimeSinceEpochInNs();
    for (const auto &jsonOp : jsonTxn)
    {
      if (!jsonOp.is_array() || jsonOp.as_array().size() < 3)
        throw std::runtime_error("Invalid operation format in JSON");

      const auto &arr = jsonOp.as_array();
      std::string type = arr[0].as_string().c_str();
      int32_t key = arr[1].as_int64();
      boost::optional<int32_t> value = (!arr[2].is_null()) ? boost::optional<int32_t>(arr[2].as_int64()) : boost::none;
      txn.emplace_back(generateUuid(), type, key, timestamp, value);
    }
    return txn;
  }

  std::vector<Operation> fromInternalServerJson(const boost::json::array &jsonTxn)
  {
    std::vector<Operation> txn;
    for (const auto &jsonOp : jsonTxn)
    {
      if (!jsonOp.is_array() || jsonOp.as_array().size() < 5)
        throw std::runtime_error("Invalid operation format in JSON");

      const auto &arr = jsonOp.as_array();
      std::string operationId = arr[0].as_string().c_str();
      std::string type = arr[1].as_string().c_str();
      int32_t key = arr[2].as_int64();
      boost::optional<int32_t> value = (!arr[3].is_null()) ? boost::optional<int32_t>(arr[3].as_int64()) : boost::none;
      int64_t timestamp = arr[4].as_int64();
      txn.emplace_back(operationId, type, key, timestamp, value);
    }
    return txn;
  }

  void addPendingOperationsForPeer(const std::string &peerId, const std::vector<Operation> &txn)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    for (const auto &op : txn)
    {
      if (op.type == "w")
        _pendingOperationSyncs[peerId].push_back(op);
    }
  }

  std::vector<Operation> getPendingOperationsForPeer(const std::string &peerId)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    return _pendingOperationSyncs[peerId];
  }

  void deletePendingOperationsForPeer(const std::string &peerId, std::vector<Operation> &appliedOps)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    std::set<std::string> appliedOpIds;
    for (const auto &op : appliedOps)
      appliedOpIds.insert(op.operationId);
    std::vector<Operation> &pendingOps = _pendingOperationSyncs[peerId];
    std::vector<Operation> remainingPendingOps;
    for (const auto &op : pendingOps)
    {
      if (appliedOpIds.count(op.operationId) == 0)
        remainingPendingOps.push_back(op);
    }
    _pendingOperationSyncs[peerId] = remainingPendingOps;
  }

private:
  std::mutex _mutex;
  std::map<int32_t, std::pair<int64_t, int32_t>> _store;                // key -> (timestamp, value)
  std::map<std::string, std::vector<Operation>> _pendingOperationSyncs; // peerId -> pending operations to sync for that peer
};