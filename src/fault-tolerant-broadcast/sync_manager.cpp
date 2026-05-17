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

    boost::json::object createSyncMessage() const
    {
        boost::json::object syncBody;
        syncBody["type"] = "sync";
        return syncBody;
    }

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
                    _node.sendToPeers(createSyncMessage());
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

class SyncHandler : public MessageHandler
{
public:
    SyncHandler(BroadcastState &state) : _state(state) {}

    std::string name() const final { return "sync"; }

    void handle(Node &node, const Message &request) final
    {
        auto messages = _state.getMessages();

        boost::json::object responseBody;
        responseBody["type"] = "sync_ok";
        boost::json::array msgsArray;
        for (auto m : messages)
            msgsArray.push_back(m);
        responseBody["messages"] = msgsArray;

        node.reply(request, responseBody);
    }

private:
    BroadcastState &_state;
};

class SyncOkHandler : public MessageHandler
{
public:
    SyncOkHandler(BroadcastState &state) : _state(state) {}

    std::string name() const final { return "sync_ok"; }

    void handle(Node &node, const Message &request) final
    {
        auto messagesArray = request.getBody().at("messages").as_array();
        for (const auto &msg : messagesArray)
        {
            _state.addMessage(msg.as_int64());
        }
    }

private:
    BroadcastState &_state;
};