# ピクセルコピープロセス（PixCopyProc）設計書

## 1. 要件識別子

| ID | 要件 |
|---|---|
| FR-01 | Linux上で単独動作するCアプリケーションとする。 |
| FR-02 | プログラム名称をPixCopyProcとする。 |
| FR-03 | VFBの32bit RGB映像を指定メモリー領域へコピーする。 |
| FR-04 | コピー元・コピー先の幅と高さを起動時設定から取得する。 |
| FR-05 | コピー先とコピー元のアスペクト比を一致させる。 |
| FR-06 | 右回り90度単位の回転を指定できる。 |
| FR-07 | 左上を(0,0)、Xを横軸、Yを縦軸とする。 |
| FR-08 | 指定周期でコピーする。 |
| FR-09 | `/usr/bin/PixCopyProc.ini`を「[パラメータ名] : 10進数値」で読み込む。 |
| FR-10 | 周期間隔はms単位で指定する。 |

## 2. 前提とインターフェース

- 1画素は4バイトのRGBxデータとし、4バイトを変更せずコピーする。
- `--source` と `--destination` で指定したLinuxファイルまたはデバイスを、
  それぞれオフセット0から `mmap(2)` する。VFBデバイス固有の設定は行わない。
- `/usr/bin/PixCopyProc.ini`の設定値は数値6項目のみとする。入力・出力
  パスはCLIで指定する。
- コピー先の寸法は、回転後の映像の論理寸法とする。90/270度では幅と高さが
  入れ替わるため、アスペクト比判定も回転後の寸法で行う。
- 寸法が異なる場合は最近傍サンプリングで拡大・縮小する。
- SIGINT/SIGTERMで停止し、通常終了する。

## 3. 設定項目

`[SOURCE X PIXELS]`, `[SOURCE Y PIXELS]`, `[DESTINATION X PIXELS]`,
`[DESTINATION Y PIXELS]`, `[ANGLE]`（0/90/180/270）、
`[INTERVAL]`（1以上、ms）を必須とする。空行と`#`以降は無視する。
未知項目、重複項目、非10進値、アスペクト比不一致はエラーとする。
各行は `[パラメータ名] : パラメータ値` の形式とする。

## 4. 構成

- `pixcopyproc.h`: 設定型、設定検証、1フレームコピーAPI。
- `pixcopyproc.c`: 設定解析、mmap、周期実行、シグナル処理、API実装。
- `Makefile`: Vitis/PetaLinuxの標準GCC互換オプションによるビルド。
- `pixcopyproc_test.c`: 回転と不正アスペクト比のホストテスト。

## 5. エラー処理

設定、サイズ計算、open、fstat、ftruncate、mmap、シグナル登録、
nanosleep、munmap、closeの各段階で失敗を検出する。終了時には確保した
マッピングとファイルディスクリプターを解放する。

## 6. 実行例

```sh
make
./PixCopyProc --source /path/to/vfb --destination /path/to/output
```

設定ファイルは `/usr/bin/PixCopyProc.ini` に配置する。
