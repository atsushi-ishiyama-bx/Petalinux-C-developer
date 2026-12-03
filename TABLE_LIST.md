# PixCopyProc テーブル一覧

PixCopyProcはデータベースを使用しないため、本書では構造体、定数、
グローバル変数および初期設定項目をテーブルとして整理する。

## 1. 構造体一覧

| No. | 型名 | 定義ファイル | 用途 |
|---:|---|---|---|
| 1 | `pixcopy_config_t` | `pixcopyproc.h` | コピー元・コピー先の画像寸法、回転角度およびコピー周期を保持する。 |

### `pixcopy_config_t`

| メンバー名 | 型 | 単位 | 内容 | 制約 |
|---|---|---|---|---|
| `source_width` | `uint32_t` | pixel | コピー元画像のX方向ピクセル数 | 1以上 |
| `source_height` | `uint32_t` | pixel | コピー元画像のY方向ピクセル数 | 1以上 |
| `destination_width` | `uint32_t` | pixel | コピー先画像のX方向ピクセル数 | 1以上 |
| `destination_height` | `uint32_t` | pixel | コピー先画像のY方向ピクセル数 | 1以上 |
| `rotation_degrees` | `uint32_t` | degree | コピー時の右回り回転角度 | 0、90、180、270 |
| `interval_ms` | `uint32_t` | ms | フレームコピーの実行間隔 | 1以上 |

## 2. 定数一覧

| No. | 定数名 | 値 | 用途 |
|---:|---|---|---|
| 1 | `PIXEL_BYTES` | `4U` | 32bit RGB画像の1画素当たりのバイト数 |
| 2 | `CONFIG_PATH` | `/usr/bin/PixCopyProc.ini` | 初期設定ファイルの固定パス |
| 3 | `PHYSICAL_MEMORY_PATH` | `/dev/mem` | コピー先物理メモリーをマッピングするデバイス |

## 3. グローバル変数一覧

| No. | 変数名 | 型 | 初期値 | 用途 |
|---:|---|---|---|---|
| 1 | `stop_requested` | `volatile sig_atomic_t` | `0` | シグナルハンドラーからメイン処理へ終了要求を通知する。 |

## 4. 初期設定パラメータ一覧

| No. | パラメータ名 | 格納先メンバー | 単位 | 設定内容 |
|---:|---|---|---|---|
| 1 | `SOURCE X PIXELS` | `source_width` | pixel | コピー元画像の横幅 |
| 2 | `SOURCE Y PIXELS` | `source_height` | pixel | コピー元画像の高さ |
| 3 | `DESTINATION X PIXELS` | `destination_width` | pixel | コピー先画像の横幅 |
| 4 | `DESTINATION Y PIXELS` | `destination_height` | pixel | コピー先画像の高さ |
| 5 | `ANGLE` | `rotation_degrees` | degree | 右回りの回転角度 |
| 6 | `INTERVAL` | `interval_ms` | ms | フレームコピーの実行間隔 |

設定ファイルでは、各項目を次の形式で1行に1項目ずつ記述する。

```text
[パラメータ名] : 10進数値
```
