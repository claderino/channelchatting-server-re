#include <cstdio>
#include <cstddef>
#include "../ChannelChattingServer/src/chat/Domain.h"
int main()
{
    printf("Channel: sizeof=%zx channelId=%zx flags=%zx broadcast=%zx maxMember=%zx race=%zx opId=%zx member=%zx chatGuard=%zx voiceState=%zx\n",
           sizeof(Channel), offsetof(Channel, channelId), offsetof(Channel, flags), offsetof(Channel, broadcast),
           offsetof(Channel, maxMember), offsetof(Channel, race), offsetof(Channel, opId),
           offsetof(Channel, member), offsetof(Channel, chatGuard), offsetof(Channel, voiceState));
    return 0;
}
