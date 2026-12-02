import os
import re
import glob

# ==========================================
# 設定
# ==========================================
# 対象のディレクトリパス（実際のパスに書き換えてください）
target_dir = "/home/sakai/cppfile/som_csv/output_wsomIter1000_0620/route/"

# テストモード（Trueにすると実際にはリネームせず、どう変わるか画面に表示するだけになります）
# ※最初は True のままで実行し、意図通りか確認することを強く推奨します！
dry_run = False

# ==========================================
# 処理
# ==========================================
# 正規表現： (数字以外の文字) + (数字) + (.csv) に分解する
pattern = re.compile(r'^(\D*)(\d+)(\.csv)$')

# フォルダ内のすべてのCSVファイルを取得
files = glob.glob(os.path.join(target_dir, "*.csv"))
files.sort()

print(f"{len(files)}個のCSVファイルが見つかりました。")

rename_count = 0

for filepath in files:
    dir_name, file_name = os.path.split(filepath)
    
    # ファイル名がパターンに一致するかチェック
    match = pattern.match(file_name)
    
    if match:
        prefix = match.group(1)   # 数字の前の文字列 (例: "weather_" や空文字)
        number = match.group(2)   # 数字部分 (例: "1" や "10000")
        suffix = match.group(3)   # 拡張子 (例: ".csv")
        
        # 数字を6桁でゼロ埋め (例: 1 -> 000001, 123 -> 000123)
        padded_number = f"{int(number):06d}"
        new_file_name = f"{prefix}{padded_number}{suffix}"
        
        # 既に6桁になっている、あるいは変更の必要がないファイルはスキップ
        if file_name != new_file_name:
            new_filepath = os.path.join(dir_name, new_file_name)
            
            if dry_run:
                print(f"[テスト] {file_name} -> {new_file_name}")
            else:
                os.rename(filepath, new_filepath)
            
            rename_count += 1

if dry_run:
    print(f"\nテスト完了。対象となるファイルは {rename_count} 個です。")
    print("問題なければコード内の `dry_run = False` に変更して再実行してください。")
else:
    print(f"\n{rename_count} 個のファイルのリネームが完了しました！")