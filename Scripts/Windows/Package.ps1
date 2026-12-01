param([ValidateSet('Debug','Release','Distribution')][string]$Configuration = 'Distribution')
. "$PSScriptRoot/Common.ps1"
& "$PSScriptRoot/Build.ps1" -Configuration $Configuration
Invoke-Checked 'python' @((Join-Path $Repository 'Scripts/package.py'), '--configuration', $Configuration)
