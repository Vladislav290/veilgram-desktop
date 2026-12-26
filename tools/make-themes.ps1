# Builds the Windows 11 and macOS palettes out of the two Material ones that
# FAgram ships: every colour there has one role, so it is enough to map roles.
# Usage: make-themes.ps1 -Source <folder with Google *.tdesktop-theme> -Out <folder>
param([Parameter(Mandatory)][string]$Source, [string]$Out = "$PSScriptRoot\..\assets\themes")
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem, System.Drawing
New-Item -ItemType Directory -Force $Out | Out-Null

function Read-Palette($name) {
	$zip = [IO.Compression.ZipFile]::OpenRead((Resolve-Path "$Source\$name.tdesktop-theme"))
	try {
		$reader = [IO.StreamReader]::new($zip.GetEntry('colors.tdesktop-theme').Open())
		$reader.ReadToEnd().Replace("`r`n", "`n")
	} finally { $zip.Dispose() }
}

function New-Theme($file, $base, $chat, $map, $keys) {
	$used = @{}
	$text = [regex]::Replace((Read-Palette $base), '(?m)^(\w+):(\s*)([^;\n]+);(.*)$', {
		param($m)
		$key = $m.Groups[1].Value; $value = $m.Groups[3].Value.Trim()
		if ($keys.ContainsKey($key)) {
			$used[$key] = 1
			$value = $keys[$key]
		} elseif ($value -match '^#([0-9a-fA-F]{6})([0-9a-fA-F]{2})?$') {
			$to = $map[$Matches[1].ToLowerInvariant()]
			if ($to) { $value = "#$to$($Matches[2])" }
		}
		"${key}: $value;"
	})
	# A key that the base palette leaves to its default is added at the end.
	foreach ($key in $keys.Keys | Sort-Object) { if (-not $used[$key]) { $text += "`n${key}: $($keys[$key]);" } }
	$path = "$Out\$file.tdesktop-theme"
	Remove-Item $path -ErrorAction SilentlyContinue
	$zip = [IO.Compression.ZipFile]::Open($path, 'Create')
	try {
		$w = [IO.StreamWriter]::new($zip.CreateEntry('colors.tdesktop-theme').Open(), [Text.UTF8Encoding]::new($false))
		$w.Write("// $file, made by tools/make-themes.ps1`n$text`n"); $w.Dispose()
		$bitmap = [Drawing.Bitmap]::new(64, 64)
		$g = [Drawing.Graphics]::FromImage($bitmap); $g.Clear([Drawing.ColorTranslator]::FromHtml("#$chat")); $g.Dispose()
		$m = [IO.MemoryStream]::new(); $bitmap.Save($m, [Drawing.Imaging.ImageFormat]::Png); $bitmap.Dispose()
		$s = $zip.CreateEntry('tiled.png').Open(); $s.Write($m.ToArray()); $s.Dispose()
	} finally { $zip.Dispose() }
	"$file $((Get-Item $path).Length)"
}

