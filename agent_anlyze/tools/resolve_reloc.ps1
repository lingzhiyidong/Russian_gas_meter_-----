#Requires -Version 5
<#
  把 objdump -dr -l 的原始输出，转成「符号已解析」的可读反汇编。

  解析三类符号引用：
    1) bl / b 指令            —— objdump 已直接解析（R_ARM_THM_CALL）
    2) ldr rX,[pc,#N] 远偏移   —— 随后跟 R_ARM_THM_PC8 __arm_cp.k_m，
                                 再去查该池标签的 R_ARM_ABS32 得到真实符号
    3) ldr rX,[pc,#N] 近偏移   —— 段内偏移，没有 PC8 重定位；
                                 池里的 .word 自带 R_ARM_ABS32，直接标注在 .word 行尾

  用法：
    .\resolve_reloc.ps1 -In sys_run_bin.reloc.txt -Out sys_run_bin.annotated.txt
#>
param(
    [Parameter(Mandatory=$true)][string]$In,
    [Parameter(Mandatory=$true)][string]$Out
)

$lines = Get-Content -LiteralPath $In

# ---------- 第一遍：常量池标签 → 符号 ----------
$pool = @{}
$curLabel = $null
foreach ($l in $lines) {
    if ($l -match '^([0-9a-f]+) <(__arm_cp\.[0-9a-z_]+)>:') { $curLabel = $matches[2]; continue }
    if ($l -match '^([0-9a-f]+) <(\w+)>:')                  { $curLabel = $null;      continue }
    if ($curLabel -and $l -match 'R_ARM_ABS32\s+(\S+)') {
        $pool[$curLabel] = $matches[1]
        $curLabel = $null
    }
}

# ---------- 第二遍：输出 ----------
$outLines = New-Object System.Collections.Generic.List[string]
$i = 0
while ($i -lt $lines.Count) {
    $t = $lines[$i]

    # 源码行号压缩
    $t = $t -replace 'D:\\vs\\Lbs_Jj\\fdw_bin\\v2\.1\\example\\MDK/\.\./(?:bin|server)/[A-Za-z0-9_]+\.c:', '    @'

    # ---- .word（常量池 / 跳转表）----
    if ($t -match '^\s+([0-9a-f]+):\s+[0-9a-f]{8}\s+\.word') {
        $poolAddr = $matches[1]
        $sym = $null
        # 往后看两三行，找这条 .word 的 ABS32 重定位
        for ($k = $i + 1; $k -lt [Math]::Min($lines.Count, $i + 4); $k++) {
            if ($lines[$k] -match '^\s+' + $poolAddr + ':\s+R_ARM_ABS32\s+(\S+)') { $sym = $matches[1]; break }
            if ($lines[$k] -match '^\s+[0-9a-f]+:\s+[0-9a-f]{8}\s+\.word')    { break }
            if ($lines[$k] -match '^([0-9a-f]+) <')                            { break }
        }
        if ($sym) { $outLines.Add($t + '        = ' + $sym) } else { $outLines.Add($t) }
        $i++
        continue
    }

    # ---- ldr rX,[pc,#N] ----
    if ($t -match '^\s+[0-9a-f]+:\s+[0-9a-f ]+\s+ldr\s+\w+,\s+\[pc') {
        $t = $t -replace '\s*@\s*\([0-9a-f]+ <[^>]*>\)', ''
        $outLines.Add($t)
        # 紧跟的 PC8 重定位？
        for ($k = $i + 1; $k -lt [Math]::Min($lines.Count, $i + 3); $k++) {
            if ($lines[$k] -match 'R_ARM_THM_PC8\s+(__arm_cp\.[0-9a-z_]+)') {
                $lab = $matches[1]
                if ($pool.ContainsKey($lab)) { $outLines.Add('                    = ' + $pool[$lab]) }
                else                          { $outLines.Add('                    = ?' + $lab) }
                break
            }
        }
        $i++
        continue
    }

    # ---- 折叠纯重定位行 ----
    if ($t -match 'R_ARM_ABS32\s+\S+')   { $i++; continue }
    if ($t -match 'R_ARM_THM_CALL\s+\S+') { $i++; continue }
    if ($t -match 'R_ARM_THM_PC8\s+\S+')  { $i++; continue }
    if ($t -match '\.rel(\.|$)')          { $i++; continue }
    if ($t -match 'relocations applied')  { $i++; continue }

    $outLines.Add($t)
    $i++
}

Set-Content -LiteralPath $Out -Value $outLines -Encoding utf8
Write-Host ("  {0,-28} -> {1}   （常量池符号 {2} 个）" -f (Split-Path $In -Leaf), (Split-Path $Out -Leaf), $pool.Count)
