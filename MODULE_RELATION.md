# PixCopyProc モジュール関連図

`pixcopyproc.c`内の関数呼び出し関係を示す。実線は関数呼び出し、
破線はシグナルハンドラーの登録を表す。

```mermaid
%%{init: {"theme": "base", "themeVariables": {
  "textColor": "#172033",
  "lineColor": "#5d6d82",
  "clusterBkg": "#fbfcfe",
  "clusterBorder": "#9aa9bd"
}}}%%
flowchart TD
    subgraph APP["pixcopyproc.c"]
        direction TB
        MAIN["main"]
        USAGE["usage"]
        LOAD["load_config"]
        MULTIPLY["multiply_size"]
        COPY["pixcopy_copy_frame"]
        TRIM["trim"]
        PARSE["parse_decimal"]
        PARSE_ADDRESS["parse_hex_address"]
        VALIDATE["pixcopy_validate_config"]
        ERROR["set_error"]
        ASPECT["aspect_matches"]
        SIGNAL_HANDLER["handle_signal"]

        MAIN --> USAGE
        MAIN --> LOAD
        MAIN --> MULTIPLY
        MAIN --> COPY
        MAIN --> PARSE_ADDRESS
        MAIN -. "登録" .-> SIGNAL_HANDLER

        LOAD --> TRIM
        LOAD --> PARSE
        LOAD --> VALIDATE
        LOAD --> ERROR

        COPY --> VALIDATE
        COPY --> MULTIPLY
        COPY --> ERROR

        VALIDATE --> ASPECT
        VALIDATE --> ERROR
    end

    classDef entry fill:#fff2d9,color:#172033,stroke:#b47516,stroke-width:2px;
    classDef public fill:#e7f8ee,color:#172033,stroke:#278553,stroke-width:2px;
    classDef internal fill:#e9f2ff,color:#172033,stroke:#2f6fbb,stroke-width:2px;

    class MAIN entry;
    class COPY,VALIDATE public;
    class USAGE,LOAD,MULTIPLY,TRIM,PARSE,PARSE_ADDRESS,ERROR,ASPECT,SIGNAL_HANDLER internal;
```

## 凡例

| 表示 | 意味 |
|---|---|
| 黄 | エントリーポイント |
| 緑 | `pixcopyproc.h`で宣言された外部公開モジュール |
| 青 | `pixcopyproc.c`内でのみ使用する内部モジュール |
