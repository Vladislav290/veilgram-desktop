# Puts the app, Python for the plugins and Tor into one portable folder.
param([Parameter(Mandatory)][string]$Build)
$ErrorActionPreference = 'Stop'
$veil = Resolve-Path "$PSScriptRoot\..\.."
$app = "$PWD\stage\Veilgram"
$tar = "$env:SystemRoot\System32\tar.exe"
New-Item -ItemType Directory -Force "$app\modules\x64\d3d", "$app\modules\python\lib", "$app\modules\tor", package, download | Out-Null

Copy-Item "$Build\Veilgram.exe" $app
Copy-Item "$Build\modules\x64\TelegramWidgetHelper.exe" "$app\modules\x64"
if (Test-Path "$Build\modules\x64\d3d\d3dcompiler_47.dll") { Copy-Item "$Build\modules\x64\d3d\d3dcompiler_47.dll" "$app\modules\x64\d3d" }

function Get-Checked($url, $file, $hash) {
	Invoke-WebRequest $url -OutFile "download\$file" -MaximumRetryCount 4 -RetryIntervalSec 5
	if ((Get-FileHash "download\$file" -Algorithm SHA256).Hash -ne $hash) { throw "wrong hash of $file" }
}

$python = "python-$env:PYTHON_VERSION-embed-amd64.zip"
Get-Checked "https://www.python.org/ftp/python/$env:PYTHON_VERSION/$python" $python $env:PYTHON_SHA256
Expand-Archive "download\$python" "$app\modules\python" -Force
python -m pip install --disable-pip-version-check --target "$app\modules\python\lib" --platform win_amd64 --python-version 3.14 --only-binary=:all: -r "$veil\host\requirements.txt"
if ($LASTEXITCODE) { throw 'pip failed' }
Copy-Item "$veil\host" "$app\modules\python\host" -Recurse
Set-Content "$app\modules\python\python314._pth" "python314.zip`n.`nlib`nhost"
python "$veil\tests\test_host.py" "$app\modules\python\python.exe"
if ($LASTEXITCODE) { throw 'plugins do not work with the bundled Python' }
Get-ChildItem "$app\modules\python" -Recurse -Directory -Filter __pycache__ | Remove-Item -Recurse -Force

$tor = "tor-expert-bundle-windows-x86_64-$env:TOR_VERSION.tar.gz"
Get-Checked "https://dist.torproject.org/torbrowser/$env:TOR_VERSION/$tor" $tor $env:TOR_SHA256
New-Item -ItemType Directory -Force download\tor | Out-Null
& $tar -xzf "download\$tor" -C download\tor
if ($LASTEXITCODE) { throw 'could not unpack Tor' }
Copy-Item download\tor\tor\tor.exe "$app\modules\tor"
Copy-Item download\tor\tor\pluggable_transports "$app\modules\tor" -Recurse
Remove-Item "$app\modules\tor\pluggable_transports\*conjure*" -ErrorAction SilentlyContinue
Copy-Item download\tor\data "$app\modules\tor\data" -Recurse
Copy-Item download\tor\docs "$app\modules\tor\licenses" -Recurse
Copy-Item "$veil\LICENSE", "$veil\LEGAL" $app

7z a -mx9 "package\Veilgram-$env:VERSION-windows-x64.zip" "$app"
if ($LASTEXITCODE) { throw '7z failed' }