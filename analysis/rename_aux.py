import os, glob
src = r"C:\serverside_re\channelchatting\ChannelChattingServer\src"
aux = os.path.join(src, "aux")
new = os.path.join(src, "auxclients")
# python can see it even though git/CreateFile can't
print("exists:", os.path.isdir(aux))
os.rename(aux, new)
print("renamed:", os.path.isdir(new), os.listdir(new))
