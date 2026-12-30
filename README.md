# CRM Thumbnail Provider

[ご要望・不具合報告 / Feedback & bug reports](https://yutakemo-app.yutakemo.workers.dev/support) · 非公開 / Private

Canonの動画ファイル（.CRM）のサムネイルを、エクスプローラーに表示します。

[**Download / ダウンロード**](https://github.com/ytkm-lab/crm-thumbnail-provider/releases/latest) · [日本語](https://yutakemo-app.yutakemo.workers.dev/crm) · [English guide](https://yutakemo-app.yutakemo.workers.dev/en-crm)

<img src="./preview.svg" width="580" alt="CRM Thumbnail Provider File Explorer example">

*Illustration / エクスプローラーの表示例（模式図）*

## Canon CRM thumbnails in Windows File Explorer

Preview Canon RAW clips in a folder using the JPEG embedded in each supported .CRM file. Designed for EOS R5 Mark II footage.

1. On Windows 10 or 11 x64, download CRM-Thumbnail-Provider-win64.zip from Assets.
2. Extract the ZIP to a permanent folder. Save your work first because the installer restarts Explorer.
3. Run install.ps1 from PowerShell in that folder. Keep the folder in place.
4. Select Medium icons or Large icons in File Explorer. Run uninstall.ps1 to remove the extension.

The extension registers for the current Windows user. It needs an embedded JPEG preview.

## できること

- .CRM ファイルがエクスプローラーの「大きいアイコン」「中アイコン」表示などで、実際の映像サムネイルとして表示されます
- 管理者権限なし・ユーザー単位（HKCU のみ）で登録するため、他のユーザーやシステム全体には影響しません
- .crm のダブルクリックで開くアプリのひも付けは変更しません

## 動作環境

- Windows 10 64bit 以降 / Windows 11
- サムネイルの元データは CRM ファイル冒頭に埋め込まれた 160x120 の JPEG です（Canon が正式公開していない THMB ボックスをバイナリ解析で特定しています）

## インストール

1. このフォルダ（CrmThumbNative.dll が入っているフォルダ）を好きな場所に置きます。**インストール後の移動は不可**です（移動すると登録が無効になります）。
2. PowerShell を開き、次のコマンドを実行します。

```powershell
cd "このフォルダのパス"
powershell -ExecutionPolicy Bypass -File .\install.ps1
```

3. スクリプト完了時にエクスプローラーが自動再起動します。その後 .CRM ファイルのサムネイルが表示されます。

## アンインストール

```powershell
powershell -ExecutionPolicy Bypass -File .\uninstall.ps1
```

アンインストール後、エクスプローラーが再起動します。

## Build from source / ビルド

Visual Studio 2022 の C++ デスクトップ開発ツールと Windows SDK が必要です。x64 Native Tools Command Prompt から PowerShell を開き、リポジトリ直下で `./build.ps1` を実行します。生成した `build/CrmThumbNative.dll` と両方のスクリプト、LICENSE を同じ配布フォルダーに入れてください。

## 既知の制限

- サムネイルはファイル冒頭の埋め込み JPEG のみを使います。動画全体をデコードしないため、フォルダを開いても高速です。
- Canon の公式仕様ではないため、他のカメラ機種の CRM や将来の形式では動作しない、または表示が異なる可能性があります。
- 64bit Windows のみ（32bit 版 DLL は同梱していません）。

## ライセンス・免責

MITライセンス（LICENSE 参照）。無保証です。レジストリ（HKCU）に変更を加えますが、uninstall.ps1 でいつでも元に戻せます。
