<#
.SYNOPSIS
  从 .lib 里解出某个成员对象，并用 fromelf 反汇编指定节（或全部节）

.DESCRIPTION
  纯粹的查看工具：把反汇编打到标准输出，便于在会话里逐条读。
  节名可只写函数名（自动补 .text. 前缀），也可写完整节名。

.PARAMETER Member   库成员名，如 err_server（可省略 .o）
.PARAMETER Section  要看的节/函数名，可多次；缺省输出全部 .text.* 节
.PARAMETER Lib      库路径

.EXAMPLE
  .\dump_lib.ps1 -Member err_server -Section ZT1_low_bat1_chk -Section ZT1_low_bat1_en
#>
param(
    [Parameter(Mandatory=$true)][string]$Member,
    [string[]]$Section = @(),
    [string]$Lib = 'v2.1\example\MDK\HC32L17X.lib'
)

$ErrorActionPreference = 'Stop'
$armar   = 'C:\Keil_v5\ARM\ARMCLANG\bin\armar.exe'
$fromelf = 'C:\Keil_v5\ARM\ARMCLANG\bin\fromelf.exe'

if (-not $Member.EndsWith('.o')) { $Member += '.o' }

# ★ 所有路径必须在 Push-Location 之前解析成绝对路径
$libAbs = (Resolve-Path $Lib).Path
$work   = Join-Path $env:TEMP ('dl_' + [IO.Path]::GetRandomFileName())
New-Item -ItemType Directory -Force -Path $work | Out-Null
Push-Location $work
& $armar -x $libAbs $Member 2>&1 | Out-Null
Pop-Location
$obj = Join-Path $work $Member
if (-not (Test-Path $obj)) { throw "extract failed: $Member" }

$txt = Join-Path $work 'fe.txt'
& $fromelf --text -c -o $txt $obj | Out-Null

# 归一化要看的节名
$want = @()
foreach ($s in $Section) {
    $want += $s
    if ($s -notlike '.text.*') { $want += ".text.$s" }
}

$lines = Get-Content $txt
$on = $null
foreach ($l in $lines) {
    if ($l -match "^\*\* Section #\d+ '\.text\.([^']+)'") {
        $on = $Matches[1]
        if ($want.Count -eq 0 -or ($want -contains $on) -or ($want -contains ".text.$on")) { "--- $on ---" }
        else { $on = "`0skip" }
        continue
    }
    if ($l -match '^\*\* Section #') { $on = $null; continue }
    if (-not $on) { continue }
    if ($on -eq "`0skip") { continue }
    if ($l -match '^\s+0x[0-9a-f]+:') { ($l.Trim() -replace '\s{2,}', ' | ') }
}

Remove-Item $work -Recurse -Force
