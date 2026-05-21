#include "log_state.cpp"
#include "send_handler.cpp"
#include "poll_handler.cpp"
#include "commit_offsets_handler.cpp"

int main()
{
  Node node;
  LogStateManager state;
  node.registerMessageHandler(std::make_unique<SendHandler>(state));
  node.registerMessageHandler(std::make_unique<ForwardedSendHandler>(state));
  node.registerMessageHandler(std::make_unique<ForwardedSendReplyHandler>());

  node.registerMessageHandler(std::make_unique<PollHandler>(state));
  node.registerMessageHandler(std::make_unique<PollForwardHandler>(state));
  node.registerMessageHandler(std::make_unique<PollForwardOkHandler>(state));

  node.registerMessageHandler(std::make_unique<CommitOffsetsHandler>(state));
  node.registerMessageHandler(std::make_unique<CommitOffsetsForwardHandler>(state));

  node.registerMessageHandler(std::make_unique<ListCommittedOffsetsHandler>(state));
  node.registerMessageHandler(std::make_unique<ListCommittedOffsetsForwardHandler>(state));
  node.registerMessageHandler(std::make_unique<ListCommittedOffsetsForwardOkHandler>(state));

  node.run();
  return 0;
}
