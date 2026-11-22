# Shared process boundary. No shell string evaluation; callers supply known paths/arguments.
function Invoke-VerificationSteps {
    param([Parameter(Mandatory=$true)][array]$Steps,[Parameter(Mandatory=$true)][string]$LogDirectory,[string]$SummaryName='verification-summary.json')
    $ErrorActionPreference='Stop'
    New-Item -ItemType Directory -Path $LogDirectory -Force | Out-Null
    $summaryPath=Join-Path $LogDirectory $SummaryName
    $results=[Collections.Generic.List[object]]::new()
    $summary=[ordered]@{startedUtc=[DateTime]::UtcNow.ToString('o');status='running';steps=@()}
    $encoding=[Text.UTF8Encoding]::new($false)
    $save={ $summary.steps=@($results.ToArray());[IO.File]::WriteAllText($summaryPath,($summary|ConvertTo-Json -Depth 6),$encoding) }
    & $save
    foreach($step in $Steps){
        $name=[string]$step.Name
        $record=[ordered]@{name=$name;workingDirectory=[string]$step.WorkingDirectory;exitCode=$null;status='failed';elapsedMs=0;log=$null;error=$null}
        $watch=[Diagnostics.Stopwatch]::StartNew()
        try {
            if($name -notmatch '^[a-zA-Z0-9-]+$'){throw 'Invalid step name'}
            $logPath=Join-Path $LogDirectory ($name+'.log');$record.log=$logPath
            $start=[Diagnostics.ProcessStartInfo]::new()
            $start.FileName=[string]$step.FilePath;$start.Arguments=[string]$step.Arguments
            $start.WorkingDirectory=[string]$step.WorkingDirectory
            $start.UseShellExecute=$false;$start.CreateNoWindow=$true
            $start.RedirectStandardOutput=$true;$start.RedirectStandardError=$true
            $process=[Diagnostics.Process]::new();$process.StartInfo=$start
            try {
                if(!$process.Start()){throw 'Process did not start'}
                $outTask=$process.StandardOutput.ReadToEndAsync();$errTask=$process.StandardError.ReadToEndAsync()
                $process.WaitForExit()
                $record.exitCode=$process.ExitCode
                [IO.File]::WriteAllText($logPath,($outTask.GetAwaiter().GetResult()+"`r`n[stderr]`r`n"+$errTask.GetAwaiter().GetResult()),$encoding)
            } finally {$process.Dispose()}
            if($record.exitCode -ne 0){throw "Process exit code $($record.exitCode)"}
            $record.status='passed'
        } catch {$record.error=$_.Exception.Message}
        $record.elapsedMs=$watch.ElapsedMilliseconds;$watch.Stop();$results.Add([pscustomobject]$record)
        if($record.status -ne 'passed'){
            $summary.status='failed';& $save
            Write-Host "VERIFICATION FAILED: $name; exit=$($record.exitCode); $($record.error)"
            return 1
        }
        & $save
        Write-Host "STEP PASS: $name ($($record.elapsedMs) ms)"
    }
    $summary.status='passed';& $save
    Write-Host "VERIFICATION PASS: $($results.Count) steps; no live DB."
    return 0
}
