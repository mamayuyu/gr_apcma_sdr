# このファイルについて: fft-256.py
# 何をするプログラムか:
# 256ポイント FFT に関連したユーティリティスクリプト。処理内容はファイル内参照。

# NOTE: Auto-added header — short description and sibling-file summary.
# What this program does: utility script related to FFT (256-point) processing.
# Sibling files in the same directory: (none with similar name)
# Differences: standalone utility; see file for details.

"""
以下のプログラムで細かい256ポイントの複素IQ信号ごとの格納されたファイルを読み込み、その中心の128ポイントに対して、
SFが7でBWが100kHzの線形ダウンチャープ信号をかけ合わせるでチャープ処理を行い、
さらに256ポイントに対してFFT処理をしてた周波数スペクトルの

"""