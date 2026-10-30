# One-shot build + LCS verify for a reconstructed object.
#   .\build_verify.ps1 -Member eep_server_bin
#   .\build_verify.ps1 -Member eep_server_bin -Section .text.rxBzw -Diff
# NOTE: keep this file ASCII-only (PowerShell 5.1 + UTF-8-no-BOM breaks on CJK).
param(
    [string]$Member = 'eep_server_bin',
    [string]$Src = 'agent_anlyze\src\eep_server_bin.c',
    [string[]]$Section = @(),
    [switch]$Diff,
    [switch]$ExtraDefines
)
$ErrorActionPreference = 'Stop'
$root = (Get-Location).Path
$wb = Join-Path $root 'agent_anlyze\_build'
$cc = 'C:\Keil_v5\ARM\ARMCLANG\bin\armclang.exe'
$ar = 'C:\Keil_v5\ARM\ARMCLANG\bin\armar.exe'
New-Item -ItemType Directory -Force -Path $wb | Out-Null

# archive member name may differ from the logical object name
$objName = $Member
if (-not $objName.EndsWith('.o')) { $objName += '.o' }
if ($Member -eq 'err_server_bin') { $objName = 'err_server.o' }
$objPath = Join-Path $wb $objName
if (-not (Test-Path $objPath)) {
    Copy-Item (Join-Path $root 'v2.1\example\MDK\HC32L17X.lib') $wb -Force
    Push-Location $wb; & $ar -x 'HC32L17X.lib' $objName | Out-Null; Pop-Location
}
if (-not (Test-Path $objPath)) { throw "extract failed: $objName" }

$incs = @(
    'v2.1\example\source', 'v2.1\example\driver', 'v2.1\example\driver\inc',
    'v2.1\common', 'v2.1\app', 'v2.1\example\server',
    'C:\Users\Admin\AppData\Local\Arm\Packs\ARM\CMSIS\5.9.0\CMSIS\Core\Include'
) | ForEach-Object { '-I' + (Resolve-Path $_).Path }

$out = Join-Path $wb ("mine_" + $Member + ".o")
$cargs = @('--target=arm-arm-none-eabi', '-mcpu=cortex-m0plus', '-std=c99',
           '-fshort-enums', '-fshort-wchar', '-O1', '-c', '-o', $out, (Join-Path $root $Src)) + $incs
if ($ExtraDefines) { $cargs += '-DRECON_VERIFY' }
Remove-Item $out -ErrorAction SilentlyContinue
& $cc @cargs
if (-not (Test-Path $out)) { throw 'compile failed' }

$vargs = @{ OrigObj = $objName; NewObj = ('mine_' + $Member + '.o') }
if ($Section.Count -gt 0) { $vargs.Section = $Section }
if ($Diff) { $vargs.Diff = $true }
Push-Location $wb
& (Join-Path $root 'agent_anlyze\tools\lcs_verify.ps1') @vargs | Out-String -Width 100
Pop-Location
