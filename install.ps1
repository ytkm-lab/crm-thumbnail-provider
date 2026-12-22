<#
.SYNOPSIS
  EOS R5 Mark II の Cinema RAW Light (.CRM) ファイルにエクスプローラー用サムネイル
  プロバイダーを登録します（ユーザー単位・管理者不要）。
.DESCRIPTION
  HKCU に SHLogin 用のレジストリキーを作成し、CrmThumbNative.dll を登録します。
  -NoRestart を付けない場合、登録完了後にエクスプローラーを再起動します。
#>
param(
    [switch]$NoRestart
)

$ErrorActionPreference = 'Stop'
$clsid   = '{5B6E7D8C-0A1B-4C2D-9E3F-4A5B6C7D8E9F}'
$shellEx = '{e357fccd-a995-4576-b01f-234630154e96}'   # IThumbnailProvider
$dll     = Join-Path $PSScriptRoot 'CrmThumbNative.dll'

if (-not (Test-Path -LiteralPath $dll)) {
    throw "CrmThumbNative.dll が見つかりません: $dll"
}
if ([Environment]::Is64BitOperatingSystem -eq $false) {
    throw "64bit Windows である必要があります。"
}

reg add "HKCU\Software\Classes\SystemFileAssociations\.crm\ShellEx\$shellEx" /ve /d $clsid /f | Out-Null
reg add "HKCU\Software\Classes\CLSID\$clsid" /ve /d "CRM Thumbnail Provider (Cinema RAW Light)" /f | Out-Null
reg add "HKCU\Software\Classes\CLSID\$clsid\InprocServer32" /ve /d $dll /f | Out-Null
reg add "HKCU\Software\Classes\CLSID\$clsid\InprocServer32" /v "ThreadingModel" /d "Both" /f | Out-Null

# 書き込み結果を検証
$check1 = (reg query "HKCU\Software\Classes\SystemFileAssociations\.crm\ShellEx\$shellEx" /ve) -join "`n"
$check2 = (reg query "HKCU\Software\Classes\CLSID\$clsid\InprocServer32" /ve) -join "`n"
if ($check1 -notmatch [regex]::Escape($clsid)) { throw "SystemFileAssociations の登録に失敗しました。" }
if ($check2 -notmatch [regex]::Escape($dll))   { throw "CLSID の登録に失敗しました。" }

Write-Host "登録が完了しました: .crm サムネイル プロバイダー (CLSID $clsid)"

if (-not $NoRestart) {
    Stop-Process -Name explorer -Force -ErrorAction SilentlyContinue
    Start-Sleep -Seconds 2
    Start-Process explorer.exe
    Write-Host "エクスプローラーを再起動しました。"
}