# What each colour of "Google Dark" is for.
function Get-DarkMap($c) { @{
	'1b1c17' = $c.bg; '23251a' = $c.surface; '30312b' = $c.raised; '3c3d36' = $c.raisedOver; '4e4f45' = $c.selectedIn
	'232420' = $c.raised; '313523' = $c.border; '32352a' = $c.ripple; '2d321b' = $c.active
	'45483d' = $c.out; '626657' = $c.outSelected; '54584c' = $c.muted; '83847c' = $c.muted
	'c6c9b8' = $c.icon; 'c6c8ba' = $c.sub; '7b7c76' = $c.sub; 'aaabac' = $c.sub; '949698' = $c.sub
	'e3e3d9' = $c.text; 'fefbf4' = 'ffffff'; 'fffcf5' = 'ffffff'
	'b9cf7a' = $c.accent; 'a2b56a' = $c.accentDown; 'd5ec93' = $c.accentLight; '57651a' = $c.accentDeep
	'5bb974' = $c.green; '81c995' = $c.green; 'ee675c' = $c.red; 'd93025' = $c.red; 'ea4335' = $c.red
} }
# And of "Google Day".
function Get-LightMap($c) { @{
	'fffcf5' = $c.bg; 'fefbf4' = 'ffffff'; 'f3f3e7' = $c.surface; 'ebecde' = $c.over; 'e6e3dc' = $c.ripple; 'e6e6da' = $c.ripple
	'eceed9' = $c.title; 'dfe6c4' = $c.soft; 'd6d9ca' = $c.over; 'd3d9b9' = $c.ripple; 'd9d9ce' = $c.ripple; 'c9ccbe' = $c.muted
	'b5b4ae' = $c.selectedIn; '949d6e' = $c.outSelected; 'cfd7b0' = $c.waveOut
	'1b1c17' = $c.text; '1b1c16' = $c.text; '30312b' = $c.text; '45483d' = $c.sub; '45493b' = $c.sub; '3d4036' = $c.sub; '666562' = $c.sub
	'898883' = $c.muted; '7e8077' = $c.border; '70757a' = $c.sub; '80868b' = $c.sub; '9aa0a6' = $c.muted
	'57651a' = $c.accent; '53651b' = $c.accent; '63731e' = $c.accentOver; '4d5917' = $c.accentDown; '849928' = $c.accent
	'b9ce84' = $c.accentLight; 'bacf82' = $c.accentLight; 'b9cf7a' = $c.accentLight; 'aab386' = $c.accentLight; 'd5ec92' = $c.accentLight
	'34a853' = $c.green; '1e8e3e' = $c.green; 'd93025' = $c.red; 'ea4335' = $c.red; 'c5221f' = $c.redDown
} }

$winDark = @{
	bg = '202020'; surface = '2b2b2b'; raised = '2d2d2d'; raisedOver = '383838'; selectedIn = '45405c'; border = '3a3a3a'; ripple = '343434'
	active = '333333'; out = '3b3070'; outSelected = '51449a'; muted = '6b6b6b'; icon = 'c8c8c8'; sub = '9d9d9d'; text = 'ffffff'
	accent = 'b4a0ff'; accentDown = '9d88ea'; accentLight = 'd2c6ff'; accentDeep = '6b4eff'; green = '6ccb5f'; red = 'ff6b6b'
}
New-Theme 'Windows Dark' 'Google Dark' '1a1a1a' (Get-DarkMap $winDark) @{
	titleBg = '#202020'; titleBgActive = '#202020'; titleFg = '#9d9d9d'; titleFgActive = '#ffffff'
	activeButtonFg = '#1b1433'; activeButtonFgOver = '#1b1433'; activeButtonSecondaryFg = '#3d3168'; activeButtonSecondaryFgOver = '#3d3168'
	dialogsUnreadBgMuted = '#5a5a5a'; dialogsUnreadFg = '#1b1433'; filterInputInactiveBg = '#2d2d2d'; msgFileOutBg = '#b4a0ff'; msgFileOutBgOver = '#b4a0ff'
	historyFileOutIconFg = '#3b3070'; msgWaveformOutInactive = '#6d5fae'; shadowFg = '#ffffff12'
	sideBarBg = '#1c1c1c'; sideBarBgActive = '#2f2f2f'
}

$winLight = @{
	bg = 'ffffff'; surface = 'f9f9f9'; over = 'f2f2f2'; ripple = 'e9e9e9'; title = 'f3f3f3'; soft = 'e9e3ff'; muted = 'b5b5b5'; selectedIn = 'cfc6f5'
	outSelected = 'bfb0f7'; waveOut = 'c1b3f5'; text = '1a1a1a'; sub = '5f5f5f'; border = 'd1d1d1'
	accent = '5b3df0'; accentOver = '6a4ef3'; accentDown = '4b2fd6'; accentLight = 'b4a0ff'; green = '0f7b0f'; red = 'c42b1c'; redDown = 'a32316'
}
New-Theme 'Windows Light' 'Google Day' 'f3f3f3' (Get-LightMap $winLight) @{
	titleBg = '#f3f3f3'; titleBgActive = '#f3f3f3'; dialogsBgActive = '#ededed'; dialogsNameFgActive = '#1a1a1a'; msgInBg = '#ffffff'
	msgOutBg = '#e9e3ff'; activeButtonFg = '#ffffff'; activeButtonFgOver = '#ffffff'; activeButtonSecondaryFg = '#d6ccff'; activeButtonSecondaryFgOver = '#d6ccff'; filterInputInactiveBg = '#f6f6f6'; sideBarBg = '#f3f3f3'; sideBarBgActive = '#e6e6e6'; shadowFg = '#00000014'
}

