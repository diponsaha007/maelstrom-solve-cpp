#include "maelstrom.h"

class EchoHandler : public MessageHandler
{
public:
  std::string name() const final { return "echo"; }

  void handle(Node &node, const Message &request) final
  {
    boost::json::object responseBody = request.getBody();
    responseBody["type"] = "echo_ok";
    node.reply(request, responseBody);
  }
};
