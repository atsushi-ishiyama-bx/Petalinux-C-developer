# PixCopyProc モジュール一覧

対象ファイル: `pixcopyproc.c`

| No. | モジュール名 | 公開範囲 | 戻り値 | 概要 |
|---:|---|---|---|---|
| 1 | `set_error` | ファイル内 | `void` | 可変長引数でエラーメッセージを生成し、指定バッファへ格納する。使用ライブラリ: `va_start`、`vsnprintf`、`va_end`。 |
| 2 | `multiply_size` | ファイル内 | `bool` | `size_t`型の乗算を行い、オーバーフローを検出する。OS／標準ライブラリAPIは使用しない。 |
| 3 | `aspect_matches` | ファイル内 | `bool` | 回転角度を考慮し、コピー元とコピー先のアスペクト比が一致するか判定する。OS／標準ライブラリAPIは使用しない。 |
| 4 | `pixcopy_validate_config` | 外部公開 | `int` | 画像寸法、回転角度、コピー周期、アスペクト比を検証する。正常時は`0`、異常時は`-1`を返す。OS／標準ライブラリAPIは直接使用しない。 |
| 5 | `pixcopy_copy_frame` | 外部公開 | `int` | 32bit RGB画像を`uint32_t`単位で直接代入し、最近傍方式で拡大・縮小して指定角度で右回転する。正常時は`0`、異常時は`-1`を返す。OS／標準ライブラリAPIは直接使用しない。 |
| 6 | `handle_signal` | ファイル内 | `void` | `SIGINT`または`SIGTERM`受信時に終了要求フラグを設定する。OS／標準ライブラリAPIは直接使用しない。 |
| 7 | `trim` | ファイル内 | `char *` | 文字列の先頭と末尾にある空白文字を除去する。使用ライブラリ: `strlen`。 |
| 8 | `parse_decimal` | ファイル内 | `int` | 10進数文字列を`uint32_t`へ変換し、不正文字とオーバーフローを検出する。OS／標準ライブラリAPIは使用しない。 |
| 9 | `parse_hex_address` | ファイル内 | `int` | `0x`から始まる16進数文字列を64bit物理アドレスへ変換し、不正文字とオーバーフローを検出する。OS／標準ライブラリAPIは使用しない。 |
| 10 | `load_config` | ファイル内 | `int` | 初期設定ファイルを解析し、設定値の重複・不足・形式および内容を検証する。使用ライブラリ: `memset`、`fopen`、`fgets`、`strchr`、`feof`、`strlen`、`strcmp`、`ferror`、`fclose`、`strerror`。 |
| 11 | `usage` | ファイル内 | `void` | コマンドラインの使用方法を標準エラー出力へ表示する。使用ライブラリ: `fprintf`。 |
| 12 | `main` | エントリーポイント | `int` | 引数解析、設定読込み、`/dev/mem`による物理メモリーマッピング、周期コピー、終了処理を制御する。使用API: `strcmp`、`fprintf`、`strerror`、`sysconf`、`open`、`fstat`、`mmap`、`signal`、`nanosleep`、`munmap`、`close`。 |

## 公開モジュールの入出力

| モジュール名 | 主な入力 | 主な出力 |
|---|---|---|
| `pixcopy_validate_config` | `pixcopy_config_t`型の設定値 | 検証結果、エラーメッセージ |
| `pixcopy_copy_frame` | 設定値、コピー元領域、コピー先領域、各領域サイズ | 変換後の映像データ、処理結果、エラーメッセージ |
