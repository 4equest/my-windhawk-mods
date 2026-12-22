#requires -Version 7.3
# Compiles the mods with the compiler that comes with Windhawk.
[CmdletBinding()]
param(
    [string[]]$Mod,
    [ValidateSet('x64', 'x86', 'arm64')]
    [string[]]$Architecture = @('x64', 'x86', 'arm64'),
    [switch]$Test,
    [string]$Windhawk = "$env:ProgramFiles\Windhawk"
)
Set-StrictMode -Version 3
$ErrorActionPreference = 'Stop'

$compiler = "$Windhawk\Compiler\bin\clang++.exe"
$engine = Get-ChildItem -LiteralPath "$Windhawk\Engine" -Directory |
    Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1
if (!(Test-Path -LiteralPath $compiler) -or !$engine) {
    throw "Windhawk wasn't found in $Windhawk. Use -Windhawk to set its folder."
}

$out = "$PSScriptRoot\out"
[void](New-Item -ItemType Directory -Force -Path $out)

$common = @(
    '-std=c++23', '-O2', '-Wall', '-DUNICODE', '-D_UNICODE', '-DWINVER=0x0A00',
    '-D_WIN32_WINNT=0x0A00', '-D_WIN32_IE=0x0A00', '-DNTDDI_VERSION=0x0A000008',
    '-D__USE_MINGW_ANSI_STDIO=0', '-DWH_MOD', '-include', 'windhawk_api.h'
)
$targets = @{ x64 = 'x86_64-w64-mingw32'; x86 = 'i686-w64-mingw32'; arm64 = 'aarch64-w64-mingw32' }
$engineFolders = @{ x64 = '64'; x86 = '32'; arm64 = 'arm64' }

$sources = Get-ChildItem -LiteralPath "$PSScriptRoot\mods" -Filter '*.wh.cpp' |
    Where-Object { !$Mod -or $Mod -contains $_.Name.Replace('.wh.cpp', '') }
if (!$sources) { throw 'No such mod.' }

foreach ($source in $sources) {
    $id = $source.Name.Replace('.wh.cpp', '')
    $text = [IO.File]::ReadAllText($source.FullName)
    $version = [regex]::Match($text, '(?m)^// @version\s+(\S+)').Groups[1].Value
    $options = -split [regex]::Match($text, '(?m)^// @compilerOptions\s+(.+?)\r?$').Groups[1].Value

    # Mods for 64-bit processes only have @architecture.
    $supported = @($Architecture | Where-Object { $_ -ne 'x86' -or $text -notmatch '(?m)^// @architecture\s' })

    foreach ($name in $supported) {
        & $compiler @common -shared "-DWH_MOD_ID=L`"$id`"" "-DWH_MOD_VERSION=L`"$version`"" `
            "$($engine.FullName)\$($engineFolders[$name])\windhawk.lib" -x c++ $source.FullName `
            -target $targets[$name] '-Wl,--export-all-symbols' -o "$out\$id-$name.dll" @options
        if ($LASTEXITCODE) { throw "$id doesn't compile for $name." }
        "Built $id for $name"
    }

    if (!$Test) { continue }

    # Some mods have a folder with its own test runner instead of a single file.
    $runner = "$PSScriptRoot\tests\$id\run.py"
    $native = @($supported | Where-Object { $_ -ne 'arm64' })
    if ((Test-Path -LiteralPath $runner) -and $native) {
        & python $runner --windhawk $Windhawk --arch $native
        if ($LASTEXITCODE) { throw "The test of $id failed." }
        "Passed $id for $($native -join ' and ')"
    }

    foreach ($file in Get-ChildItem -LiteralPath "$PSScriptRoot\tests" -Filter "$id*.cpp") {
        foreach ($name in $supported | Where-Object { $_ -ne 'arm64' }) {
            $program = "$out\$($file.BaseName)-$name-test.exe"
            # WH_EDITING replaces the Windhawk functions with empty ones.
            & $compiler @common -static -DWH_EDITING $file.FullName -target $targets[$name] -o $program @options -lgdi32
            if ($LASTEXITCODE) { throw "The test of $id doesn't compile for $name." }
            Copy-Item -LiteralPath "$PSScriptRoot\tests\common-controls.manifest" -Destination "$program.manifest"
            & $program
            if ($LASTEXITCODE) { throw "The test of $id failed for $name." }
            "Passed $($file.BaseName) for $name"
        }
    }
}
