$p = New-Object System.IO.Ports.SerialPort 'COM5', 115200
$p.ReadTimeout = 8000
$p.Open()
Start-Sleep -Seconds 5
Write-Host $p.ReadExisting()
$p.Close()
