<#
.SYNOPSIS
  从 readelf --debug-dump=info 的输出里抽取"每个函数的名字 / 声明行 / 内联标记 / 形参与局部变量的类型"，
  以及所有复合类型（struct/union）的成员与字节偏移。

.DESCRIPTION
  复原预编译库时用来快速回答："这个函数在第几行声明、形参叫什么、局部变量是什么类型"。
  类型解析到 typedef/基础类型名，指针/数组会标出来，够写可编译代码用。

.PARAMETER Dwarf   raw/<obj>.dwarf.txt 路径
.PARAMETER Func    只看某个函数（缺省全部列出）
.PARAMETER Types   只打印复合类型的成员表

.EXAMPLE
  .\dwarf_vars.ps1 -Dwarf agent_anlyze\raw\eep_server_bin.dwarf.txt -Func readFreezeData
  .\dwarf_vars.ps1 -Dwarf agent_anlyze\raw\eep_server_bin.dwarf.txt -Types
#>
param(
    [Parameter(Mandatory=$true)][string]$Dwarf,
    [string]$Func = '',
    [switch]$Types
)

$ErrorActionPreference = 'Stop'
$lines = Get-Content $Dwarf

# ---- 解析成 DIE 列表：每条含 depth/off/tag/attrs ----
$dies = New-Object System.Collections.ArrayList
$cur = $null
foreach ($ln in $lines) {
    if ($ln -match '^ <(\d+)><([0-9a-f]+)>:\s+Abbrev Number:\s+\d+\s+\((DW_TAG_\w+)\)') {
        if ($cur) { [void]$dies.Add($cur) }
        $cur = [pscustomobject]@{
            Depth  = [int]$Matches[1]
            Off    = $Matches[2]
            Tag    = $Matches[3]
            Attrs  = @{}
        }
        continue
    }
    if (-not $cur) { continue }
    if ($ln -match '^\s+<[0-9a-f]+>\s+(DW_AT_\w+)\s*:\s*(.*)$') {
        $k = $Matches[1]; $v = $Matches[2]
        $v = $v -replace '\(indirect string, offset: 0x[0-9a-f]+\):\s*', ''
        if ($v -match '<0x([0-9a-f]+)>') { $v = '0x' + $Matches[1] }
        elseif ($v -match '^(\d+)') { $v = $Matches[1] }
        if (-not $cur.Attrs.ContainsKey($k)) { $cur.Attrs[$k] = $v.Trim() }
    }
}
if ($cur) { [void]$dies.Add($cur) }

$byOff = @{}
foreach ($d in $dies) { if (-not $byOff.ContainsKey($d.Off)) { $byOff[$d.Off] = $d; $byOff['0x' + $d.Off] = $d } }

function Resolve-Type([string]$off, [int]$depth = 0) {
    if (-not $off -or $depth -gt 8) { return '?' }
    $e = $byOff[$off]
    if (-not $e) { return "<?$off>" }
    $typeAttr = $e.Attrs['DW_AT_type']
    switch -Regex ($e.Tag) {
        'DW_TAG_typedef|DW_TAG_base_type' {
            if ($e.Attrs['DW_AT_name']) { return $e.Attrs['DW_AT_name'] }
            return '?'
        }
        'DW_TAG_pointer_type'      { return 'ptr(' + (Resolve-Type $typeAttr ($depth+1)) + ')' }
        'DW_TAG_const_type'        { return 'const ' + (Resolve-Type $typeAttr ($depth+1)) }
        'DW_TAG_volatile_type'     { return 'volatile ' + (Resolve-Type $typeAttr ($depth+1)) }
        'DW_TAG_array_type'        { return 'array(' + (Resolve-Type $typeAttr ($depth+1)) + ')' }
        'DW_TAG_structure_type'    { if ($e.Attrs['DW_AT_name']) { return "struct $($e.Attrs['DW_AT_name'])" } else { return 'struct(anon)' } }
        'DW_TAG_union_type'        { if ($e.Attrs['DW_AT_name']) { return "union $($e.Attrs['DW_AT_name'])" } else { return 'union(anon)' } }
        'DW_TAG_enumeration_type'  { if ($e.Attrs['DW_AT_name']) { return "enum $($e.Attrs['DW_AT_name'])" } else { return 'enum(anon)' } }
        'DW_TAG_subroutine_type'   { return 'funcptr' }
        default                    { return $e.Tag -replace 'DW_TAG_','' }
    }
}

if ($Types) {
    foreach ($i in 0..($dies.Count - 1)) {
        $e = $dies[$i]
        if ($e.Depth -ne 1) { continue }
        if ($e.Tag -notmatch 'DW_TAG_(structure|union)_type') { continue }
        if (-not $e.Attrs['DW_AT_byte_size']) { continue }
        $nm = if ($e.Attrs['DW_AT_name']) { $e.Attrs['DW_AT_name'] } else { '(anon)' }
        $kind = ($e.Tag -replace 'DW_TAG_','')
        "--- $kind $nm  size=$($e.Attrs['DW_AT_byte_size'])  decl_line=$($e.Attrs['DW_AT_decl_line']) @0x$($e.Off) ---"
        for ($j = $i + 1; $j -lt $dies.Count -and $dies[$j].Depth -gt $e.Depth; $j++) {
            $m = $dies[$j]
            if ($m.Depth -ne 2 -or $m.Tag -ne 'DW_TAG_member') { continue }
            $loc = if ($m.Attrs['DW_AT_data_member_location']) { $m.Attrs['DW_AT_data_member_location'] } else { '?' }
            "    +{0,-3} {1,-28} {2}" -f $loc, (Resolve-Type $m.Attrs['DW_AT_type']), ($m.Attrs['DW_AT_name'])
        }
        ''
    }
    return
}

foreach ($i in 0..($dies.Count - 1)) {
    $d = $dies[$i]
    if ($d.Depth -ne 1 -or $d.Tag -ne 'DW_TAG_subprogram') { continue }
    $name = $d.Attrs['DW_AT_name']
    if (-not $name) { continue }
    if ($Func -and $name -ne $Func) { continue }
    $inline = $d.Attrs['DW_AT_inline']
    $inlineMap = @{ '1' = ' inline=inlined'; '3' = ' inline=declared'; '0' = '' }
    $inlineTxt = if ($inline) { $inlineMap[$inline] } else { '' }
    "===== {0}   decl_line={1}{2} =====" -f $name, $d.Attrs['DW_AT_decl_line'], $inlineTxt
    $ret = $d.Attrs['DW_AT_type']
    if ($ret) { "    returns: " + (Resolve-Type $ret) }
    for ($j = $i + 1; $j -lt $dies.Count -and $dies[$j].Depth -gt 1; $j++) {
        $m = $dies[$j]
        if ($m.Depth -ne 2) { continue }
        if ($m.Tag -ne 'DW_TAG_formal_parameter' -and $m.Tag -ne 'DW_TAG_variable') { continue }
        $kind = if ($m.Tag -eq 'DW_TAG_formal_parameter') { 'param' } else { 'var  ' }
        "    {0} {1,-26} {2,-14} decl_line={3}" -f $kind, (Resolve-Type $m.Attrs['DW_AT_type']), $m.Attrs['DW_AT_name'], $m.Attrs['DW_AT_decl_line']
    }
}
