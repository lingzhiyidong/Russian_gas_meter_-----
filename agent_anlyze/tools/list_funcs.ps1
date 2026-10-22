<#
.SYNOPSIS
  列出 .lib 里某个成员对象的所有函数（节名 / 字节数 / 指令数 / 源码行号）

.DESCRIPTION
  组合 readelf（DWARF 取 DW_TAG_subprogram 的 name + decl_line）与
  fromelf（取 .text.* 节的实际字节数），产出一张可直接照做的复原清单。

.PARAMETER Member   库成员名，如 err_server.o（可省略 .o）
.PARAMETER Lib      库路径，缺省 v2.1\example\MDK\HC32L17X.lib

.EXAMPLE
  .\list_funcs.ps1 -Member err_server
#>
param(
    [Parameter(Mandatory=$true)][string]$Member,
    [string]$Lib = 'v2.1\example\MDK\HC32L17X.lib'
)

$ErrorActionPreference = 'Stop'
$armar   = 'C:\Keil_v5\ARM\ARMCLANG\bin\armar.exe'
$fromelf = 'C:\Keil_v5\ARM\ARMCLANG\bin\fromelf.exe'
$readelf = 'C:\Users\Admin\.eide\tools\gcc_arm\bin\arm-none-eabi-readelf.exe'

if (-not $Member.EndsWith('.o')) { $Member += '.o' }
$libAbs = (Resolve-Path $Lib).Path          # 必须在 Push-Location 之前解析
$work = Join-Path $env:TEMP ('lf_' + [IO.Path]::GetRandomFileName())
New-Item -ItemType Directory -Force -Path $work | Out-Null
Push-Location $work
& $armar -x $libAbs $Member 2>&1 | Out-Null
Pop-Location
$obj = Join-Path $work $Member
if (-not (Test-Path $obj)) { throw "extract failed: $Member" }

# --- DWARF: 子程序名 + 声明行 ---
$dwarf = & $readelf --debug-dump=info $obj 2>$null
$subs = @()
for ($i = 0; $i -lt $dwarf.Count; $i++) {
    if ($dwarf[$i] -notmatch 'DW_TAG_subprogram') { continue }
    $name = $null; $line = $null; $inl = $null; $ext = $null
    for ($j = $i + 1; $j -lt [Math]::Min($dwarf.Count, $i + 14); $j++) {
        $t = $dwarf[$j]
        if ($t -match 'DW_TAG_(?!subprogram)') { break }
        if (-not $name -and $t -match 'DW_AT_name\s*:\s*(?:\(indirect string, offset: 0x[0-9a-f]+\):\s*)?(\S+)\s*$') { $name = $Matches[1] }
        if ($null -eq $line -and $t -match 'DW_AT_decl_line\s*:\s*(\d+)') { $line = [int]$Matches[1] }
        if ($null -eq $inl -and $t -match 'DW_AT_inline\s*:\s*(\d+)') { $inl = [int]$Matches[1] }
        if ($t -match 'DW_AT_external\s*:\s*1') { $ext = 1 }
    }
    if ($name) { $subs += [pscustomobject]@{ Name = $name; Line = $line; Inline = $inl; Ext = $ext } }
}

# --- fromelf: .text.* 节字节数 + 指令条数 ---
$txtFile = Join-Path $work 'fe.txt'
& $fromelf --text -c -o $txtFile $obj | Out-Null
$fe = Get-Content $txtFile
$sects = @()
$cur = $null
foreach ($ln in $fe) {
    if ($ln -match "^\*\* Section #\d+ '([^']+)' .*Size\s*:\s*(\d+)") { }
    if ($ln -match "^\*\* Section #\d+ '\.text\.([^']+)'") {
        $cur = $Matches[1]
        $sects += [pscustomobject]@{ Fn = $cur; Bytes = 0; Insn = 0 }
        continue
    }
    if ($ln -match '^\*\* Section #') { $cur = $null; continue }
    if ($cur -and $ln -match '^\s+Size\s*:\s*(\d+) bytes') { $sects[-1].Bytes = [int]$Matches[1] }
    if ($cur -and $ln -match '^\s+0x[0-9a-f]+:\s+[0-9a-fA-F]+') { $sects[-1].Insn++ }
}

# --- 合并 ---
$rows = foreach ($s in $sects) {
    $d = $subs | Where-Object { $_.Name -eq $s.Fn } | Select-Object -First 1
    [pscustomobject]@{
        Function = $s.Fn
        Line     = if ($d) { $d.Line } else { $null }
        Bytes    = $s.Bytes
        Insn     = $s.Insn
        Inline   = if ($d -and $d.Inline) { 'yes' } else { '' }
        Ext      = if ($d -and $d.Ext) { 'ext' } else { 'static' }
    }
}
$rows | Sort-Object @{e={ if ($null -ne $_.Line) { $_.Line } else { 99999 } }}, Function | Format-Table -AutoSize

$tb = ($rows | Measure-Object Bytes -Sum).Sum
$ti = ($rows | Measure-Object Insn -Sum).Sum
"$Member : $($rows.Count) 个 .text.* 节 / $tb 字节 / $ti 条指令"
$extra = $subs | Where-Object { $sects.Fn -notcontains $_.Name } | Select-Object -ExpandProperty Name
if ($extra) { "另有 DWARF 子程序（无独立节，多为纯内联）：" + ($extra -join ', ') }

Remove-Item $work -Recurse -Force