$macDark = @{
	bg = '1e1e1e'; surface = '2a2a2c'; raised = '2c2c2e'; raisedOver = '3a3a3c'; selectedIn = '3d4f66'; border = '3a3a3c'; ripple = '323234'
	active = '0a6cde'; out = '1f6feb'; outSelected = '4a8ff5'; muted = '636366'; icon = 'aeaeb2'; sub = '98989d'; text = 'ffffff'
	accent = '0a84ff'; accentDown = '0868cc'; accentLight = '9ccbff'; accentDeep = '0a5fc0'; green = '32d74b'; red = 'ff453a'
}
New-Theme 'Mac Dark' 'Google Dark' '161617' (Get-DarkMap $macDark) @{
	titleBg = '#262628'; titleBgActive = '#2c2c2e'; titleFg = '#98989d'; titleFgActive = '#ffffff'
	activeButtonFg = '#ffffff'; activeButtonFgOver = '#ffffff'; activeButtonSecondaryFg = '#cfe5ff'; activeButtonSecondaryFgOver = '#cfe5ff'
	dialogsNameFgActive = '#ffffff'; dialogsTextFgActive = '#dbeaff'; dialogsDateFgActive = '#dbeaff'; dialogsTextFgServiceActive = '#ffffff'
	dialogsDraftFgActive = '#ffd6d3'; dialogsSentIconFgActive = '#ffffff'; dialogsUnreadBgActive = '#ffffff'; dialogsUnreadFgActive = '#0a6cde'
	dialogsUnreadBgMutedActive = '#ffffffb0'; dialogsVerifiedIconBgActive = '#ffffff'; dialogsVerifiedIconFgActive = '#0a6cde'; dialogsChatIconFgActive = '#ffffff'
	dialogsUnreadBgMuted = '#636366'; dialogsUnreadFg = '#ffffff'; dialogsRippleBgActive = '#0a60c6'
	msgFileOutBg = '#ffffff'; msgFileOutBgOver = '#ffffff'; historyFileOutIconFg = '#1f6feb'; msgWaveformOutActive = '#ffffff'; msgWaveformOutInactive = '#82b1f7'
	msgOutDateFg = '#cfe2ff'; historyOutIconFg = '#ffffff'; msgOutReplyBarColor = '#ffffff'; msgOutServiceFg = '#ffffff'; historyLinkOutFg = '#d6e9ff'; shadowFg = '#00000059'; sideBarBg = '#242426'; sideBarBgActive = '#38383a'; filterInputInactiveBg = '#323234'
}

