# 要件・設計・実装・テスト対応表

| 要件 | 設計 | 実装 | テスト |
|---|---|---|---|
| FR-01, FR-02 | Linux単独実行、PixCopyProc | `pixcopyproc.c`, `Makefile` | ビルド |
| FR-03 | コピー元をmmapし、`/dev/mem`で指定物理アドレスへ4バイト画素をコピー | `main`, `pixcopy_copy_frame` | `test_rotation_90`、実機動作確認 |
| FR-04 | 必須6設定値 | `load_config` | ビルド、実機設定 |
| FR-05 | 回転後寸法で比率検証 | `aspect_matches` | `test_invalid_aspect_ratio` |
| FR-06 | 0/90/180/270度 | `pixcopy_copy_frame` | `test_rotation_90` |
| FR-07 | 左上原点の座標変換 | 回転式の`source_x/source_y` | `test_rotation_90` |
| FR-08, FR-10 | `INTERVAL`をmsとして周期処理 | `nanosleep`, signal handler | 実機動作確認 |
| FR-09 | `/usr/bin/PixCopyProc.ini`の`[NAME] : decimal`解析 | `CONFIG_PATH`, `load_config`, `parse_decimal` | 実機設定、エラー経路 |

## 検証コマンド

```sh
make clean
make
make test
```
