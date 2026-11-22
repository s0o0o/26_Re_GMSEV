param([string]$SummaryPath='build/tests/resident-queue-summary.json',[string]$Output='build/tests/verification-pipeline-report.png')
$ErrorActionPreference='Stop'
$root=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$summary=Get-Content -Raw -LiteralPath (Join-Path $root $SummaryPath)|ConvertFrom-Json
if($summary.status -ne 'passed'){throw 'Cannot render unfinished verification as passed'}
Add-Type -AssemblyName System.Drawing
$bmp=[Drawing.Bitmap]::new(1020,190+28*$summary.steps.Count)
$g=[Drawing.Graphics]::FromImage($bmp);$g.Clear([Drawing.Color]::FromArgb(247,244,235))
$font=[Drawing.Font]::new('Consolas',12);$title=[Drawing.Font]::new('Segoe UI',19,[Drawing.FontStyle]::Bold)
$g.DrawString('Verification pipeline - actual process results',$title,[Drawing.Brushes]::DarkSlateGray,24,18)
$g.DrawString('DB stub + production renderer fixtures; NOT live game / live DB',$font,[Drawing.Brushes]::DarkSlateGray,24,60)
$g.DrawString('STEP                                                EXIT     ELAPSED ms',$font,[Drawing.Brushes]::DarkSlateGray,24,100)
$y=130
foreach($step in $summary.steps){
    if($step.status -ne 'passed' -or $step.exitCode -ne 0){throw 'Invalid passed summary'}
    $line=('{0,-51} {1,4} {2,12}' -f $step.name,$step.exitCode,$step.elapsedMs)
    $g.DrawString($line,$font,[Drawing.Brushes]::DarkGreen,24,$y);$y+=28
}
$destination=[IO.Path]::GetFullPath((Join-Path $root $Output))
if(!$destination.StartsWith($root+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw 'Output escaped workspace'}
$bmp.Save($destination,[Drawing.Imaging.ImageFormat]::Png);$g.Dispose();$bmp.Dispose();$font.Dispose();$title.Dispose()
Write-Output "Rendered actual verification report: $destination"
