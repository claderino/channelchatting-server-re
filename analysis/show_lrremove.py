p = r"C:\serverside_re\channelchatting\ChannelChattingServer\src\chat\ChatDomainBridge.cpp"
c = open(p, encoding="utf-8").read()
old = """    bool LoginReq_Remove(ncUuid uuid, int code)"""
i = c.find(old)
assert i >= 0
# find the function body
j = c.find("{", i)
body_end = c.find("}", j)
seg = c[i:body_end+1]
print("CURRENT:", seg)
