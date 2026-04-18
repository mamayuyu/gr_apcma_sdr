#!/usr/bin/env python3
# -*- coding: utf-8 -*-

# このファイルについて: examples/noise.py
# 何をするプログラムか:
# ノイズ信号生成のサンプルスクリプト。信号処理や実験で使用するノイズを生成します。
# 想定入出力（簡潔）: 生成した信号をファイルまたはフローグラフに渡します。
# 注意: ノイズのパラメータを適切に設定してください。

# - 何をするプログラムか:
#   ノイズ信号の生成や処理のサンプルを提供します（テスト/デモ目的）。
# - 同ディレクトリ内の類似ファイルとの差分（簡潔）:
#   - sineWave.py: 正弦波信号の生成サンプル。
#   - apcma_rx.py/apcma_tx.py: 実際の受信/送信フローを示すデモ。
# - 実行上の注意:
#   単体で使用する場合は依存関係を確認し、ハードウェア接続が必要な場合は設定を確認してください。

#
# SPDX-License-Identifier: GPL-3.0
#
# GNU Radio Python Flow Graph
# Title: Not titled yet
# GNU Radio version: 3.10.3.0

# NOTE: Auto-added header — short description and sibling-file summary.
# What this program does: example script demonstrating noise generation/handling.
# Sibling files in the same directory (examples/):
# - apcma_rx.py, apcma_tx.py, apcma_tx_lf.py, apcma_rx_lf.py, operation_check.py,
#   apcma_rx_params_from_json.py, default.py, sineWave.py, test.py
# Differences: focuses on noise example; other files focus on transmit/receive demos.

from gnuradio import analog
from gnuradio import gr
from gnuradio.filter import firdes
from gnuradio.fft import window
import sys
import signal
from argparse import ArgumentParser
from gnuradio.eng_arg import eng_float, intx
from gnuradio import eng_notation
from gnuradio import uhd
import time




class noise(gr.top_block):

    def __init__(self):
        gr.top_block.__init__(self, "Not titled yet", catch_exceptions=True)

        ##################################################
        # Variables
        ##################################################
        self.samp_rate = samp_rate = 1000000
        self.center_freq = center_freq = 923e6
        self.band_width = band_width = 100e3

        ##################################################
        # Blocks
        ##################################################
        self.uhd_usrp_sink_0 = uhd.usrp_sink(
            ",".join(("serial=329973E", '')),
            uhd.stream_args(
                cpu_format="fc32",
                args='',
                channels=list(range(0,1)),
            ),
            "",
        )
        self.uhd_usrp_sink_0.set_samp_rate(samp_rate)
        self.uhd_usrp_sink_0.set_time_now(uhd.time_spec(time.time()), uhd.ALL_MBOARDS)

        self.uhd_usrp_sink_0.set_center_freq(0, 0)
        self.uhd_usrp_sink_0.set_antenna("TX/RX", 0)
        self.uhd_usrp_sink_0.set_gain(30, 0)
        self.analog_noise_source_x_0 = analog.noise_source_c(analog.GR_GAUSSIAN, 1, 0)


        ##################################################
        # Connections
        ##################################################
        self.connect((self.analog_noise_source_x_0, 0), (self.uhd_usrp_sink_0, 0))


    def get_samp_rate(self):
        return self.samp_rate

    def set_samp_rate(self, samp_rate):
        self.samp_rate = samp_rate
        self.uhd_usrp_sink_0.set_samp_rate(self.samp_rate)

    def get_center_freq(self):
        return self.center_freq

    def set_center_freq(self, center_freq):
        self.center_freq = center_freq

    def get_band_width(self):
        return self.band_width

    def set_band_width(self, band_width):
        self.band_width = band_width




def main(top_block_cls=noise, options=None):
    tb = top_block_cls()

    def sig_handler(sig=None, frame=None):
        tb.stop()
        tb.wait()

        sys.exit(0)

    signal.signal(signal.SIGINT, sig_handler)
    signal.signal(signal.SIGTERM, sig_handler)

    tb.start()

    try:
        input('Press Enter to quit: ')
    except EOFError:
        pass
    tb.stop()
    tb.wait()


if __name__ == '__main__':
    main()
