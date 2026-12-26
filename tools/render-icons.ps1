# Draws the logo at every size the app needs. Run with: pwsh -STA -File render-icons.ps1 -Out <folder>
param([string]$Out = "$PSScriptRoot\..\assets\art")
Add-Type -AssemblyName PresentationCore, WindowsBase
New-Item -ItemType Directory -Force $Out | Out-Null
$right = 'M398,128 C408.5,128 415,138.800 410.300,148.200 L296.500,375.800 C279.800,409.200 232.200,409.200 215.500,375.800 L201.200,347.200 C196.600,338 196.800,327.100 201.700,318 L292.400,149.500 C299.400,136.300 313,128 328,128 Z'
$left = 'M114,128 C103.500,128 97,138.800 101.700,148.200 L215.500,375.800 C223.800,392.500 239.900,400.850 256,400.850 C264,400.850 271.300,398.800 277.800,395 L219.200,149.500 C212.300,136.300 198.600,128 183.700,128 Z'
function Brush($x1, $y1, $x2, $y2, $stops) {
	$g = [Windows.Media.LinearGradientBrush]::new()
	$g.MappingMode = 'Absolute'
	$g.StartPoint = [Windows.Point]::new($x1, $y1)
	$g.EndPoint = [Windows.Point]::new($x2, $y2)
	foreach ($s in $stops) { $g.GradientStops.Add([Windows.Media.GradientStop]::new([Windows.Media.ColorConverter]::ConvertFromString($s[0]), $s[1])) }
	$g
}
function Get-Png([int]$size, [string]$shape, [double]$scale = 1, [string]$mono) {
	$v = [Windows.Media.DrawingVisual]::new()
	$c = $v.RenderOpen()
	$c.PushTransform([Windows.Media.ScaleTransform]::new($size / 512, $size / 512))
	$bg = Brush 72 24 440 488 @(@('#8B6CFF', 0), @('#5B3DF0', .55), @('#34209E', 1))
	if ($shape -eq 'round') { $c.DrawEllipse($bg, $null, [Windows.Point]::new(256, 256), 256, 256) }
	elseif ($shape -eq 'square') { $c.DrawRoundedRectangle($bg, $null, [Windows.Rect]::new(0, 0, 512, 512), 118, 118) }
	$c.PushTransform([Windows.Media.ScaleTransform]::new($scale, $scale, 256, 256))
	$c.PushTransform([Windows.Media.TranslateTransform]::new(0, -8))
	$c.DrawGeometry((Brush 396 128 236 392 @(@('#C8FFFFFF', 0), @('#80C9BAFF', 1))), $null, [Windows.Media.Geometry]::Parse($right))
	$c.DrawGeometry((Brush 118 138 270 392 @(@('#FFFFFFFF', 0), @('#FFE4DCFF', 1))), $null, [Windows.Media.Geometry]::Parse($left))
	$c.Close()
	$t = [Windows.Media.Imaging.RenderTargetBitmap]::new($size, $size, 96, 96, [Windows.Media.PixelFormats]::Pbgra32)
	$t.Render($v)
	$e = [Windows.Media.Imaging.PngBitmapEncoder]::new()
	$e.Frames.Add([Windows.Media.Imaging.BitmapFrame]::Create($t))
	$m = [IO.MemoryStream]::new(); $e.Save($m)
	, $m.ToArray()
}
function Save-Ico($path, $sizes) {
	$images = $sizes | ForEach-Object { , (Get-Png $_ 'square' $(if ($_ -le 32) { 1.12 } else { 1 })) }
	$m = [IO.MemoryStream]::new(); $w = [IO.BinaryWriter]::new($m)
	$w.Write([uint16]0); $w.Write([uint16]1); $w.Write([uint16]$sizes.Count)
	$offset = 6 + 16 * $sizes.Count
	for ($i = 0; $i -lt $sizes.Count; $i++) {
		$s = $sizes[$i] % 256
		$w.Write([byte]$s); $w.Write([byte]$s); $w.Write([byte]0); $w.Write([byte]0)
		$w.Write([uint16]1); $w.Write([uint16]32); $w.Write([uint32]$images[$i].Length); $w.Write([uint32]$offset)
		$offset += $images[$i].Length
	}
	foreach ($image in $images) { $w.Write($image) }
	[IO.File]::WriteAllBytes($path, $m.ToArray())
}
foreach ($s in 16, 32, 48, 64, 128, 256, 512) {
	$k = if ($s -le 32) { 1.12 } else { 1 }
	[IO.File]::WriteAllBytes("$Out\icon$s.png", (Get-Png $s 'square' $k))
	[IO.File]::WriteAllBytes("$Out\icon$s@2x.png", (Get-Png ($s * 2) 'square' $k))
}
[IO.File]::WriteAllBytes("$Out\icon_round512@2x.png", (Get-Png 1024 'round' .92))
[IO.File]::WriteAllBytes("$Out\logo_256.png", (Get-Png 256 'round' .92))
[IO.File]::WriteAllBytes("$Out\logo_256_no_margin.png", (Get-Png 256 'round' .92))
Save-Ico "$Out\icon.ico" @(16, 20, 24, 32, 40, 48, 64, 128, 256)
Save-Ico "$Out\icon256.ico" @(256)
Get-ChildItem $Out | ForEach-Object { "$($_.Length) $($_.Name)" }
