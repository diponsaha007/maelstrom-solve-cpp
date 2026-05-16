#include <iostream>
#include "maelstrom.h"
#include <random>

int get_random_number() {
    static std::mt19937 generator(std::random_device{}());
    static std::uniform_int_distribution<int> distribution(1, INT_MAX-1);
    return distribution(generator);
}

class UniqueIdGenerator : public MessageHandler
{
public:
    const std::string &name() const final
    {
        static const std::string name = "generate";
        return name;
    }

    void handle(const Message &request) final
    {
        constexpr const char *msgType = "generate_ok";

        auto sender = request.getRecipient();
        auto recipient = request.getSender();
        auto msgBody = request.getBody();
        auto msgId = boost::none;
        auto msgInReplyTo = request.getMsgId();
        auto uniqueId = get_random_number();

        Message response{sender, recipient, msgType, uniqueId, msgBody, msgId, msgInReplyTo};
        response.send();
    }
};

int main()
{
    Node node;
    node.registerMessageHandler(std::make_unique<UniqueIdGenerator>());
    node.run();
    return 0;
}