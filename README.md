# PSP Button Checker 1.0

PSP-2000向け、純正FWで使用できる単体の入力診断アプリ。Godotランタイムとは独立したプロジェクト。

- 十字キー、○×△□、L/R、START、SELECTの12ボタンをリアルタイムで表示。
- 緑の星印は押下中、橙の+は少なくとも一度検出済み。
- アナログスティックの0〜255生値と起動してからの最小・最大を表示。中心はおおむね128。
- ホームボタンは通常のPSP終了メニューを開く。STARTは終了せず検査用。
- HOME、音量、画面輝度などのシステム専用操作は通常ユーザーモードの検査対象外。

## Build

PSPDEV v20261203, GCC 15.2.0, make.
`export PSPDEV=/path/to/pspdev; export PATH="$PSPDEV/bin:$PATH"; make`
指定の純正FW向けPRXパッケージを生成。

## Install

EBOOT.PBP をメモリースティックの PSP/GAME/PSPButtonChecker/ にコピーする。
ゲーム → メモリースティックから起動。既存のGodotテストプログラムとは別フォルダ。

実機での入力値・各ボタンの動作は実機確認が必要。
