# CRM Thumbnail Provider

## ビルド

Windows x64 と Visual Studio の C++ デスクトップ開発ツール、Windows SDK が必要です。
x64 Native Tools Command Prompt から PowerShell を起動し、`./build.ps1` を実行してください。
生成先は `build/CrmThumbNative.dll` です。配布用に利用する場合は DLL と install.ps1、uninstall.ps1、LICENSE を同じフォルダにまとめてください。

EOS R5 Mark II（および同形式の Cinema RAW Light / .CRM）ファイルに、Windows エクスプローラー用のサムネイル表示を追加するツールです。

## できること

- .CRM ファイルがエクスプローラーの「大きいアイコン」「中アイコン」表示などで、実際の映像サムネイルとして表示されます
- 管理者権限なし・ユーザー単位（HKCU のみ）で登録するため、他のユーザーやシステム全体には影響しません
- .crm のダブルクリックで開くアプリのひも付けは変更しません

## 動作環境

- Windows 10 64bit 以降 / Windows 11
- サムネイルの元データは CRM ファイル冒頭に埋め込まれた 160x120 の JPEG です（Canon が正式公開していない THMB ボックスをバイナリ解析で特定しています）

## インストール

1. このフォルダ（CrmThumbNative.dll が入っているフォルダ）を好きな場所に置きます。** インストール後の移動は不可**です（移動すると登録が無効になります）。
2. PowerShell を開き、次のコマンドを実行します。

```powershell
cd "このフォルダのパス"
powershell -ExecutionPolicy Bypass -File .\install.ps1
```

3. スクリプト完了時にエクスプローラーが自動再起動します。その後 .CRM ファイルのサムネイルが表示されます。

反映されない場合：

サムネイルが表示されない場合は、サムネイル キャッシュの残留が原因の可能性があります。次のコマンドでキャッシュを削除して再試行してください。

```powershell
Stop-Process -Name explorer -Force
Remove-Item "$env:LOCALAPPDATA\Microsoft\Windows\Explorer\thumbcache_*.db" -Force -ErrorAction SilentlyContinue
Start-Process explorer.exe
```

## アンインストール

```powershell
powershell -ExecutionPolicy Bypass -File .\uninstall.ps1
```

アンインストール後、エクスプローラーが再起動します。

## ファイル構成

| ファイル | 説明 |
|---|---|
| CrmThumbNative.dll | サムネイル プロバイダー本体 |
| install.ps1 | 登録スクリプト（ユーザー単位） |
| uninstall.ps1 | 登録の解除スクリプト |
| CrmThumbNative.cpp | ソースコード（再ビルド用） |
| LICENSE | MIT ライセンス |

## 再ビルドする場合

Visual Studio 2022（Desktop C++ ワークロード）の「開発者プロンプト for VS 2022」を開き、このフォルダで次のコマンドを実行します。

```bat
cl /EHsc /O2 /LD /DUNICODE /D_UNICODE CrmThumbNative.cpp /link gdiplus.lib ole32.lib user32.lib shell32.lib
```

## 既知の制限

- サムネイルはファイル冒頭の埋め込み JPEG のみを使います。動画全体をデコードしないため、フォルダを開いても高速です。
- Canon の公式仕様ではないため、他のカメラ機種の CRM や将来の形式では動作しない、または表示が異なる可能性があります。
- 64bit Windows のみ（32bit 版 DLL は同梱していません）。

## ライセンス・免責

MITライセンス（LICENSE 参照）。無保証です。レジストリ（HKCU）に変更を加えますが、uninstall.ps1 でいつでも元に戻せます。
