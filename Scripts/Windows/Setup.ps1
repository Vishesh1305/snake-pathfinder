. "$PSScriptRoot/Common.ps1"
Push-Location -LiteralPath $Repository
try { Invoke-Checked 'python' @('Scripts/setup.py') } finally { Pop-Location }
