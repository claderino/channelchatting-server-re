p = r"C:\serverside_re\channelchatting\analysis\make_npdgb.py"
c = open(p).read()
c = c.replace("work->GetPacketLength())", "work->GetPacketLength())")
# fix the total reference: replace the bad print with one using GetPacketLength
c = c.replace('fprintf(stderr, "work=%p total=%d\\n", (void*)work, total);',
              'fprintf(stderr, "work=%p total=%d\\n", (void*)work, work->GetPacketLength());')
open(p, "w", encoding="utf-8").write(c)
print("ok")
