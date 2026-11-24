import re, sys
src = open(r"C:\serverside_re\channelchatting\analysis\disasm_readable.txt", encoding="utf-8", errors="replace").read().splitlines()
lo = 238267 - 1  # 0-based
out = []
for l in src[lo:lo + 130]:
    out.append(l[:210])
sys.stdout.buffer.write(("\n".join(out) + "\n").encode("utf-8", errors="replace"))
