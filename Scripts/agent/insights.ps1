# Records nothing: turns an Unreal Insights trace into per-function statistics.
# Trace first with the command of docs/PERF.md plus -trace=cpu,gpu,frame,bookmark -statnamedevents -tracefile=...
# Usage: pwsh Scripts/agent/insights.ps1 [-Top 30]
param([string]$Trace = "Saved/Profiling/insights.utrace", [int]$Top = 30)

$root = (Resolve-Path "$PSScriptRoot/../..").Path -replace '\\', '/'
$full = "$root/$Trace"
$csv = "$root/Saved/Profiling/timers.csv"
$arguments = "-OpenTraceFile=`"$full`" -AutoQuit -NoUI -ABSLOG=`"$root/Saved/Profiling/insights.log`" " +
    "-ExecOnAnalysisCompleteCmd=`"TimingInsights.ExportTimerStatistics $csv`" -log"
Remove-Item $csv -ErrorAction SilentlyContinue
Start-Process 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealInsights.exe' -ArgumentList $arguments -Wait

# Seconds of own time (children excluded) over the whole capture, idle waits left out.
Import-Csv $csv |
    Where-Object { $_.Name -notmatch 'Wait|Sleep|Idle|Stall|Fence|Present|FRenderingThreadTickHeartbeat' } |
    Sort-Object { [double]$_.Excl } -Descending |
    Select-Object -First $Top @{n='own_s';e={'{0,7:N2}' -f [double]$_.Excl}}, @{n='calls';e={$_.Count}}, @{n='name';e={$_.Name}} |
    Format-Table -AutoSize
