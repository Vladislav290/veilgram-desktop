# Starts the app with invented chats, checks that it lives and takes pictures.
param([Parameter(Mandatory)][string]$App, [string]$Out = 'pictures')
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @"
using System; using System.Runtime.InteropServices;
public static class Win {
	[DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr w, int x, int y, int cx, int cy, bool repaint);
	[DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr w);
	[DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr w, IntPtr dc, uint flags);
	[DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr w, out Rect r);
	public struct Rect { public int L, T, R, B; }
}
"@
New-Item -ItemType Directory -Force $Out | Out-Null
$exe = (Resolve-Path "$App\Veilgram.exe").Path
$failed = $false
foreach ($mode in 'windows', 'windows-dark', 'mac', 'mac-dark', 'material', 'material-dark', 'windows-settings', 'mac-settings-dark', 'material-settings', 'material-chat-settings-dark', 'material-notify-settings', 'material-devices-settings-dark') {
	$data = New-Item -ItemType Directory -Force "$env:TEMP\veil-$mode"
	New-Item -ItemType Directory -Force "$data\tdata" | Out-Null
	$preset = switch -Regex ($mode) { '^windows' { 0 } '^mac' { 1 } default { 2 } }
	$sizes = @(@(8, 8, 1), @(14, 10, 2), @(16, 24, 1))[$preset]
	@{ veil_preset = $preset; veil_bubble_radius = $sizes[0]; veil_card_radius = $sizes[1]; veil_list_density = $sizes[2]; use_material_icon_pack = ($preset -eq 2) } |
		ConvertTo-Json | Set-Content "$data\tdata\fa_settings.json"
	$env:VEILGRAM_DEMO = $mode
	$process = Start-Process $exe -ArgumentList '-workdir', "`"$data`"" -PassThru
	Start-Sleep 9
	$process.Refresh()
	if ($process.HasExited) { "::error::${mode}: closed with code $($process.ExitCode)"; $failed = $true; Get-Content "$data\log.txt" -Tail 30 -ErrorAction SilentlyContinue; continue }
	$window = $process.MainWindowHandle
	[void][Win]::MoveWindow($window, 10, 10, 1000, 700, $true)
	[void][Win]::SetForegroundWindow($window)
	Start-Sleep 3
	$rect = [Win+Rect]::new(); [void][Win]::GetWindowRect($window, [ref]$rect)
	$bitmap = [Drawing.Bitmap]::new([Math]::Max($rect.R - $rect.L, 1), [Math]::Max($rect.B - $rect.T, 1))
	$graphics = [Drawing.Graphics]::FromImage($bitmap)
	$dc = $graphics.GetHdc(); $good = [Win]::PrintWindow($window, $dc, 2); $graphics.ReleaseHdc($dc)
	if (-not $good) { $graphics.CopyFromScreen($rect.L, $rect.T, 0, 0, $bitmap.Size) }
	$bitmap.Save("$PWD\$Out\$mode.png")
	Copy-Item "$data\log.txt" "$Out\$mode.log" -ErrorAction SilentlyContinue
	Stop-Process $process -Force
	if ($mode -eq 'windows' -and -not (Select-String "$data\log.txt" -Pattern 'encryption test passed' -Quiet)) { '::error::the encryption test did not pass'; $failed = $true }
	"$mode $($bitmap.Size)"
}
if ($failed) { exit 1 }