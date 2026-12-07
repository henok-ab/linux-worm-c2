# lab — 3 linux VMs

| Host | OS | IP | Role | user |
|------|----|----|------|------|
| wsl  | wsl2 | host LAN IP :443 | sliver C2 | - |
| vm1  | ubuntu 22.04 | 192.168.56.10 | seed (patient zero) | ubuntu |
| vm2  | ubuntu 22.04 | 192.168.56.11 | target | ubuntu |
| vm3  | ubuntu 22.04 | 192.168.56.12 | target | ubuntu |

Connectivity:
- VM -> C2: `nc -vz $C2_HOST 443` must succeed from all 3
- VM -> VM: same subnet, ping must succeed

Snapshots: `clean-baseline` per VM. Restore before each run.

Reset: 