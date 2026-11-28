param([ValidateRange(1,10000)][int]$Clients=301)
$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$serverExe=Join-Path $root 'build/tests/isolated_gui_server.exe'
$guiExe=Join-Path $root 'build/tests/isolated-gui/STRESS_TEST.exe'
if(!(Test-Path $serverExe) -or !(Test-Path $guiExe)){throw 'Build with tests/build-isolated-gui-load.cmd first.'}
if(Get-NetTCPConnection -LocalPort 33092 -State Listen -ErrorAction SilentlyContinue){throw 'Isolated port already in use.'}
if((Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory -lt 5242880){throw 'Insufficient starting RAM for the isolated ramp.'}
$dir=Join-Path $root ('build/tests/isolated-gui-'+[guid]::NewGuid().ToString('N'))
$null=New-Item -ItemType Directory -Path $dir
$server=$null;$gui=$null
$saved=@{}
foreach($key in @('GMSEV_GUI_ISOLATED','GMSEV_LOAD_ATTEMPTS','GMSEV_MONSTER_COUNT','GMSEV_TRACE_FILE','GMSEV_GUI_CAPTURE_DIR')){$saved[$key]=[Environment]::GetEnvironmentVariable($key,'Process')}
try {
    $env:GMSEV_GUI_ISOLATED='1';$env:GMSEV_LOAD_ATTEMPTS="$Clients";$env:GMSEV_MONSTER_COUNT='3';$env:GMSEV_TRACE_FILE=$null
    $env:GMSEV_GUI_CAPTURE_DIR=$dir
    $server=Start-Process $serverExe -WorkingDirectory (Join-Path $root 'TP_2023192003/TP_2023192003') -WindowStyle Hidden -PassThru -RedirectStandardOutput (Join-Path $dir 'server.log') -RedirectStandardError (Join-Path $dir 'server-error.log')
    $deadline=[DateTime]::UtcNow.AddSeconds(30)
    while(!(Select-String -Path (Join-Path $dir 'server.log') -SimpleMatch '[READY] Isolated IOCP server' -Quiet)){
        if($server.HasExited -or [DateTime]::UtcNow -gt $deadline){throw "Isolated server failed readiness: $dir"}
        Start-Sleep -Milliseconds 100
    }
    $gui=Start-Process $guiExe -WorkingDirectory $root -WindowStyle Hidden -PassThru -RedirectStandardOutput (Join-Path $dir 'gui.log') -RedirectStandardError (Join-Path $dir 'gui-error.log')
    Write-Output "Run directory: $dir"
    $end=[DateTime]::UtcNow.AddSeconds(60+[math]::Ceiling($Clients/20))
    while(!$gui.WaitForExit(1000)){
        if($server.HasExited){throw "Isolated server exited: $dir"}
        if([DateTime]::UtcNow -gt $end){throw "GUI timed out: $dir"}
        $free=(Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory
        if($free -lt 4194304){throw "Memory guard: free RAM $([math]::Round($free/1024)) MiB; $dir"}
    }
    $result=Select-String -Path (Join-Path $dir 'gui.log') -Pattern '^GUI_RESULT ' | Select-Object -Last 1
    Write-Output "$dir"
    Write-Output $result.Line
    if($gui.ExitCode -ne 0 -or $result.Line -notmatch '^GUI_RESULT passed=1 '){throw "GUI validation failed: $dir"}
}
finally {
    foreach($proc in @($gui,$server)){if($proc -and !$proc.HasExited){Stop-Process -InputObject $proc -ErrorAction SilentlyContinue}}
    foreach($key in $saved.Keys){[Environment]::SetEnvironmentVariable($key,$saved[$key],'Process')}
}
