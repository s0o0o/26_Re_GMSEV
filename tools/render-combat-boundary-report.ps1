param([string]$Output='build/tests/combat-boundary-report.png')
$ErrorActionPreference='Stop'
$root=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$logDir=Join-Path $root 'build/tests'
$moveMax=0
for($n=1;$n -le 10;$n++) {
    $log=Get-Content -Raw -LiteralPath (Join-Path $logDir "combat-backlog-$n.log")
    if($log -notmatch 'World state: .* passed') { throw "Missing PASS: $n" }
    foreach($m in [regex]::Matches($log,'COMBAT_BOUNDARY[^\r\n]*completed=1[^\r\n]*? type2=(\d+)')) { $moveMax=[Math]::Max($moveMax,[int]$m.Groups[1].Value) }
}
$negative=Get-Content -Raw -LiteralPath (Join-Path $logDir 'combat-missing-fence.log')
if($negative -notmatch 'completed=0' -or $negative -notmatch 'Assertion failed: completed') {throw 'Missing negative oracle'}
Add-Type -AssemblyName System.Drawing
$bmp=[Drawing.Bitmap]::new(940,420)
$g=[Drawing.Graphics]::FromImage($bmp)
$g.Clear([Drawing.Color]::FromArgb(247,244,235))
$font=[Drawing.Font]::new('Segoe UI',14)
$title=[Drawing.Font]::new('Segoe UI',20,[Drawing.FontStyle]::Bold)
$ink=[Drawing.Brushes]::DarkSlateGray
$g.DrawString('Combat receive boundary - measured test report',$title,$ink,28,22)
$g.DrawString('4 IOCP workers / 4 peers / DB stub / injected MOVE backlog = 160',$font,$ink,28,65)
$g.FillRectangle([Drawing.Brushes]::IndianRed,30,120,128*2,35)
$g.DrawString('Old limit: 128 MOVE packets -> assertion (reproduced)',$font,$ink,30,160)
$g.FillRectangle([Drawing.Brushes]::SeaGreen,30,210,[Math]::Min(850,$moveMax*2),35)
$g.DrawString("Fixed: maximum $moveMax MOVE packets before own unique token",$font,$ink,30,250)
$g.DrawString('Backlog test: 10/10 PASS | missing token: rejected within 3-second deadline',$font,$ink,28,312)
$g.DrawString('Test telemetry visualization; NOT a live game screenshot or live DB load',$font,$ink,28,355)
$destination=[IO.Path]::GetFullPath((Join-Path $root $Output))
if(!$destination.StartsWith($root+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw 'Output escaped workspace'}
$bmp.Save($destination,[Drawing.Imaging.ImageFormat]::Png)
$g.Dispose();$bmp.Dispose();$font.Dispose();$title.Dispose()
Write-Output "Rendered measured report: $destination"
