#pragma once
#include "maelstrom.h"

class TopologyHandler : public MessageHandler
{
public:
  std::string name() const final { return "topology"; }

  void handle(Node &node, const Message &request) final
  {
    boost::json::object responseBody;
    responseBody["type"] = "topology_ok";
    node.reply(request, responseBody);
  }
};
