<#
.SYNOPSIS
  LCS 指令序列相似度校验（比对"复原源码编译结果"与"原始 .lib 目标文件"）

.DESCRIPTION
  用 fromelf --text -c 从两个目标文件里按节抽取指令，做归一化后求 LCS：
    相似度 = LCS 长度 / max(原始条数, 复原条数)

  归一化规则（抹掉编译器版本差异带来的噪声）：
    r0..r12 / sp / lr / pc        -> R
    #0x.. / #123                  -> #N
    裸十六进制/十进制数（DCD 等）  -> N
    __arm_cp.N_M（常量池标签）     -> CPOOL   括号号与节序号有关，纯噪声
    行尾 '; 符号' 注释             -> 丢弃

.PARAMETER OrigObj  原始目标文件（从 .lib 用 armar -x 解出）
.PARAMETER NewObj   复原源码编译出的目标文件
.PARAMETER Section  只比对指定节，可多次传入；缺省比对所有 .text.* 代码节
.PARAMETER Diff     对 Section 指定的节，逐条对齐打印两边指令（看差异用）

.EXAMPLE
  .\lcs_verify.ps1 -OrigObj orig.o -NewObj mine.o
  .\lcs_verify.ps1 -OrigObj orig.o -NewObj mine.o -Section .text.uploadCfgInit -Diff
#>
param(
    [Parameter(Mandatory=$true)][string]$OrigObj,
    [Parameter(Mandatory=$true)][string]$NewObj,
    [string[]]$Section = @(),
    [switch]$Diff
)

$ErrorActionPreference = 'Stop'
$fromelf = 'C:\Keil_v5\ARM\ARMCLANG\bin\fromelf.exe'
if (-not (Test-Path $fromelf)) { throw "fromelf not found: $fromelf" }

function Get-FromelfText([string]$obj) {
    $out = Join-Path $env:TEMP ("fe_" + [IO.Path]::GetRandomFileName() + ".txt")
    & $fromelf --text -c -o $out $obj | Out-Null
    if (-not (Test-Path $out)) { throw "fromelf failed on $obj" }
    $txt = Get-Content $out
    Remove-Item $out -Force
    return $txt
}

function Normalize([string]$s) {
    # 先切掉 ';' 后面的符号注释（DCD 行的符号也在这里）
    $t = ($s -split ';')[0]
    $t = $t.Trim().ToUpperInvariant()
    if (-not $t) { return $null }
    $t = $t -replace '\s+', ' '
    $t = $t -replace '__ARM_CP\.[0-9_]+', 'CPOOL'
    $t = $t -replace '\bR(1[0-2]|[0-9])\b', 'R'
    $t = $t -replace '\b(SP|LR|PC)\b', 'R'
    $t = $t -replace '#\s*-?0X[0-9A-F]+', '#N'
    $t = $t -replace '#\s*-?\d+', '#N'
    $t = $t -replace '\b0X[0-9A-F]+\b', 'N'
    $t = $t -replace '\b\d+\b', 'N'
    $t = $t -replace '\s*,\s*', ','
    return $t.Trim()
}

# 解析 fromelf 文本 -> 有序哈希表 { 节名 = ArrayList(归一化指令) }
function Parse-Sections([string[]]$lines) {
    $res = [ordered]@{}
    $cur = $null
    $re = '^\s+0x[0-9a-fA-F]+:\s+[0-9a-fA-F]+\s+\S*\s+(.*)$'
    foreach ($ln in $lines) {
        if ($ln -match "^\*\* Section #\d+ '([^']+)'") {
            $curMem = $Matches[1]
            if (-not $res.Contains($curMem)) { $res[$curMem] = New-Object System.Collections.ArrayList }
            $cur = $curMem
            continue
        }
        if ($ln -match '^\*\* Section #') { $cur = $null; continue }
        if (-not $cur) { continue }
        if ($ln -match $re) {
            $tok = Normalize $Matches[1]
            if ($tok) { [void]$res[$cur].Add($tok) }
        }
    }
    return $res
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
$empty = New-Object System.Collections.ArrayList

# -Diff 模式：逐条对齐打印
if ($Diff) {
    $secs = if ($Section.Count -gt 0) { $Section } else { $orig.Keys | Where-Object { $_ -like '.text.*' } }
    foreach ($s in $secs) {
        $a = if ($orig.Contains($s)) { $orig[$s] } else { $empty }
        $b = if ($new.Contains($s))  { $new[$s]  } else { $empty }
        "===== $s  (orig=$($a.Count) new=$($b.Count)) ====="
        $n = [Math]::Max($a.Count, $b.Count)
        for ($i = 0; $i -lt $n; $i++) {
            $x = if ($i -lt $a.Count) { $a[$i] } else { '<none>' }
            $y = if ($i -lt $b.Count) { $b[$i] } else { '<none>' }
            $mark = if ($x -eq $y) { '  ' } else { '!!' }
            '{0,4} {1} {2,-40} | {3}' -f $i, $mark, $x, $y
        }
        ''
    }
    return
}

$targets = if ($Section.Count -gt 0) { $Section } else {
    ($orig.Keys + $new.Keys) | Sort-Object -Unique | Where-Object {
        ($_ -like '.text.*' -or $_ -eq '.text') -and
        -not ($_ -like '.rel*') -and -not ($_ -like '*ARM.exidx*') -and
        (($orig[$_] | Measure-Object).Count + ($new[$_] | Measure-Object).Count) -gt 0
    }
}

$rows = @()
foreach ($s in $targets) {
    $a = if ($orig.Contains($s)) { $orig[$s] } else { $empty }
    $b = if ($new.Contains($s))  { $new[$s]  } else { $empty }
    $l = Get-LcsLen $a $b
    $den = [Math]::Max($a.Count, $b.Count)
    $sim = if ($den -gt 0) { [Math]::Round(100.0 * $l / $den, 1) } else { 0 }
    $rows += [pscustomobject]@{ Section = $s; Orig = $a.Count; New = $b.Count; LCS = $l; Sim = $sim }
}

$rows | Sort-Object Section | Format-Table -AutoSize
$totO = ($rows | Measure-Object Orig -Sum).Sum
$totN = ($rows | Measure-Object New  -Sum).Sum
$totL = ($rows | Measure-Object LCS  -Sum).Sum
$totD = [Math]::Max($totO, $totN)
"汇总: 原始=$totO 条  复原=$totN 条  LCS=$totL  总相似度=" + [Math]::Round(100.0*$totL/$totD,1) + "%"
