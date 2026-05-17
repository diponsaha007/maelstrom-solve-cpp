#pragma once
#include "maelstrom.h"
#include "broadcast_state.cpp"
#include <thread>
#include <atomic>

class SyncManager
{
public:
    SyncManager(Node &node, BroadcastState &broadcastState, std::chrono::milliseconds interval)
        : _node(node), _broadcastState(broadcastState), _interval(interval), _running(false)
    {
        start();
    }

    ~SyncManager()
    {
        stop();
    }

private:
    Node &_node;
    BroadcastState &_broadcastState;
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
                    auto pendingMessages = _broadcastState.getPendingMessagesForPeers();
                    for (const auto &[peerId, messages] : pendingMessages)
                    {
                        if(messages.empty()) {
                            continue;
                        }
                        boost::json::object syncBody;
                        syncBody["type"] = "message-receiver";
                        syncBody["messages"] = boost::json::array(messages.begin(), messages.end());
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