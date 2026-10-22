#Requires -Version 5
<#
  把 objdump -dr -l 的原始输出，转成「符号已解析」的可读反汇编。

  做两件事：
    1) ldr rX,[pc,#N] 之后的 R_ARM_THM_PC8 __arm_cp.k_m  →  查 __arm_cp.k_m 的
       R_ARM_ABS32 重定位，把它替换成真正的全局变量 / 函数名
    2) bl 之后的 R_ARM_THM_CALL 已经由 objdump 解析过，保留

  用法：
    .\resolve_reloc.ps1 -In sys_run_bin.reloc.txt -Out sys_run_bin.annotated.txt
#>
param(
    [Parameter(Mandatory=$true)][string]$In,
    [Parameter(Mandatory=$true)][string]$Out
)

$lines = Get-Content -LiteralPath $In

# ---------- 第一遍：建立 常量池标签 → 符号 的映射 ----------
$pool = @{}          # '__arm_cp.6_0' -> 'drv_umu_register_cb'
$curLabel = $null
foreach ($l in $lines) {
    if ($l -match '^([0-9a-f]+) <(__arm_cp\.[0-9a-z_]+)>:') {
        $curLabel = $matches[2]
        continue
    }
    if ($l -match '^([0-9a-f]+) <(\w+)>:') {      # 进入下一个函数，重置
        $curLabel = $null
        continue
    }
    if ($curLabel -and $l -match 'R_ARM_ABS32\s+(\S+)') {
        $pool[$curLabel] = $matches[1]
        $curLabel = $null
    }
}

# ---------- 第二遍：输出 ----------
$outLines = New-Object System.Collections.Generic.List[string]
$pending = $null                                   # 上一条 ldr 对应的池标签

foreach ($l in $lines) {
    $t = $l

    # 源码行号：把冗长的原始路径压成 @行号
    $t = $t -replace 'D:\\vs\\Lbs_Jj\\fdw_bin\\v2\.1\\example\\MDK/\.\./(?:bin|server)/[A-Za-z0-9_]+\.c:', '    @'

    # ldr rX,[pc,#N]  —— 记下随后的池标签
    if ($t -match '^\s+[0-9a-f]+:\s+[0-9a-f ]+\s+ldr\s+\w+,\s+\[pc') {
        # 去掉 objdump 给的误导性注释，等重定位来填
        $t = $t -replace '\s*@\s*\([0-9a-f]+ <[^>]*>\)', ''
        $outLines.Add($t)
        $pending = $true
        continue
    }

    # 重定位行
    if ($t -match 'R_ARM_THM_PC8\s+(__arm_cp\.[0-9a-z_]+)') {
        $lab = $matches[1]
        if ($pool.ContainsKey($lab)) {
            $sym = $pool[$lab]
            $outLines.Add(('                    = ' + $sym))
        } else {
            $outLines.Add(('                    = ?' + $lab))
        }
        $pending = $null
        continue
    }

    # 纯重定位行（.word 的 ABS32）折叠掉，减少噪音
    if ($t -match 'R_ARM_ABS32\s+\S+') { continue }
    if ($t -match 'R_ARM_THM_CALL\s+\S+') { continue }
    if ($t -match '\.rel(\.|$)') { continue }
    if ($t -match 'relocations applied') { continue }

    $outLines.Add($t)
}

Set-Content -LiteralPath $Out -Value $outLines -Encoding utf8
Write-Host ("  {0} -> {1}  （常量池符号 {2} 个）" -f (Split-Path $In -Leaf), (Split-Path $Out -Leaf), $pool.Count)
