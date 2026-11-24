import sys
src = open(r"C:\serverside_re\channelchatting\analysis\REPORT_chatlogic.md", encoding="utf-8", errors="replace").read()
i = src.find("### 3.1")
if i < 0:
    i = src.find("ProcessPacket")
sys.stdout.buffer.write(src[i:i + 4200].encode("utf-8", errors="replace"))
