$ErrorActionPreference='Stop'
$root=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
. (Join-Path $root 'tools/verification-steps.ps1')
$steps=[Collections.Generic.List[object]]::new()
foreach($name in @('regressions','server-combat-boundary','pixel-text','resident-dialogue-content','resident-quest-filter','resident-quest-map','resident-quest-tracking','resident-quest-log','pashmina-experience','content-boundaries','resident-experience','resident-experience-guidance','field-journal','field-content','chat','town-walk-quest','field-map','sprite-frames','wardrobe-ui','display','travel-client')){
    $script=Join-Path $root "tests/run-$name.cmd"
    $steps.Add([pscustomobject]@{Name="resident-queue-$name";FilePath=$env:ComSpec;Arguments=('/d /s /c ""'+$script+'""');WorkingDirectory=$root})
}
foreach($configuration in @('Debug','Release')){
    $steps.Add([pscustomobject]@{Name="resident-queue-native-$configuration";FilePath='msbuild.exe';Arguments=('"'+(Join-Path $root 'TP_2023192003_CLIENT/TP_2023192003_CLIENT.sln')+'" /p:Configuration='+$configuration+' /p:Platform=x64 /v:minimal');WorkingDirectory=$root})
}
$code=Invoke-VerificationSteps -Steps $steps.ToArray() -LogDirectory (Join-Path $root 'build/tests') -SummaryName 'resident-queue-summary.json'
exit $code
