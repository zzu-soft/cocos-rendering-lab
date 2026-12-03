param(
    [ValidateSet('setup', 'build', 'check', 'batching', 'batching-measure', 'blending', 'depth', 'cpp-tests', 'hello_window', 'hello_triangle', 'lighting_colors')]
    [string] $Action = 'batching'
)

$ErrorActionPreference = 'Stop'
$labRoot = Split-Path -Parent $PSScriptRoot
$engineRoot = Join-Path $labRoot 'engine/cocos2d-x'
$cocosBuild = Join-Path $engineRoot 'build/windows-learning'
$openGlSource = Join-Path $labRoot 'examples/learnopengl'
$openGlBuild = Join-Path $openGlSource 'build/windows-x64'
$revision = '1528ea01d2749b4ef65e97f79cffa6135fe13c4d'
$depsVersion = 'v3-deps-158'
$generator = 'Visual Studio 17 2022'
$openGlTargets = @('hello_window', 'hello_triangle', 'lighting_colors')
$jobs = [Math]::Min([Environment]::ProcessorCount, 4)

function Invoke-Checked {
    param([string] $Program, [string[]] $Arguments)
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "$Program failed (exit $LASTEXITCODE): $($Arguments -join ' ')"
    }
}

function Initialize-Cocos {
    if (-not (Test-Path -LiteralPath (Join-Path $engineRoot '.git'))) {
        Invoke-Checked git @('-c', 'advice.detachedHead=false', 'clone', '--depth', '1', '--branch',
            'cocos2d-x-3.17.2', 'https://github.com/cocos2d/cocos2d-x.git', $engineRoot)
    }
    $head = Invoke-Checked git @('-C', $engineRoot, 'rev-parse', 'HEAD')
    if ($head -ne $revision) {
        throw "Expected Cocos2d-x commit $revision at $engineRoot, found $head."
    }

    $external = Join-Path $engineRoot 'external'
    $stamp = Join-Path $external ".rendering-lab-$depsVersion"
    if (-not (Test-Path -LiteralPath $stamp)) {
        $cache = Join-Path $labRoot 'engine/.downloads'
        New-Item -ItemType Directory -Force -Path $cache | Out-Null
        $archive = Join-Path $cache "$depsVersion.tar.gz"
        if (-not (Test-Path -LiteralPath $archive)) {
            $partial = "$archive.partial"
            $url = "https://codeload.github.com/cocos2d/cocos2d-x-3rd-party-libs-bin/tar.gz/refs/tags/$depsVersion"
            Invoke-Checked curl.exe @('--fail', '--location', '--retry', '2', '--silent', '--show-error', $url, '--output', $partial)
            Move-Item -LiteralPath $partial -Destination $archive -Force
        }
        Invoke-Checked tar.exe @('-xzf', $archive, '--strip-components=1', '-C', $external)
        New-Item -ItemType File -Path $stamp | Out-Null
    }
}

function Build-Cocos {
    param([string[]] $Targets)
    Initialize-Cocos
    if ($Targets -contains 'cpp-tests') {
        $resources = 'tests/cpp-tests/Resources/ccs-res'
        $submodule = Invoke-Checked git @('-C', $engineRoot, 'submodule', 'status', '--', $resources)
        if ($submodule.StartsWith('-')) {
            Invoke-Checked git @('-C', $engineRoot, '-c', 'url.https://github.com/.insteadOf=git://github.com/',
                'submodule', 'update', '--init', '--depth', '1', '--', $resources)
        }
    }
    Invoke-Checked cmake @('-S', (Join-Path $labRoot 'examples/cocos-batching'), '-B', $cocosBuild,
        '-G', $generator, '-A', 'Win32')
    Invoke-Checked cmake (@('--build', $cocosBuild, '--config', 'Release', '--parallel', $jobs, '--target') + $Targets)
}

function Build-OpenGL {
    Invoke-Checked cmake @('-S', $openGlSource, '-B', $openGlBuild, '-G', $generator, '-A', 'x64')
    Invoke-Checked cmake @('--build', $openGlBuild, '--config', 'Release', '--parallel', $jobs)
}

function Get-LabExecutable {
    param([string] $Target)
    if ($openGlTargets -contains $Target) {
        return (Join-Path $openGlBuild "Release/$Target.exe")
    }
    if ($Target -eq 'batching') {
        $Target = 'cocos-batching'
    }
    return (Join-Path $cocosBuild "bin/$Target/Release/$Target.exe")
}

function Require-LabExecutable {
    param([string] $Target)
    $exe = Get-LabExecutable $Target
    if ($Target -eq 'batching' -and (Test-Path -LiteralPath $exe)) {
        $builtAt = (Get-Item -LiteralPath $exe).LastWriteTimeUtc
        $source = Join-Path $labRoot 'examples/cocos-batching'
        $inputs = Get-Item -LiteralPath (Join-Path $source 'main.cpp'), (Join-Path $source 'CMakeLists.txt')
        if ($inputs.LastWriteTimeUtc.Where({ $_ -gt $builtAt }).Count -gt 0) {
            Build-Cocos @('cocos-batching') | Out-Host
        }
    }
    if (-not (Test-Path -LiteralPath $exe)) {
        if ($openGlTargets -contains $Target) {
            Build-OpenGL | Out-Host
        } elseif ($Target -eq 'batching') {
            Build-Cocos @('cocos-batching') | Out-Host
        } else {
            Build-Cocos @($Target) | Out-Host
        }
    }
    if (-not (Test-Path -LiteralPath $exe)) {
        throw "The expected executable is missing: $exe"
    }
    return $exe
}

function Invoke-LabExecutable {
    param([string] $Target, [string] $Option)
    $exe = Require-LabExecutable $Target
    Push-Location (Split-Path -Parent $exe)
    try {
        Invoke-Checked $exe @($Option)
    } finally {
        Pop-Location
    }
}

switch ($Action) {
    { $_ -in 'setup', 'build' } {
        Build-OpenGL
        Build-Cocos @('cocos-batching', 'cpp-tests')
    }
    'check' {
        foreach ($target in $openGlTargets + @('batching')) {
            Invoke-LabExecutable $target '--check'
        }
        Invoke-LabExecutable 'batching' '--check-blend'
        Invoke-LabExecutable 'batching' '--check-depth'
    }
    'batching-measure' {
        Invoke-LabExecutable 'batching' '--measure'
    }
    { $_ -in 'blending', 'depth' } {
        $exe = Require-LabExecutable 'batching'
        $option = if ($Action -eq 'blending') { '--blend' } else { '--depth' }
        Start-Process -FilePath $exe -ArgumentList $option -WorkingDirectory (Split-Path -Parent $exe)
    }
    default {
        $exe = Require-LabExecutable $Action
        Write-Host "Starting $exe"
        Start-Process -FilePath $exe -WorkingDirectory (Split-Path -Parent $exe)
    }
}
