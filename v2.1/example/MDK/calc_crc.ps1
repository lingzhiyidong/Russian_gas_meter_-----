param([string]$AxfFile = "output\release\HC32L17X.axf")

# 读取AXF文件为字节数组
$bytes = [System.IO.File]::ReadAllBytes($AxfFile)
$fileSize = $bytes.Length

# 计算CRC over 前0xFFFE字节（跳过最后2字节CRC存储区）
$crc = [uint16]0xFFFF
for ($i = 0; $i -lt 0xFFFE; $i++) {
    $crc = $crc -bxor $bytes[$i]
    for ($j = 0; $j -lt 8; $j++) {
        if ($crc -band 1) { $crc = ($crc -shr 1) -bxor 0xA001 }
        else              { $crc =  $crc -shr 1 }
    }
}
Write-Host "CRC = 0x$($crc.ToString('X4'))" -ForegroundColor Green

# 在AXF文件中搜索0xFFFF占位符（EXPECTED_CRC的初始值）
# 从文件末尾往前找，避免误匹配代码中的0xFFFF
$found = $false
for ($i = $fileSize - 2; $i -ge 0; $i--) {
    if ($bytes[$i] -eq 0xFF -and $bytes[$i + 1] -eq 0xFF) {
        # 找到占位符，替换为实际CRC值
        $bytes[$i] = $crc -band 0xFF
        $bytes[$i + 1] = ($crc -shr 8) -band 0xFF
        $found = $true
        break
    }
}

if ($found) {
    [System.IO.File]::WriteAllBytes($AxfFile, $bytes)
    Write-Host "Patched AXF: $AxfFile" -ForegroundColor Green
} else {
    Write-Host "ERROR: Cannot find placeholder 0xFFFF in AXF" -ForegroundColor Red
}
Read-Host "Press Enter to exit"