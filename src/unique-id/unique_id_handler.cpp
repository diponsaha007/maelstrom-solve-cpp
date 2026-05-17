#include "maelstrom.h"
#include <random>
#include <string>

int getRandomNumber()
{
  static std::mt19937 generator(std::random_device{}());
  static std::uniform_int_distribution<int64_t> distribution(1, INT_MAX - 1);
  return distribution(generator);
}

class UniqueIdHandler : public MessageHandler
{
public:
  std::string name() const final { return "generate"; }

  void handle(Node &node, const Message &request) final
  {
    boost::json::object responseBody = request.getBody();
    responseBody["type"] = "generate_ok";

    responseBody["id"] = std::to_string(getRandomNumber());

    node.reply(request, responseBody);
  }
};
