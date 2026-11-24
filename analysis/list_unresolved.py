import re
raw = open(r"C:\serverside_re\channelchatting\analysis\build_out.txt", "rb").read()
data = raw.decode("utf-16-le", errors="replace") if raw[:2] == b"\xff\xfe" else raw.decode("utf-8", errors="replace")
errs = [l for l in data.splitlines() if "error" in l]
syms = sorted(set(re.findall(r'unresolved external symbol "(.+?)"', data)))
print(len(errs), "error lines;", len(syms), "unresolved")
for l in errs[:15]:
    print(l[:170])
print("--- unresolved ---")
for s in syms[:40]:
    print(s[:160])
