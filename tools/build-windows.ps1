param(
    [ValidateSet('Debug','Release')][string]$Configuration = 'Release',
    [string]$Generator = ''
)
$ErrorActionPreference = 'Stop'
Set-Location (Split-Path -Parent $PSScriptRoot)
$BuildDir = Join-Path (Get-Location) 'build/windows'
function Invoke-Verified([string]$Exe, [string[]]$Arguments) {
    & $Exe @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Exe failed with exit code $LASTEXITCODE" }
}
$ConfigureArgs = @('-S','.','-B',$BuildDir,'-A','x64')
if ($Generator) { $ConfigureArgs += @('-G',$Generator) }
Invoke-Verified 'cmake' $ConfigureArgs
Invoke-Verified 'cmake' @('--build',$BuildDir,'--config',$Configuration,'--parallel')
Invoke-Verified 'ctest' @('--test-dir',$BuildDir,'-C',$Configuration,'--output-on-failure')
Write-Host "Launch: $BuildDir/$Configuration/ndr_sandbox.exe"
