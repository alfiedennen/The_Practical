$ips = 1..254
foreach ($i in $ips) {
    $ip = "192.168.0.$i"
    try {
        $wc = New-Object System.Net.WebClient
        $wc.Headers.Add("User-Agent", "Mozilla/5.0")
        $uri = "http://${ip}/api/state"
        $r = $wc.DownloadString($uri)
        if ($r -match 'cct') {
            Write-Output "FOUND ESP32 at: $ip"
            Write-Output "Response: $r"
        }
    } catch {
        # timeout or connection refused - skip
    }
}
Write-Output "Scan complete."
