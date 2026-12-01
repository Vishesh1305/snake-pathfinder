param([ValidateSet('Debug','Release','Distribution')][string]$Configuration = 'Debug')
. "$PSScriptRoot/Common.ps1"
Invoke-Checked (Join-Path $Repository "Bin/windows/x64/$Configuration/SnakeTests.exe") @()
