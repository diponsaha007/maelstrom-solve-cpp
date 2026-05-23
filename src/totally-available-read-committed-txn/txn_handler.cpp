#pragma once
#include <atomic>
#include <thread>
#include "maelstrom.h"
#include "key-value-store.cpp"

void sendToPeers(Node &node, KeyValueStore &store, const std::vector<Operation> &operations)
{
  boost::json::object responseBody;
  responseBody["type"] = "internal_sync";
  responseBody["txn"] = store.toJson(operations, true, true);
  for (const auto &peerId : node.peerIds())
  {
    if (peerId != node.nodeId())
    {
      node.sendToPeer(peerId, responseBody);
    }
  }
}

class TxnHandler : public MessageHandler
{
public:
  TxnHandler(KeyValueStore &store) : _store(store) {}
  std::string name() const final { return "txn"; }

  void handle(Node &node, const Message &request) final
  {
    auto jsonTxn = request.getBody().at("txn").as_array();
    std::vector<Operation> txn = _store.fromClientJson(jsonTxn);
    auto results = _store.applyTxn(txn);
    for (const auto &peerId : node.peerIds())
    {
      if (peerId != node.nodeId())
      {
        _store.addPendingOperationsForPeer(peerId, txn);
      }
    }

    sendToPeers(node, _store, txn);

    // Reply to client
    boost::json::object responseBody;
    responseBody["type"] = "txn_ok";
    responseBody["txn"] = _store.toJson(results, false, false);

    node.reply(request, responseBody);
  }

private:
  KeyValueStore &_store;
};

class InternalSyncHandler : public MessageHandler
{
public:
  InternalSyncHandler(KeyValueStore &store) : _store(store) {}
  std::string name() const final { return "internal_sync"; }

  void handle(Node &node, const Message &request) final
  {
    auto jsonTxn = request.getBody().at("txn").as_array();
    std::vector<Operation> txn = _store.fromInternalServerJson(jsonTxn);
    auto results = _store.applyTxn(txn);

    boost::json::object responseBody;
    responseBody["type"] = "internal_sync_ok";
    responseBody["txn"] = _store.toJson(results, true, true);
    node.reply(request, responseBody);
  }

private:
  KeyValueStore &_store;
};

class InternalSyncOkHandler : public MessageHandler
{
public:
  InternalSyncOkHandler(KeyValueStore &store) : _store(store) {}
  std::string name() const final { return "internal_sync_ok"; }

  void handle(Node &node, const Message &request) final
  {
    auto jsonTxn = request.getBody().at("txn").as_array();
    std::vector<Operation> txn = _store.fromInternalServerJson(jsonTxn);
    _store.deletePendingOperationsForPeer(request.getSender(), txn);
  }

private:
  KeyValueStore &_store;
};

class BackgroundSync
{
public:
  BackgroundSync(Node &node, KeyValueStore &store, std::chrono::milliseconds interval)
      : _node(node), _store(store), _interval(interval), _running(false)
  {
    start();
  }

  ~BackgroundSync()
  {
    stop();
  }

private:
  Node &_node;
  KeyValueStore &_store;
  std::chrono::milliseconds _interval;
  std::atomic<bool> _running;
  std::thread _thread;

  void start()
  {
    bool expected = false;
    if (!_running.compare_exchange_strong(expected, true))
    {
      return; // already running
    }

    _thread = std::thread([this]()
                          {
            while (_running.load()) {
                std::this_thread::sleep_for(_interval);
                try {
                    for (const auto &peerId : _node.peerIds()) {
                        if(peerId == _node.nodeId()) {
                            continue;
                        }
                        auto pendingOps = _store.getPendingOperationsForPeer(peerId);
                        if(pendingOps.empty()) {
                            continue;
                        }
                        boost::json::object syncBody;
                        syncBody["type"] = "internal_sync";
                        syncBody["messages"] = _store.toJson(pendingOps, true, true);
                        _node.sendToPeer(peerId, syncBody);
                    }
                } catch (const std::exception &e) {
                    _node.log("BackgroundSync send exception: ", e.what());
                } catch (...) {
                    _node.log("BackgroundSync unknown send exception");
                }
            }
            _node.log("BackgroundSync thread exiting"); });
  }

  void stop()
  {
    _running.store(false);
    if (_thread.joinable())
    {
      _thread.join();
    }
  }
};