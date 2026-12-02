#!/bin/bash

# 実行するプログラムのパス
PROGRAM="./release/bin/omegaSom"

# ログを保存するフォルダを作成（エラーが出ないように -p をつける）
mkdir -p logs

echo "=== 実験開始 ==="

for config_file in configs/*.json; do

    # ファイル名だけを抽出（例: configs/patternA.json -> patternA）
    base_name=$(basename "$config_file" .json)
    log_file="logs/result_${base_name}.txt"

    echo "----------------------------------------"
    echo "実行中: $config_file"
    echo "ログ出力先: $log_file"
    
    # プログラムを実行し、出力をターミナルではなくテキストファイルに保存する
    $PROGRAM "$config_file" > "$log_file"

done

echo "----------------------------------------"
echo "=== 実験終了 ==="