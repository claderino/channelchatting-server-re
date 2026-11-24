// ============================================================================
// voice/VoiceLifecycle.h - the small surface the integrator wires up.
//
// src/auxclients/AuxClients.cpp already forwards:
//     RelayClientAgent::CreateRelayClients(IoThreadPool*, int)
//         -> voice::CreateRelayAgents(IoThreadPool*, int)
//     RelayClientAgent::StopService()
//         -> voice::StopRelayAgents()
// Those two symbols are defined in VoiceHandlers.cpp.  The integrator must
// call RelayClientAgent::CreateRelayClients only when
// <VOICE_CHAT ENABLE="true">; with the shipped false config nothing is
// created and voice::IsEnabled() stays false, so all seven handlers are inert.
// ============================================================================
#pragma once
class IoThreadPool;

namespace voice
{
    // Creates one RelayClientAgent / IRelayClient per <RELAY_SERVER_INFO>.
    // Returns 1 when at least one agent was created, 0 otherwise.
    int  CreateRelayAgents(IoThreadPool* pool, int count);
    int  StopRelayAgents();

    // false until CreateRelayAgents has loaded RelayClient.xml successfully.
    bool IsEnabled();
}
