param(
    [string] $Action = 'batching'
)

$ErrorActionPreference = 'Stop'
$launcher = Join-Path $PSScriptRoot 'rendering-lab.cmake'
& cmake -P $launcher '--' $Action
exit $LASTEXITCODE
