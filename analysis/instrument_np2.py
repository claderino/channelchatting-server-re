p = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\framework\NpPacketParser.cpp"
c = open(p, encoding="utf-8").read()
c = c.replace("                if (m_parseMode == PARSE_HEADER)\n                    ParseHeader(seg->GetPacketBuffer(), seg->GetPacketLength());",
              '                fprintf(stderr, "PD seg alloc=%p len=%d\\n", (void*)seg, segLen);\n                if (m_parseMode == PARSE_HEADER)\n                    ParseHeader(seg->GetPacketBuffer(), seg->GetPacketLength());\n                fprintf(stderr, "PD after header\\n");', 1)
c = c.replace("                seg->Release();", '                seg->Release();\n                fprintf(stderr, "PD seg released\\n");', 1)
c = c.replace("        m_prevPacket = m_packetPool->AllocPacket(remain);", '        fprintf(stderr, "PD stash remain=%d\\n", remain);\n        m_prevPacket = m_packetPool->AllocPacket(remain);', 1)
open(p, "w", encoding="utf-8").write(c)
print("ok")
