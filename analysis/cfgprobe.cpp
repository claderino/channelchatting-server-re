#include <cstdio>
#include "../ChannelChattingServer/src/util/Config.h"
int main()
{
    auto& cfg = ChannelChattingServerConfigParser::GetInstance();
    if (!cfg.Load("C:\\serverside_re\\channelchatting\\ChannelChattingServer\\build\\ChannelChattingServer.xml"))
    { printf("load failed\n"); return 1; }
    NP_AUTHENTICATION_CONFIG np{};
    bool ok = cfg.GetNpAuthenticationConfig(np);
    printf("GetNpAuthenticationConfig=%d enable=%d ip=%s port=%u count=%d appId=%s\n",
           ok ? 1 : 0, np.webGate.enable ? 1 : 0, np.webGate.ip, np.webGate.port,
           np.webGate.connectSessionCount, np.appId);
    UNIT_TEST_CONFIG ut{};
    printf("unit test enable=%d\n", cfg.GetUnitTestConfig(ut) ? ut.enable : -1);
    return 0;
}
