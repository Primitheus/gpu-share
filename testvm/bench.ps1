$ErrorActionPreference='Continue'; New-Item -Force -ItemType Directory C:\bench|Out-Null; icacls C:\bench /grant 'Users:(OI)(CI)M'|Out-Null
$l=(Get-Volume -FileSystemLabel BENCH).DriveLetter; Copy-Item ($l+':\*') C:\bench -Force; attrib -R C:\bench\* ; Remove-Item C:\bench\*.txt -EA 0
Set-Content C:\bench\run.cmd "cd /d C:\bench`r`npowercfg /change monitor-timeout-ac 0`r`nd3d11bench.exe d3d.txt 2>d3d.err.txt`r`nb3.exe -1 2 >vk.txt 2>vk.err.txt`r`necho done>done.txt"
$u=(Get-CimInstance Win32_ComputerSystem).UserName
Register-ScheduledTask -Force -TaskName gsbench -Action (New-ScheduledTaskAction -Execute 'C:\bench\run.cmd') -Principal (New-ScheduledTaskPrincipal -UserId $u -LogonType Interactive)|Out-Null
'vulkan-1: '+(Test-Path C:\Windows\System32\vulkan-1.dll); Start-ScheduledTask gsbench