$macLight = @{
	bg = 'ffffff'; surface = 'f5f5f7'; over = 'f0f0f2'; ripple = 'e5e5ea'; title = 'f6f6f6'; soft = 'd6e9ff'; muted = 'aeaeb2'; selectedIn = 'bcd9fb'
	outSelected = '4a9bff'; waveOut = '8cc2ff'; text = '1d1d1f'; sub = '86868b'; border = 'd2d2d7'
	accent = '007aff'; accentOver = '1a88ff'; accentDown = '0062cc'; accentLight = '9ccbff'; green = '28a745'; red = 'ff3b30'; redDown = 'd70015'
}
New-Theme 'Mac Light' 'Google Day' 'ffffff' (Get-LightMap $macLight) @{
	titleBg = '#f0f0f0'; titleBgActive = '#ececec'; activeButtonFg = '#ffffff'; activeButtonFgOver = '#ffffff'; activeButtonSecondaryFg = '#cfe5ff'; activeButtonSecondaryFgOver = '#cfe5ff'
	dialogsBgActive = '#007aff'; dialogsRippleBgActive = '#006ee6'; dialogsNameFgActive = '#ffffff'; dialogsTextFgActive = '#dcecff'; dialogsDateFgActive = '#dcecff'
	dialogsTextFgServiceActive = '#ffffff'; dialogsDraftFgActive = '#ffd6d3'; dialogsSentIconFgActive = '#ffffff'; dialogsUnreadBgActive = '#ffffff'; dialogsUnreadFgActive = '#007aff'
	dialogsUnreadBgMutedActive = '#ffffffb0'; dialogsVerifiedIconBgActive = '#ffffff'; dialogsVerifiedIconFgActive = '#007aff'; dialogsChatIconFgActive = '#ffffff'
	msgInBg = '#e9e9eb'; msgOutBg = '#007aff'; historyTextOutFg = '#ffffff'; historyTextOutFgSelected = '#ffffff'; historyLinkOutFg = '#d6e9ff'; historyLinkOutFgSelected = '#d6e9ff'
	msgOutDateFg = '#cfe5ff'; msgOutDateFgSelected = '#ffffff'; msgOutServiceFg = '#ffffff'; msgOutServiceFgSelected = '#ffffff'; msgOutReplyBarColor = '#ffffff'; msgOutReplyBarSelColor = '#ffffff'
	historyOutIconFg = '#ffffff'; historyOutIconFgSelected = '#ffffff'; historyFileNameOutFg = '#ffffff'; historyFileNameOutFgSelected = '#ffffff'; mediaOutFg = '#cfe5ff'; mediaOutFgSelected = '#ffffff'
	msgFileOutBg = '#ffffff'; msgFileOutBgOver = '#ffffff'; msgFileOutBgSelected = '#ffffff'; historyFileOutIconFg = '#007aff'; historyFileOutIconFgSelected = '#007aff'; historyFileOutRadialFg = '#007aff'
	msgWaveformOutActive = '#ffffff'; msgWaveformOutActiveSelected = '#ffffff'; msgOutMonoFg = '#ffffff'; msgOutMonoFgSelected = '#ffffff'; historyCallArrowOutFg = '#ffffff'; filterInputInactiveBg = '#eeeeef'; sideBarBg = '#ececee'; sideBarBgActive = '#dcdce0'; shadowFg = '#0000001a'
}

