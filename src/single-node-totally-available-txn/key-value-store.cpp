#pragma once
#include <boost/json.hpp>
#include <boost/optional.hpp>
#include <mutex>
#include <map>
#include <string>
#include <vector>

struct Operation
{
  std::string type; // "r" or "w"
  int32_t key;
  boost::optional<int32_t> value; // only for "w"

  Operation(const std::string &type, int32_t key, boost::optional<int32_t> value = boost::none)
      : type(type), key(key), value(value) {}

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
        boost::optional<int32_t> value = _store.count(op.key) ? boost::optional<int32_t>(_store[op.key]) : boost::optional<int32_t>();
        results.push_back({"r", op.key, value});
      }
      else if (op.type == "w")
      {
        _store[op.key] = op.getValueForce();
        results.push_back({"w", op.key, op.value});
      }
    }
    return results;
  }

  boost::json::array toJson(const std::vector<Operation> &txn)
  {
    std::lock_guard<std::mutex> lock(_mutex);
    boost::json::array jsonTxn;
    for (const auto &op : txn)
    {
      boost::json::array jsonOp;
      jsonOp.push_back(boost::json::value(op.type));
      jsonOp.push_back(op.key);
      if (op.value)
        jsonOp.push_back(*op.value);
      else
        jsonOp.push_back(nullptr);
      jsonTxn.push_back(jsonOp);
    }
    return jsonTxn;
  }

  std::vector<Operation> fromJson(const boost::json::array &jsonTxn)
  {
    std::vector<Operation> txn;
    for (const auto &jsonOp : jsonTxn)
    {
      if (!jsonOp.is_array() || jsonOp.as_array().size() < 3)
        throw std::runtime_error("Invalid operation format in JSON");

      const auto &arr = jsonOp.as_array();
      std::string type = arr[0].as_string().c_str();
      int32_t key = arr[1].as_int64();
      boost::optional<int32_t> value = (!arr[2].is_null()) ? boost::optional<int32_t>(arr[2].as_int64()) : boost::none;
      txn.emplace_back(type, key, value);
    }
    return txn;
  }

  boost::json::array applyTxnToJson(const boost::json::array &jsonTxn)
  {
    auto txn = fromJson(jsonTxn);
    auto results = applyTxn(txn);
    return toJson(results);
  }

private:
  std::mutex _mutex;
  std::map<int32_t, int32_t> _store;
};