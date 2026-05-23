#pragma once
#include "maelstrom.h"
#include "key-value-store.cpp"

class TxnHandler : public MessageHandler
{
public:
  TxnHandler(KeyValueStore &store) : _store(store) {}
  std::string name() const final { return "txn"; }

  void handle(Node &node, const Message &request) final
  {
    auto jsonTxn = request.getBody().at("txn").as_array();
    auto results = _store.applyTxnToJson(jsonTxn);

    boost::json::object responseBody;
    responseBody["type"] = "txn_ok";
    responseBody["txn"] = results;

    node.reply(request, responseBody);
  }

private:
  KeyValueStore &_store;
};
