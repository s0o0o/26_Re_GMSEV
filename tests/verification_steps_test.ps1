param([string]$ProbeCase='')
$ErrorActionPreference='Stop'
$root=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
. (Join-Path $root 'tools/verification-steps.ps1')
$space=Join-Path $root 'build/tests/verification fixtures with spaces'
New-Item -ItemType Directory -Path $space -Force|Out-Null
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'fixtures/verification-success.cmd') -Destination $space
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'fixtures/verification-failure.cmd') -Destination $space
Copy-Item -LiteralPath (Join-Path $root 'build/tests/verification_exit_fixture.exe') -Destination $space
function Step($name,$file,$arguments){[pscustomobject]@{Name=$name;FilePath=$file;Arguments=$arguments;WorkingDirectory=$space}}
$success=Step 'success' $env:ComSpec ('/d /s /c ""'+(Join-Path $space 'verification-success.cmd')+'""')
$cases=@('positive','negative','missing','success');if($ProbeCase){$cases=@($ProbeCase)}
foreach($case in $cases){
    $steps=@($success)
    if($case -eq 'positive'){$steps+=Step 'fail' $env:ComSpec ('/d /s /c ""'+(Join-Path $space 'verification-failure.cmd')+'""')}
    if($case -eq 'negative'){$steps+=Step 'fail' (Join-Path $space 'verification_exit_fixture.exe') '-1073740791'}
    if($case -eq 'missing'){$steps+=Step 'fail' (Join-Path $space 'no-such-executable.exe') ''}
    $steps+=Step 'sentinel' $env:ComSpec ('/d /s /c ""'+(Join-Path $space 'verification-success.cmd')+'""')
    $dir=Join-Path $root "build/tests/verification-$case"
    $actual=Invoke-VerificationSteps -Steps $steps -LogDirectory $dir
    if($ProbeCase){exit $actual}
    $summary=Get-Content -Raw -LiteralPath (Join-Path $dir 'verification-summary.json')|ConvertFrom-Json
    if($case -eq 'success'){if($actual -ne 0 -or $summary.status -ne 'passed' -or $summary.steps[-1].name -ne 'sentinel'){throw 'Success lost'}}
    else {if($actual -ne 1 -or $summary.status -ne 'failed' -or $summary.steps.Count -ne 2 -or $summary.steps[-1].name -ne 'fail'){throw 'Failure/sentinel boundary lost'}}
    if($case -eq 'positive' -and $summary.steps[-1].exitCode -ne 7){throw 'Positive exit lost'}
    if($case -eq 'negative' -and $summary.steps[-1].exitCode -ne -1073740791){throw 'Negative exit lost'}
    $log=Get-Content -Raw -LiteralPath (Join-Path $dir 'success.log')
    if($log -notmatch 'batch stdout' -or $log -notmatch 'batch stderr' -or !$log.Contains($space)){throw 'stdout/stderr/cwd lost'}
    $start=[Diagnostics.ProcessStartInfo]::new();$start.FileName='powershell.exe'
    $start.Arguments='-NoProfile -ExecutionPolicy Bypass -File "'+$PSCommandPath+'" -ProbeCase '+$case
    $start.UseShellExecute=$false;$start.CreateNoWindow=$true;$start.RedirectStandardOutput=$true;$start.RedirectStandardError=$true
    $child=[Diagnostics.Process]::Start($start);$out=$child.StandardOutput.ReadToEndAsync();$err=$child.StandardError.ReadToEndAsync();$child.WaitForExit()
    $text=$out.GetAwaiter().GetResult()+$err.GetAwaiter().GetResult();$exit=$child.ExitCode;$child.Dispose()
    if($case -eq 'success'){if($exit -ne 0 -or $text -notmatch 'VERIFICATION PASS:'){throw 'Top-level success lost'}}
    elseif($exit -ne 1 -or $text -notmatch 'VERIFICATION FAILED:' -or $text -match 'VERIFICATION PASS:'){throw 'Top-level failure/PASS boundary lost'}
}
$dir=Join-Path $root 'build/tests/verification-positive'
$actual=Invoke-VerificationSteps -Steps @($success) -LogDirectory $dir
$fresh=Get-Content -Raw (Join-Path $dir 'verification-summary.json')|ConvertFrom-Json
if($actual -ne 0 -or $fresh.status -ne 'passed' -or $fresh.steps.Count -ne 1){throw 'Stale summary not replaced'}
Write-Host 'Verification runner positive/negative/start failure/sentinel/cwd spaces/stdout+stderr PASS'
