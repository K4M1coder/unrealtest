# Capture only the current Unreal game. Elevate the signed tracer alone if requested.
param([switch]$Elevate, [ValidateRange(1,600)][int]$Seconds = 120)
$ErrorActionPreference = 'Stop'
python "$PSScriptRoot\presentmon.py"
if ($LASTEXITCODE -ne 0) { throw 'PresentMon verification failed' }
$exe = Join-Path $env:LOCALAPPDATA 'Programs\PresentMon\PresentMon-2.6.1-x64.exe'
if ((Get-AuthenticodeSignature $exe).Status -ne 'Valid') { throw 'Invalid signature' }
$game = @(Get-Process -Name UnrealEditor -ErrorAction SilentlyContinue)
if ($game.Count -ne 1) { throw 'Start exactly one UnrealEditor game before capturing' }
$dir = Join-Path $PSScriptRoot '..\..\Saved\PresentMon'
New-Item -ItemType Directory -Force -Path $dir | Out-Null
$out = Join-Path $dir ("vsync-{0}-{1}.csv" -f (Get-Date -Format yyyyMMdd-HHmmss),$PID)
$options = @{ FilePath=$exe; WindowStyle='Hidden'; PassThru=$true
    ArgumentList="--process_id $($game[0].Id) --session_name Planet$PID --timed $Seconds --terminate_after_timed --terminate_on_proc_exit --no_console_stats --v2_metrics --qpc_time --output_file `"$out`"" }
if ($Elevate) { $options.Verb = 'RunAs' }
$trace = Start-Process @options
if (!$trace.WaitForExit(($Seconds + 20) * 1000)) { throw 'PresentMon timeout' }
if ($trace.ExitCode -ne 0) { throw "PresentMon exit $($trace.ExitCode). For ETW access try -Elevate." }
if (!(Get-Content -LiteralPath $out -TotalCount 2 | Select-Object -Skip 1)) { throw 'No frame captured' }
Write-Output $out
