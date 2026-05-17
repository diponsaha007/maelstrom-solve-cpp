#pragma once
#include "maelstrom.h"
#include "add_state.cpp"
#include <thread>
#include <atomic>

class SyncManager
{
public:
    SyncManager(Node &node, AddState &addState, std::chrono::milliseconds interval)
        : _node(node), _addState(addState), _interval(interval), _running(false)
    {
        start();
    }

    ~SyncManager()
    {
        stop();
    }

private:
    Node &_node;
    AddState &_addState;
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
                    auto pendingMessages = _addState.getPendingMessagesForPeers();
                    for (const auto &[peerId, messages] : pendingMessages)
                    {
                        if(messages.empty()) {
                            continue;
                        }
                        boost::json::object syncBody;
                        syncBody["type"] = "internal-add-sync";
                        std::vector<int32_t> msgIds, deltas;
                        for (const auto &[msgId, delta] : messages)
                        {
                            msgIds.push_back(msgId);
                            deltas.push_back(delta);
                        }
                        syncBody["pending-msg-ids"] = boost::json::array(msgIds.begin(), msgIds.end());
                        syncBody["pending-deltas"] = boost::json::array(deltas.begin(), deltas.end());
                        _node.sendToPeer(peerId, syncBody);
                    }
                } catch (const std::exception &e) {
                    _node.log("SyncManager send exception: ", e.what());
                } catch (...) {
                    _node.log("SyncManager unknown send exception");
                }
            }
            _node.log("SyncManager thread exiting"); });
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