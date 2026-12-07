# port proxy so lab VMs can reach sliver C2 in WSL
$wslIp = (wsl hostname -I).Trim().Split(' ')[0]
Write-Host "[+] WSL IP: $wslIp"

netsh interface portproxy delete v4tov4 listenport=443 listenaddress=0.0.0.0 2>$null | Out-Null
netsh interface portproxy add v4tov4 `
  listenport=443 listenaddress=0.0.0.0 `
  connectport=443 connectaddress=$wslIp

# allow through windows firewall
New-NetFirewallRule -DisplayName "worm-c2-443" -Direction Inbound `
  -Protocol TCP -LocalPort 443 -Action Allow -ErrorAction SilentlyContinue

Write-Host "[+] portproxy: 0.0.0.0:443 -> ${wslIp}:443"
netsh interface portproxy show v4tov4