# Draws the animated banners of the README and of the author's profile.
# GitHub shows an SVG as a picture, so there are no scripts, only CSS and SMIL.
param([string]$Docs = "$PSScriptRoot\..\docs\images", [string]$Profile = '')
$ErrorActionPreference = 'Stop'
$inv = [Globalization.CultureInfo]::InvariantCulture
Add-Type -AssemblyName PresentationCore, PresentationFramework, WindowsBase
function Measure-Text($text, $size) {
	$face = [Windows.Media.Typeface]::new('Segoe UI Variable Display, Segoe UI')
	[Windows.Media.FormattedText]::new($text, $inv, 'LeftToRight', $face, $size, [Windows.Media.Brushes]::Black, 1).Width
}
function N($x) { ([double]$x).ToString('0.####', $inv) }

$font = "font-family=`"'Segoe UI Variable Display','Segoe UI',Inter,system-ui,-apple-system,sans-serif`""
$defs = '<linearGradient id="bg" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#8B6CFF"/><stop offset=".55" stop-color="#5B3DF0"/><stop offset="1" stop-color="#34209E"/></linearGradient><linearGradient id="l" x1=".1" y1="0" x2=".9" y2="1"><stop offset="0" stop-color="#fff"/><stop offset="1" stop-color="#E4DCFF"/></linearGradient><linearGradient id="r" x1="1" y1="0" x2=".1" y2="1"><stop offset="0" stop-color="#fff" stop-opacity=".78"/><stop offset="1" stop-color="#C9BAFF" stop-opacity=".5"/></linearGradient><linearGradient id="shine"><stop offset="0" stop-color="#fff" stop-opacity="0"/><stop offset=".5" stop-color="#fff" stop-opacity=".16"/><stop offset="1" stop-color="#fff" stop-opacity="0"/></linearGradient>'
$right = 'M398 128C408.500 128 415 138.800 410.300 148.200L296.500 375.800C279.800 409.200 232.200 409.200 215.500 375.800L201.200 347.200C196.600 338 196.800 327.100 201.700 318L292.400 149.500C299.400 136.300 313 128 328 128Z'
$left = 'M114 128C103.500 128 97 138.800 101.700 148.200L215.500 375.800C223.800 392.500 239.900 400.850 256 400.850C264 400.850 271.300 398.800 277.800 395L219.200 149.500C212.300 136.300 198.600 128 183.700 128Z'
# The two veils sway around the point where they meet.
$mark = "<g transform=`"translate(0 -8)`"><path fill=`"url(#r)`" d=`"$right`"><animateTransform attributeName=`"transform`" type=`"rotate`" values=`"0 250 395;5 250 395;0 250 395;-2 250 395;0 250 395`" dur=`"7s`" repeatCount=`"indefinite`" calcMode=`"spline`" keySplines=`".4 0 .6 1;.4 0 .6 1;.4 0 .6 1;.4 0 .6 1`"/></path><path fill=`"url(#l)`" d=`"$left`"><animateTransform attributeName=`"transform`" type=`"rotate`" values=`"0 256 395;-3 256 395;0 256 395;1.500 256 395;0 256 395`" dur=`"7s`" repeatCount=`"indefinite`" calcMode=`"spline`" keySplines=`".4 0 .6 1;.4 0 .6 1;.4 0 .6 1;.4 0 .6 1`"/></path></g>"
$css = '.in{opacity:0;animation:in .7s cubic-bezier(.2,.8,.2,1) forwards}@keyframes in{from{opacity:0;transform:translateY(18px)}to{opacity:1;transform:none}}.spin{transform-box:fill-box;transform-origin:center;animation:spin 40s linear infinite}@keyframes spin{to{transform:rotate(360deg)}}.bob{animation:bob 7s ease-in-out infinite alternate}@keyframes bob{to{transform:translateY(20px)}}.caret{animation:caret 1s steps(1) infinite}@keyframes caret{50%{opacity:0}}@media (prefers-reduced-motion:reduce){.in,.spin,.bob,.caret{animation:none;opacity:1}}'

