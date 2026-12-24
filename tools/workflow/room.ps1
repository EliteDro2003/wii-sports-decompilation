# room.ps1: waits for room on the PC, then prints how many build jobs to use.
# Exit code 1 when the PC stays busy. Tune the values below for the machine.
param(
  [double]$MinFreeGB = 6,     # do not start a build with less free memory
  [int]$MaxCpu = 85,          # do not start a build above this CPU load (percent)
  [int]$Tries = 30,           # about 16 seconds each, so 30 is 8 minutes
  [int]$JobsIdle = 6,         # jobs when the load is under 50%
  [int]$JobsShared = 4,       # jobs when the load is under 75%
  [int]$JobsBusy = 2          # jobs otherwise
)
for ($n = 0; ; $n++) {
  $cpu = (1..3 | ForEach-Object { (Get-CimInstance Win32_Processor).LoadPercentage; Start-Sleep 1 } | Measure-Object -Average).Average
  $ram = (Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory / 1MB
  if ($ram -ge $MinFreeGB -and $cpu -lt $MaxCpu) { break }
  if ($n -ge $Tries) { [Console]::Error.WriteLine("busy: cpu $cpu, free $ram GB"); exit 1 }
  Start-Sleep 13
}
[Console]::Error.WriteLine(("cpu {0:n0}%, free {1:n1} GB" -f $cpu, $ram))
if ($cpu -lt 50) { $JobsIdle } elseif ($cpu -lt 75) { $JobsShared } else { $JobsBusy }
