import re

def clean(path, keys):
    c = open(path, encoding="utf-8").read()
    out = [l for l in c.splitlines(keepends=True) if not any(k in l for k in keys)]
    open(path, "w", encoding="utf-8").write("".join(out))
    print(path.split("\\")[-1], "cleaned")

clean(r"C:\serverside_re\channelchatting\ChannelChattingServer\src\protocol\ChattingPacketParserHandler.cpp",
      ["SRDBG", "CHATDBG"])
clean(r"C:\serverside_re\channelchatting\ChannelChattingServer\src\InteropGlue.cpp",
      ["BCASTDBG"])
clean(r"C:\serverside_re\channelchatting\analysis\e2e_full.cpp",
      ['printf("B login len='])
