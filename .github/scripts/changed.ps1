# The sources are unpacked anew every time, so all of them look newer than the
# cached object files. This gives an old date to the files that are the same.
param([Parameter(Mandatory)][string]$Root, [Parameter(Mandatory)][string]$Stage)
$ErrorActionPreference = 'Stop'
$list = "$Root\out\veil-sources.json"
$now = "$Root\veil-sources-now.json"
$known = if (Test-Path $list) { Get-Content $list -Raw | ConvertFrom-Json -AsHashtable } else { @{} }

if ($Stage -eq 'before') {
	$files = [IO.Directory]::EnumerateFiles($Root, '*', [IO.SearchOption]::AllDirectories) |
		Where-Object { -not $_.StartsWith("$Root\out\") -and $_ -notmatch '\\\.git(\\|$)' }
	$result = @{}
	$changed = 0
	$old = [DateTime]::new(2020, 1, 1)
	$sha = [Security.Cryptography.SHA1]::Create()
	foreach ($file in $files) {
		$stream = [IO.File]::OpenRead($file)
		$hash = [Convert]::ToHexString($sha.ComputeHash($stream))
		$stream.Dispose()
		$key = $file.Substring($Root.Length + 1)
		$result[$key] = $hash
		if ($known[$key] -eq $hash) { [IO.File]::SetLastWriteTimeUtc($file, $old) } else { $changed++ }
	}
	$result | ConvertTo-Json -Compress | Set-Content $now
	"changed $changed of $($result.Count) files"
	return
}

# After a failure an object file of a changed source can still be the old one,
# so such a source has to look changed the next time too.
$result = Get-Content $now -Raw | ConvertFrom-Json -AsHashtable
if ($Stage -ne 'success' -and $known.Count) {
	foreach ($key in @($result.Keys)) { if ($known[$key] -ne $result[$key]) { $result[$key] = 'unknown' } }
}
$result | ConvertTo-Json -Compress | Set-Content $list
"$Stage, $($result.Count) files"