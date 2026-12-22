<#
.SYNOPSIS
  .CRM サムネイル プロバイダーの登録を削除します。
#>
param(
    [switch]$NoRestart
)

$ErrorActionPreference = 'SilentlyContinue'
$clsid   = '{5B6E7D8C-0A1B-4C2D-9E3F-4A5B6C7D8E9F}'
$shellEx = '{e357fccd-a995-4576-b01f-234630154e96}'

reg delete "HKCU\Software\Classes\SystemFileAssociations\.crm\ShellEx\$shellEx" /f | Out-Null
reg delete "HKCU\Software\Classes\CLSID\$clsid" /f | Out-Null

$left1 = reg query "HKCU\Software\Classes\SystemFileAssociations\.crm\ShellEx\$shellEx" 2>$null
$left2 = reg query "HKCU\Software\Classes\CLSID\$clsid" 2>$null
if (-not $left1 -and -not $left2) {
    Write-Host "登録を削除しました。"
} else {
    Write-Warning "一部のキーが残っている可能性があります。手動で確認してください。"
}

if (-not $NoRestart) {
    Stop-Process -Name explorer -Force -ErrorAction SilentlyContinue
    Start-Sleep -Seconds 2
    Start-Process explorer.exe
    Write-Host "エクスプローラーを再起動しました。"
}