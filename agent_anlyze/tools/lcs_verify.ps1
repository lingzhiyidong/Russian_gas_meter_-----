<#
.SYNOPSIS
  LCS 指令序列相似度校验（用于比对"复原源码编译结果"与"原始 .lib 目标文件"）

.DESCRIPTION
  两次 fromelf --text -c 的文本里按节抽取指令，做寄存器/立即数/符号归一化后求 LCS，
  输出 相似度 = LCS 长度 / max(原始条数, 复原条数)。

.PARAMETER OrigObj   原始目标文件（从 .lib 解出）
.PARAMETER NewObj    复原源码编译出的目标文件
.PARAMETER Section   节名，可多次；缺省比对两边共有的全部 .text.* 节
#>
param(
    [Parameter(Mandatory=$true)][string]$OrigObj,
    [Parameter(Mandatory=$true)][string]$NewObj,
    [string[]]$Section = @()
)

$ErrorActionPreference = 'Stop'
$fromelf = 'C:\Keil_v5\ARM\ARMCLANG\bin\fromelf.exe'
if (-not (Test-Path $fromelf)) { throw "fromelf not found: $fromelf" }

function Get-FromelfText([string]$obj) {
    $out = Join-Path $env:TEMP ("fe_" + [IO.Path]::GetFileNameWithoutExtension($obj) + "_" + [IO.Path]::GetRandomFileName() + ".txt")
    & $fromelf --text -c -o $out $obj | Out-Null
    if (-not (Test-Path $out)) { throw "fromelf failed on $obj" }
    $txt = Get-Content $out
    Remove-Item $out -Force
    return $txt
}

# 解析 fromelf 文本 → @{ 节名 = @( 归一化指令 token ... ) }
function Parse-Sections([string[]]$lines) {
    $res = [ordered]@{}
    $cur = $null
    $re = '^\s+0x([0-9a-fA-F]+):\s+([0-9a-fA-F]+)\s+\S*\s+(.*)$'
    foreach ($ln in $lines) {
        if ($ln -match "^\.text\." -or $ln -match "^i\.text\.") {
            # 命名节行（无缩进）；跳过 '** Section #n' 头部
        }
        if ($ln -match "^\*\* Section #\d+ '([^']+)'") { $cur = $Matches[1]; if (-not $res.Contains($cur)) { $res[$cur] = New-Object System.Collections.ArrayList }; continue }
        if ($ln -match '^\*\* Section #') { $cur = $null; continue }
        if (-not $cur) { continue }
        if ($ln -match $re) {
            $body = $Matches[3]
            # 去掉行尾注释（; ...）
            $body = ($body -split ';')[0].Trim()
            if ($body) { [void]$res[$cur].Add((Normalize $body)) }
        }
    }
    return $res
}

function Normalize([string]$s) {
    $t = $s.ToUpperInvariant()
    $t = $t -replace '\s+', ' '
    $t = $t -replace '\bR(1[0-2]|[0-9])\b', 'R'
    $t = $t -replace '\b(SP|LR|PC)\b', 'R'
    $t = $t -replace '__ARM_CP\.[0-9_]+', 'CPOOL'   # 编译器自动生成的常量池标签，与节序号有关，属噪声
    $t = $t -replace '#\s*-?0X[0-9A-F]+', '#N'
    $t = $t -replace '#\s*-?\d+', '#N'
    $t = $t -replace '\b0X[0-9A-F]+\b', 'N'
    $t = $t -replace '\b\d+\b', 'N'
    $t = $t -replace '\s*,\s*', ','
    return $t.Trim()
}

function Get-LcsLen($a, $b) {
    $n = $a.Count; $m = $b.Count
    if ($n -eq 0 -or $m -eq 0) { return 0 }
    $prev = New-Object 'int[]' ($m + 1)
    $cur  = New-Object 'int[]' ($m + 1)
    for ($i = 1; $i -le $n; $i++) {
        $ai = $a[$i - 1]
        for ($j = 1; $j -le $m; $j++) {
            if ($ai -eq $b[$j - 1]) { $cur[$j] = $prev[$j - 1] + 1 }
            elseif ($prev[$j] -ge $cur[$j - 1]) { $cur[$j] = $prev[$j] }
            else { $cur[$j] = $cur[$j - 1] }
        }
        $tmp = $prev; $prev = $cur; $cur = $tmp
        [Array]::Clear($cur, 0, $cur.Length)
    }
    return $prev[$m]
}

$orig = Parse-Sections (Get-FromelfText $OrigObj)
$new  = Parse-Sections (Get-FromelfText $NewObj)

$targets = if ($Section.Count -gt 0) { $Section } else {
    ($orig.Keys + $new.Keys) | Sort-Object -Unique | Where-Object {
        ($_ -like '.text.*' -or $_ -eq '.text') -and
        -not ($_ -like '.rel*') -and -not ($_ -like '*ARM.exidx*') -and
        (($orig[$_]  | Measure-Object).Count + ($new[$_] | Measure-Object).Count) -gt 0
    }
}

$rows = @()
foreach ($s in $targets) {
    $a = if ($orig.Contains($s)) { $orig[$s] } else { New-Object System.Collections.ArrayList }
    $b = if ($new.Contains($s))  { $new[$s]  } else { New-Object System.Collections.ArrayList }
    $l = Get-LcsLen $a $b
    $den = [Math]::Max($a.Count, $b.Count)
    $sim = if ($den -gt 0) { [Math]::Round(100.0 * $l / $den, 1) } else { 0 }
    $rows += [pscustomobject]@{
        Section = $s
        Orig    = $a.Count
        New     = $b.Count
        LCS     = $l
        Sim     = $sim
    }
}

$rows | Sort-Object Section | Format-Table -AutoSize
$totO = ($rows | Measure-Object Orig -Sum).Sum
$totN = ($rows | Measure-Object New  -Sum).Sum
$totL = ($rows | Measure-Object LCS  -Sum).Sum
$totD = [Math]::Max($totO, $totN)
"汇总: 原始=$totO 条  复原=$totN 条  LCS=$totL  总相似度=" + [Math]::Round(100.0*$totL/$totD,1) + "%"