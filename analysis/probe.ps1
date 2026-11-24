$c = New-Object System.Net.Sockets.TcpClient
$c.Connect("127.0.0.1", 10241)
$s = $c.GetStream()
$pkt = [byte[]](18,0, 0x30,0x40, 1,0, 42,0,0,0, 1,0,0,0, 0,0,0,0)
$s.Write($pkt, 0, 18); $s.Flush()
$c.ReceiveTimeout = 3000
$buf = New-Object byte[] 64
try {
    $n = $s.Read($buf, 0, 64)
    "reply n=$n len=$($buf[0] + 256*$buf[1]) type=0x{0:X2}{1:X2}" -f $buf[3], $buf[2]
} catch { "no reply: $($_.Exception.Message)" }
$c.Close()
