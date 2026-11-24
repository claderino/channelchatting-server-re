import re, sys
files = [
    (r"C:\serverside_re\channelchatting\ChannelChattingServer\src\protocol\ChattingPacketParserHandler.cpp", "HANDLER"),
    (r"C:\serverside_re\channelchatting\ChannelChattingServer\src\chat\Domain.h", "DOMAIN"),
]
for p, tag in files:
    src = open(p, encoding="utf-8", errors="replace").read()
    m = re.search(r"class User\s*\n?\{", src)
    if not m:
        m = re.search(r"// class User\b[^\n]*\nclass User\b", src)
    i = m.start() if m else -1
    print("=====", tag, "at", i)
    if i >= 0:
        seg = src[i:i + 2200]
        for l in seg.splitlines():
            if re.search(r"\+0x|_pad|class |uint|wchar_t|bool |int32|long |Array|ncUuid", l):
                sys.stdout.buffer.write((l[:110] + "\n").encode("utf-8", errors="replace"))
            if l.strip() == "};":
                break
