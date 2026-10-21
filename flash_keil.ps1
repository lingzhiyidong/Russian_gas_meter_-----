#Requires -Version 5
<#
.SYNOPSIS
    用 Keil 编译，再用 J-Link 烧录，烧完自动复位并运行。

.DESCRIPTION
    为什么需要这个脚本：
    Keil 的 Download（Utilities -> Flash）能正确把镜像写进 Flash（经逐字节比对，与
    .axf 镜像零差异），但它传给 J-Link 的器件名是通用的 "Cortex-M0+"，导致下载结束
    后 J-Link 不会把芯片正确复位到应用程序 —— CPU 被留在 RAM 里的 Flash 算法缓冲区
    （PC = 0x20000000），应用程序一行都没执行，表现为 LCD 全黑、按键无反应。

    本脚本改用 J-Link 命令行烧录同一个 hex，并在烧完后执行 reset + go，
    每次都能正常进应用。

.PARAMETER Rebuild
    先全量重建（UV4 -r），否则只做增量编译。

.PARAMETER SkipBuild
    不编译，直接烧录现有的 hex。

.PARAMETER Speed
    J-Link SWD 速度，单位 kHz，默认 4000。

.EXAMPLE
    .\flash_keil.ps1
    增量编译 + 烧录 + 复位运行

.EXAMPLE
    .\flash_keil.ps1 -Rebuild
    全量重建 + 烧录 + 复位运行
#>
[CmdletBinding()]
param(
    [switch]$Rebuild,
    [switch]$SkipBuild,
    [int]$Speed = 4000
)

$ErrorActionPreference = 'Stop'

$root   = Split-Path -Parent $MyInvocation.MyCommand.Definition
$proj   = Join-Path $root 'v2.1\example\MDK\HC32L17X.uvprojx'
$mdkOut = Join-Path $root 'v2.1\example\MDK\output\release'
$hex    = Join-Path $mdkOut 'Russia_USM_Direct_UZ.hex'
$axf    = Join-Path $mdkOut 'Russia_USM_Direct_UZ.axf'
$uv4    = 'C:\Keil_v5\UV4\UV4.exe'
$jlink  = 'C:\Program Files\SEGGER\JLink\JLink.exe'

function Fail($msg) { Write-Host "[失败] $msg" -ForegroundColor Red; exit 1 }

if (-not (Test-Path $proj))  { Fail "找不到 Keil 工程: $proj" }
if (-not (Test-Path $uv4))   { Fail "找不到 UV4.exe: $uv4" }
if (-not (Test-Path $jlink)) { Fail "找不到 JLink.exe: $jlink" }

# ---------------------------------------------------------------- 1) 编译
if (-not $SkipBuild) {
    $mode = if ($Rebuild) { '-r' } else { '-b' }
    $log  = Join-Path $mdkOut 'flash_build.log'
    if (Test-Path $log) { Remove-Item $log -Force }

    Write-Host "==> Keil 编译 ($mode) ..." -ForegroundColor Cyan
    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName        = $uv4
    $psi.Arguments       = "$mode `"$proj`" -t HC32L17X_Release -j0 -o `"$log`""
    $psi.UseShellExecute = $false
    $p = [System.Diagnostics.Process]::Start($psi)
    if (-not $p.WaitForExit(600000)) { Fail 'Keil 编译超时' }

    if (Test-Path $log) {
        Get-Content $log | Where-Object { $_ -match 'Program Size|Error|Warning|\.axf' } |
            ForEach-Object { Write-Host "    $_" }
    }
    if ($p.ExitCode -ne 0) { Fail "Keil 编译失败 (ExitCode=$($p.ExitCode))，看 $log" }
    Write-Host "    编译 OK" -ForegroundColor Green
}

# ---------------------------------------------------------------- 2) 检查产物
if (-not (Test-Path $hex)) { Fail "找不到 hex: $hex （先去掉 -SkipBuild 编译一次）" }
$h = Get-Item $hex
if (-not $SkipBuild -and (Test-Path $axf)) {
    $a = Get-Item $axf
    if ($h.LastWriteTime -lt $a.LastWriteTime) {
        Write-Host "[警告] hex 比 axf 旧，可能没重新生成 —— 建议加 -Rebuild 全量重建" -ForegroundColor Yellow
    }
}
Write-Host ("    待烧录: {0}  ({1:N0} 字节, {2})" -f $h.Name, $h.Length, $h.LastWriteTime)

# ---------------------------------------------------------------- 3) 烧录
$jsc = Join-Path ([System.IO.Path]::GetTempPath()) 'flash_keil.jlink'
@(
    'device HC32L196MCTA'
    'si SWD'
    "speed $Speed"
    'connect'
    'h'
    "loadfile `"$hex`""
    'mem32 0x00000000 4'
    'r'          # 关键：Keil 下载完少了这一步
    'g'
    'exit'
) | Set-Content -Path $jsc -Encoding ASCII

Write-Host '==> J-Link 烧录 ...' -ForegroundColor Cyan
$out  = & $jlink -CommanderScript $jsc 2>&1
$text = ($out | Out-String)
$out | Where-Object {
    $_ -match 'Flash download|Programmed|Verify|O\.K\.|^00000000 =|Error|ERROR|Cannot|Failed to attach'
} | ForEach-Object { Write-Host "    $($_.ToString().Trim())" }

if ($text -match 'Skipped\. Contents already match') {
    Write-Host '    (Flash 内容与镜像一致，J-Link 跳过重复写入 —— 正常)' -ForegroundColor DarkGray
}
if ($text -match 'Error:|ERROR:') { Fail 'J-Link 烧录报错，看上面的输出' }
if ($text -notmatch 'O\.K\.')     { Fail 'J-Link 没有返回 O.K.，烧录可能未完成' }

Write-Host ''
Write-Host '==> 烧录完成，芯片已复位并运行，LCD 应该正常显示。' -ForegroundColor Green