# Phrases are typed and erased one after another. textLength fixes the width,
# so the caret stays at the last letter with any font.
function Get-Typing($x, $y, $size, $color, $phrases, $seconds = 5) {
	$count = $phrases.Count
	$total = $count * $seconds
	$clips = ''; $texts = ''
	$times = [Collections.Generic.List[string]]::new(); $places = [Collections.Generic.List[string]]::new()
	for ($i = 0; $i -lt $count; $i++) {
		$width = [Math]::Round((Measure-Text $phrases[$i] $size))
		$at = $i / $count; $part = 1 / $count
		$keys = @($at, ($at + $part * .36), ($at + $part * .8), ($at + $part * .97))
		$list = "0;$(($keys | ForEach-Object { N $_ }) -join ';');1"
		$clips += "<clipPath id=`"t$i`"><rect x=`"$x`" y=`"$($y - $size)`" height=`"$(N ($size * 1.5))`" width=`"0`"><animate attributeName=`"width`" values=`"0;0;$width;$width;0;0`" keyTimes=`"$list`" dur=`"${total}s`" repeatCount=`"indefinite`"/></rect></clipPath>"
		$texts += "<text clip-path=`"url(#t$i)`" x=`"$x`" y=`"$y`" textLength=`"$width`" lengthAdjust=`"spacingAndGlyphs`" font-size=`"$size`" fill=`"$color`">$($phrases[$i])</text>"
		foreach ($k in $keys) { $times.Add((N $k)) }
		$places.Add("$x"); $places.Add("$($x + $width + 4)"); $places.Add("$($x + $width + 4)"); $places.Add("$x")
	}
	$times.Add('1'); $places.Add("$x")
	$caret = "<rect class=`"caret`" x=`"$x`" y=`"$(N ($y - $size * .86))`" width=`"3`" height=`"$(N ($size * 1.1))`" rx=`"1.500`" fill=`"#8B6CFF`"><animate attributeName=`"x`" values=`"$($places -join ';')`" keyTimes=`"$($times -join ';')`" dur=`"${total}s`" repeatCount=`"indefinite`"/></rect>"
	"<defs>$clips</defs>$texts$caret"
}
function Get-Shine($width, $height, $seconds, $delay = 0) {
	"<rect y=`"0`" width=`"260`" height=`"$height`" fill=`"url(#shine)`" transform=`"skewX(-18)`" x=`"-400`"><animate attributeName=`"x`" values=`"-400;$($width + 200);$($width + 200)`" keyTimes=`"0;.35;1`" dur=`"${seconds}s`" begin=`"${delay}s`" repeatCount=`"indefinite`"/></rect>"
}
function Save($folder, $name, $width, $height, $label, $body) {
	$svg = "<svg xmlns=`"http://www.w3.org/2000/svg`" width=`"$width`" height=`"$height`" viewBox=`"0 0 $width $height`" role=`"img`" aria-label=`"$label`"><style>$css</style><defs>$defs</defs>$body</svg>`n"
	[void][xml]$svg
	New-Item -ItemType Directory -Force $folder | Out-Null
	[IO.File]::WriteAllText("$folder\$name.svg", $svg)
	"$name $($svg.Length)"
}

$waves = "<path fill=`"#5B3DF0`" opacity=`".55`"><animate attributeName=`"d`" dur=`"13s`" repeatCount=`"indefinite`" calcMode=`"spline`" keySplines=`".4 0 .6 1;.4 0 .6 1`" values=`"M760 -40H1010L1180 420H840C900 300 830 120 760 -40Z;M700 -40H980L1130 420H790C930 290 760 150 700 -40Z;M760 -40H1010L1180 420H840C900 300 830 120 760 -40Z`"/></path><path fill=`"#8B6CFF`" opacity=`".38`"><animate attributeName=`"d`" dur=`"10s`" repeatCount=`"indefinite`" calcMode=`"spline`" keySplines=`".4 0 .6 1;.4 0 .6 1`" values=`"M1240 -40H1040C960 90 900 260 800 420H1000C1110 300 1200 130 1240 -40Z;M1290 -40H1080C940 120 960 240 850 420H1060C1130 280 1260 160 1290 -40Z;M1240 -40H1040C960 90 900 260 800 420H1000C1110 300 1200 130 1240 -40Z`"/></path>"
Save $Docs 'banner' 1200 360 'Veilgram, a Telegram client for Windows' @"
<clipPath id="c"><rect width="1200" height="360" rx="36"/></clipPath><g clip-path="url(#c)"><rect width="1200" height="360" fill="#17132A"/>$waves
<g class="in"><g transform="translate(72 92) scale(.344)"><rect width="512" height="512" rx="118" fill="url(#bg)"/>$mark</g></g>
<g $font><g class="in" style="animation-delay:.15s"><text x="292" y="176" font-size="84" font-weight="700" fill="#fff" letter-spacing="-2">Veilgram</text></g>$(Get-Typing 296 236 28 '#CFC6F5' @('Telegram client for Windows', 'Tor is built in', 'Encrypted chats', 'Plugins from exteraGram', 'An assistant with any AI model') 4)</g>$(Get-Shine 1200 360 9 1)</g>
"@

# Three little windows, messages come one by one.
function Get-Window($shift, $c) {
	$lines = ''
	foreach ($i in 0..2) {
		$y = 70 + $i * 54
		$tint = if ($i) { $c.line } else { $c.activeLine }
		$lines += "<circle cx=`"38`" cy=`"$y`" r=`"16`" fill=`"$($c.faces[$i])`"/><path d=`"M64 $($y - 7)h$(62, 54, 70 | Select-Object -Index $i)M64 $($y + 8)h$(44, 72, 38 | Select-Object -Index $i)`" stroke=`"$tint`" stroke-width=`"5`" stroke-linecap=`"round`"/>"
	}
	$bubbles = ''
	$places = @(@(184, 62, 128, 38, 'in'), @(236, 110, 130, 54, 'out'), @(184, 174, 96, 34, 'in'), @(270, 218, 96, 34, 'out'))
	foreach ($i in 0..3) {
		$b = $places[$i]
		$start = .06 + $i * .12
		$anchor = "$(if ($b[4] -eq 'out') { $b[0] + $b[2] } else { $b[0] }) $($b[1] + $b[3])"
		$parts = $anchor.Split(' ')
		$bubbles += "<g transform=`"translate($($parts[0]) $($parts[1]))`"><g><animateTransform attributeName=`"transform`" type=`"scale`" dur=`"9s`" begin=`"$(N ($shift / 1200))s`" repeatCount=`"indefinite`" calcMode=`"spline`" values=`"0;0;1.060;1;1;0`" keyTimes=`"0;$(N $start);$(N ($start + .035));$(N ($start + .055));.96;1`" keySplines=`"0 0 1 1;.2 .7 .3 1;.3 0 .7 1;0 0 1 1;.6 0 1 1`"/><rect x=`"$($b[0] - $parts[0])`" y=`"$(-$b[3])`" width=`"$($b[2])`" height=`"$($b[3])`" rx=`"$($c.bubble)`" fill=`"$($c[$b[4]])`"/></g></g>"
	}
	"<g transform=`"translate($shift 0)`"><rect x=`"1`" y=`"1`" width=`"380`" height=`"270`" rx=`"$($c.radius)`" fill=`"$($c.bg)`" stroke=`"$($c.edge)`"/>$($c.title)<rect x=`"9`" y=`"44`" width=`"150`" height=`"52`" rx=`"$($c.row)`" fill=`"$($c.active)`"/>$($c.extra)$lines<path d=`"M168 36v234`" stroke=`"$($c.edge)`"/>$bubbles</g>"
}
$buttons = '<path d="M301 18h10M325 13h10v10h-10zM350 13l10 10M360 13l-10 10" stroke="{0}" fill="none"/>'
$windows = (Get-Window 0 @{ radius = 10; bg = '#202020'; edge = '#3a3a3a'; title = $buttons -f '#fff'; row = 5; active = '#333'; extra = '<rect x="9" y="60" width="3" height="20" rx="1.500" fill="#b4a0ff"/>'; faces = '#6b4eff', '#3f8f6b', '#a5683a'; line = '#8d8d8d'; activeLine = '#cfcfcf'; bubble = 8; in = '#2d2d2d'; out = '#3b3070' }) +
	(Get-Window 410 @{ radius = 12; bg = '#fff'; edge = '#d2d2d7'; title = '<path d="M1.500 13a11.500 11.500 0 0 1 11.500-11.500h356a11.500 11.500 0 0 1 11.500 11.500v22H1.500z" fill="#ececec"/><circle cx="20" cy="18" r="6" fill="#ff5f57"/><circle cx="40" cy="18" r="6" fill="#febc2e"/><circle cx="60" cy="18" r="6" fill="#28c840"/>'; row = 8; active = '#007aff'; extra = ''; faces = '#e6f1ff', '#34c759', '#ff9f0a'; line = '#b9b9be'; activeLine = '#dcecff'; bubble = 14; in = '#e9e9eb'; out = '#007aff' }) +
	(Get-Window 819 @{ radius = 10; bg = '#1b1c17'; edge = '#30312b'; title = $buttons -f '#e3e3d9'; row = 18; active = '#2d321b'; extra = ''; faces = '#b9cf7a', '#8ab4f8', '#f28b82'; line = '#83847c'; activeLine = '#c6c9b8'; bubble = 16; in = '#30312b'; out = '#45483d' })
Save $Docs 'styles' 1200 330 'Three styles: Windows 11, macOS, Material 3' "$windows<g $font fill=`"#8b8b95`" text-anchor=`"middle`" font-size=`"18`"><text x=`"190`" y=`"308`">Windows 11</text><text x=`"600`" y=`"308`">macOS</text><text x=`"1009`" y=`"308`">Material 3</text></g>"

if (-not $Profile) { return }
$blob = "<path fill=`"#4A33B8`"><animate attributeName=`"d`" dur=`"12s`" repeatCount=`"indefinite`" calcMode=`"spline`" keySplines=`".4 0 .6 1;.4 0 .6 1`" values=`"M790 -30C850 -30 852 22 910 22C968 22 980 -18 1040 -8L1040 162C980 182 970 232 920 232C870 232 876 168 830 140C784 112 740 120 734 64C728 8 734 -30 790 -30Z;M760 -30C830 -30 862 40 920 34C978 28 985 -20 1040 -8L1040 200C985 190 985 250 930 246C875 242 890 190 836 170C782 150 716 146 706 80C696 14 700 -30 760 -30Z;M790 -30C850 -30 852 22 910 22C968 22 980 -18 1040 -8L1040 162C980 182 970 232 920 232C870 232 876 168 830 140C784 112 740 120 734 64C728 8 734 -30 790 -30Z`"/></path>"
$flower = 'M100 0c16 0 22 14 36 18s28-4 40 7 6 26 11 40 18 21 18 36-13 22-18 36 1 29-11 40-26 3-40 8-20 18-36 18-22-14-36-18-28 3-40-8-6-26-11-40S-5 116-5 101s13-22 18-36S12 36 24 25s26-3 40-7S84 0 100 0z'
$gear = 'M890 205l14 12 18-4 8 17 18 5-1 19 13 13-10 16 5 18-16 9-5 18-19-1-13 13-16-10-18 5-9-16-18-5 1-19-13-13 10-16-5-18 16-9 5-18 19 1z'
$chips = ''; $x = 312; $k = 0
foreach ($chip in @(@('Kotlin', 92), @('C++', 76), @('Python', 96), @('PowerShell', 134))) {
	$chips += "<g class=`"in`" style=`"animation-delay:$(N (.35 + $k * .1))s`"><rect x=`"$x`" y=`"226`" width=`"$($chip[1])`" height=`"40`" rx=`"12`" fill=`"#332A5C`"/><text x=`"$($x + $chip[1] / 2)`" y=`"252`" text-anchor=`"middle`">$($chip[0])</text></g>"
	$x += $chip[1] + 10; $k++
}
Save $Profile 'header' 1000 300 "Hi, I'm Vladislav" @"
<clipPath id="c"><rect width="1000" height="300" rx="40"/></clipPath><g clip-path="url(#c)"><rect width="1000" height="300" fill="#1C172E"/>$blob<path class="spin" d="$gear" fill="#8B6CFF" opacity=".5"/>
<g transform="translate(56 50)"><path class="spin" d="$flower" fill="#2D2550"/><g transform="translate(36 36) scale(.25)"><rect width="512" height="512" rx="150" fill="url(#bg)"/>$mark</g></g>
<g $font><g class="in"><text x="312" y="92" font-size="26" fill="#CFC6F5">Hi, I'm</text></g><g class="in" style="animation-delay:.12s"><text x="308" y="158" font-size="70" font-weight="600" fill="#fff" letter-spacing="-1.500">Vladislav</text></g>$(Get-Typing 312 202 23 '#CFC6F5' @('I make Android and Windows apps', 'Working on Veilgram', 'I like things that work without the cloud'))<g font-size="17" fill="#EDE8FF">$chips</g></g>$(Get-Shine 1000 300 10 2)</g>
"@
$rows = @(@('Android apps in Kotlin and Compose', 'M8 7h16v20H8zM13 23.500h6'), @('Windows desktop, C++ and Qt', 'M5 7h22v15H5zM11 27h10M16 22v5'), @('Privacy, open source, self-hosting', 'M9 15v-3a7 7 0 0 1 14 0v3M7 15h18v12H7z'))
$body = ''
foreach ($i in 0..2) {
	$y = 92 + $i * 74
	$body += "<g class=`"in`" style=`"animation-delay:$(N (.2 + $i * .15))s`"><rect x=`"36`" y=`"$y`" width=`"928`" height=`"62`" rx=`"18`" fill=`"#2A2344`"><animate attributeName=`"fill`" values=`"#2A2344;#3A2F66;#2A2344;#2A2344`" keyTimes=`"0;.12;.3;1`" dur=`"6s`" begin=`"$(N (1.5 + $i * 2))s`" repeatCount=`"indefinite`"/></rect><circle cx=`"72`" cy=`"$($y + 31)`" r=`"21`" fill=`"#43367E`"><animate attributeName=`"r`" values=`"21;24;21;21`" keyTimes=`"0;.12;.3;1`" dur=`"6s`" begin=`"$(N (1.5 + $i * 2))s`" repeatCount=`"indefinite`"/></circle><path transform=`"translate(56 $($y + 15))`" d=`"$($rows[$i][1])`" stroke=`"#EDE8FF`" stroke-width=`"2.200`" fill=`"none`" stroke-linecap=`"round`" stroke-linejoin=`"round`"/><text x=`"112`" y=`"$($y + 38)`" font-size=`"21`" fill=`"#EDE8FF`">$($rows[$i][0])</text></g>"
}
Save $Profile 'about' 1000 334 'What I do' "<rect width=`"1000`" height=`"334`" rx=`"36`" fill=`"#1C172E`"/><g $font><g class=`"in`"><text x=`"40`" y=`"62`" font-size=`"30`" font-weight=`"600`" fill=`"#fff`">What I do</text></g>$body</g>"
Save $Profile 'veilgram' 1000 190 'Veilgram: Telegram client for Windows' @"
<clipPath id="c"><rect width="1000" height="190" rx="36"/></clipPath><g clip-path="url(#c)"><rect width="1000" height="190" fill="#1C172E"/><g transform="translate(40 39) scale(.219)"><rect width="512" height="512" rx="118" fill="url(#bg)"/>$mark</g>
<g $font><text x="186" y="82" font-size="34" font-weight="600" fill="#fff">Veilgram</text>$(Get-Typing 186 126 21 '#CFC6F5' @('Telegram client for Windows', 'Tor and encrypted chats', 'Plugins and an AI assistant') 4)</g>
<rect x="850" y="71" width="110" height="48" rx="24" fill="#5B3DF0"/><path d="M890 95h28m-10-10l10 10-10 10" stroke="#fff" stroke-width="3" fill="none" stroke-linecap="round" stroke-linejoin="round"><animateTransform attributeName="transform" type="translate" values="0 0;7 0;0 0" dur="1.600s" repeatCount="indefinite"/></path>$(Get-Shine 1000 190 7 1)</g>
"@