# Veilgram's own palettes. They work with every style.
function New-DarkTheme($file, $chat, $c, $onAccent, $extra = @{}) {
	$keys = @{
		titleBg = "#$($c.bg)"; titleBgActive = "#$($c.bg)"; titleFg = "#$($c.sub)"; titleFgActive = '#ffffff'
		activeButtonFg = "#$onAccent"; activeButtonFgOver = "#$onAccent"; activeButtonSecondaryFg = "#$onAccent"; activeButtonSecondaryFgOver = "#$onAccent"
		dialogsUnreadBgMuted = "#$($c.muted)"; dialogsUnreadFg = "#$onAccent"; filterInputInactiveBg = "#$($c.raised)"
		msgFileOutBg = "#$($c.accentLight)"; msgFileOutBgOver = "#$($c.accentLight)"; historyFileOutIconFg = "#$($c.out)"
		msgWaveformOutInactive = "#$($c.wave)"; shadowFg = '#ffffff12'; sideBarBg = "#$($c.side)"; sideBarBgActive = "#$($c.raisedOver)"
	}
	foreach ($key in $extra.Keys) { $keys[$key] = $extra[$key] }
	New-Theme $file 'Google Dark' $chat (Get-DarkMap $c) $keys
}
New-DarkTheme 'Veil Violet' '15111f' @{
	bg = '1a1626'; surface = '221d31'; raised = '272138'; raisedOver = '332b49'; selectedIn = '45396b'; border = '3a3152'; ripple = '2d2641'; side = '15111f'
	active = '35294f'; out = '4a35a8'; outSelected = '5d46c6'; wave = '8a78d8'; muted = '675d80'; icon = 'cbc3de'; sub = 'a59bbd'; text = 'f5f1ff'
	accent = 'b7a3ff'; accentDown = 'a08aec'; accentLight = 'd6caff'; accentDeep = '6b4eff'; green = '6fd08c'; red = 'ff7a85'
} '1c1238'
New-DarkTheme 'Veil AMOLED' '000000' @{
	bg = '000000'; surface = '0c0b10'; raised = '141219'; raisedOver = '201d29'; selectedIn = '3a2f63'; border = '26222f'; ripple = '17151d'; side = '000000'
	active = '1f1834'; out = '3a2a86'; outSelected = '4e3aa8'; wave = '7f6cd0'; muted = '5b5666'; icon = 'c6c2d0'; sub = '9893a6'; text = 'ffffff'
	accent = 'b7a3ff'; accentDown = 'a08aec'; accentLight = 'd6caff'; accentDeep = '6b4eff'; green = '6fd08c'; red = 'ff7a85'
} '1c1238'
New-DarkTheme 'Veil Midnight' '0b1220' @{
	bg = '0f1828'; surface = '152136'; raised = '1a2840'; raisedOver = '243552'; selectedIn = '27497a'; border = '2a3a57'; ripple = '1e2d47'; side = '0b1220'
	active = '1d3558'; out = '1c4f94'; outSelected = '2c66b4'; wave = '6fa3e4'; muted = '56677f'; icon = 'bccadd'; sub = '93a5be'; text = 'f0f6ff'
	accent = '7cc4ff'; accentDown = '5fabe8'; accentLight = 'c3e3ff'; accentDeep = '1f7ae0'; green = '66d19e'; red = 'ff7d7d'
} '06223d'
New-DarkTheme 'Veil Sunset' '1b1013' @{
	bg = '21151a'; surface = '2b1c22'; raised = '32212a'; raisedOver = '412b36'; selectedIn = '6a3547'; border = '4a313d'; ripple = '392630'; side = '1b1013'
	active = '4c2634'; out = '8e2f4d'; outSelected = 'a84363'; wave = 'e08fa6'; muted = '7a5d68'; icon = 'dfc6cd'; sub = 'bb9da7'; text = 'fff3f1'
	accent = 'ffab91'; accentDown = 'ec9379'; accentLight = 'ffd5c7'; accentDeep = 'e5533d'; green = '7fd08f'; red = 'ff8087'
} '431407'
New-Theme 'Veil Lavender' 'Google Day' 'f1edfc' (Get-LightMap @{
	bg = 'fcfaff'; surface = 'f5f1fd'; over = 'eee8fa'; ripple = 'e4dcf5'; title = 'f3effc'; soft = 'e2d8ff'; muted = 'b3aac8'; selectedIn = 'cabdf3'
	outSelected = 'bba8f8'; waveOut = 'bcabf6'; text = '1d1730'; sub = '625a78'; border = 'd6cde8'
	accent = '6546e8'; accentOver = '7356ee'; accentDown = '5236cc'; accentLight = 'b7a3ff'; green = '1b7f42'; red = 'c4314b'; redDown = 'a3243c'
}) @{
	titleBg = '#f3effc'; titleBgActive = '#f3effc'; dialogsBgActive = '#e2d8ff'; dialogsNameFgActive = '#1d1730'; msgInBg = '#ffffff'; msgOutBg = '#e2d8ff'
	activeButtonFg = '#ffffff'; activeButtonFgOver = '#ffffff'; activeButtonSecondaryFg = '#e2d8ff'; activeButtonSecondaryFgOver = '#e2d8ff'
	filterInputInactiveBg = '#f1ecfb'; sideBarBg = '#efe9fb'; sideBarBgActive = '#ded3f7'; shadowFg = '#1d173014'
}
