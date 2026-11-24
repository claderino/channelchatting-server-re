# add LRDBG_HASH define to Registries.cpp top
p = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\chat\Registries.cpp"
c = open(p, encoding="utf-8").read()
if "LRDBG_HASH" not in c:
    c = "#define LRDBG_HASH\n" + c
    open(p, "w", encoding="utf-8").write(c)
    print("defined")
else:
    print("already")
