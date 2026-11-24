// ============================================================================
// servers/AccountServer.h — client listener (CONNECTION_TYPE 6, port 10241).
//
// The class declaration itself lives in Servers.h (it is the module base for
// the listener skeleton and is constructed from ChatServer::MakeConnectionObject).
// This header is the module's include entry point and documents the cross-agent
// dependency:
//
//   extern (implemented by the protocol agent):
//     ChattingPacketParserHandler& ChattingPacketParserHandler::GetInstance();
//     int ChattingPacketParserHandler::ProcessPacket(Session*, char*, int);
//
//   extern statics declared on AccountServer (Servers.h, defined by the
//   chat agent): AuthenticateUserResult / KickUser / ChangeChattingAvailable.
//
// See REPORT_interserver.md §1.2, §2.5, §2.7 and REPORT_chatlogic.md §3.
// ============================================================================
#pragma once
#include "Servers.h"
