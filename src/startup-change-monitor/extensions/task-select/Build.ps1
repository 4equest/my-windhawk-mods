#requires -Version 7.3
# Builds startup-change-select.exe. Run in a Visual Studio x64 developer shell
# with Rust installed.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$OutDir)

$ErrorActionPreference = 'Stop'
$OutDir = (New-Item -ItemType Directory -Force -Path $OutDir).FullName
$object = Join-Path $OutDir 'view.obj'
$exe = Join-Path $OutDir 'startup-change-select.exe'

cl.exe /nologo /Brepro /c /O2 /EHsc /MT /std:c++20 /utf-8 "/Fo$object" "$PSScriptRoot\view.cpp"
if ($LASTEXITCODE) { throw 'view.cpp could not be compiled' }

rustc.exe --edition=2024 -C opt-level=s -C panic=abort `
    -C target-feature=+crt-static `
    -C link-arg=/DEPENDENTLOADFLAG:0x800 -C link-arg=/Brepro `
    -C "link-arg=$object" `
    -l user32 -l ole32 -l oleaut32 -l advapi32 -l shell32 -l comctl32 `
    -o $exe "$PSScriptRoot\main.rs"
if ($LASTEXITCODE) { throw 'main.rs could not be compiled' }

Get-FileHash -LiteralPath $exe -Algorithm SHA256
