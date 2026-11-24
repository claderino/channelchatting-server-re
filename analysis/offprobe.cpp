#include <cstdio>
#include <cstddef>
#include "../ChannelChattingServer/src/chat/Domain.h"
int main()
{
    printf("Domain.h Session: sizeof=%zx gameServerID=%zx uuid=%zx chatName=%zx logged=%zx\n",
           sizeof(Session), offsetof(Session, gameServerID), offsetof(Session, uuid),
           offsetof(Session, chatName), offsetof(Session, logged));
    return 0;
}
