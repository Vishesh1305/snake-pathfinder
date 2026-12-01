param([ValidateSet('Debug','Release','Distribution')][string]$Configuration = 'Debug')
. "$PSScriptRoot/Common.ps1"
Initialize-VSEnvironment
& "$PSScriptRoot/Generate.ps1"
$solution = if ((Get-MSBuild) -match '[\\/]18[\\/]') { 'Build/Snake.slnx' } else { 'Build/Snake.sln' }
Invoke-Checked (Get-MSBuild) @((Join-Path $Repository $solution), '/m', "/p:Configuration=$Configuration", '/p:Platform=x64', '/verbosity:minimal', '/nologo')
