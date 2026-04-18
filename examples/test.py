#!/usr/bin/env python3
# -*- coding: utf-8 -*-

# このファイルについて: examples/test.py
# 何をするプログラムか:
# テスト／デバッグ用の簡易スクリプト。動作確認に利用します。

# 想定入出力（簡潔）: 標準出力へのログや簡易ファイル出力。
# 注意: テスト目的のスクリプトであるため、本番環境での使用は注意してください。

# - 何をするプログラムか:
#   ライブラリや一部機能の動作を確認するための小さなテストコードです。
# - 同ディレクトリ内の類似ファイルとの差分（簡潔）:
#   - default.py: 標準的な例。
#   - apcma_rx.py/apcma_tx.py: 受信/送信のデモ。
# - 実行上の注意:
#   必要な依存（gnuradio など）が揃っていることを確認してから実行してください。

#
# SPDX-License-Identifier: GPL-3.0
#
# GNU Radio Python Flow Graph
# Title: Not titled yet
# Author: haselab
# GNU Radio version: 3.10.3.0

# NOTE: Auto-added header — short description and sibling-file summary.
# What this program does: small example/test script in examples/ to exercise functionality.
# Sibling files in the same directory (examples/):
# - apcma_rx.py, apcma_tx.py, apcma_tx_lf.py, apcma_rx_lf.py, apcma_rx_params_from_json.py,
#   default.py, noise.py, sineWave.py, operation_check.py
# Differences: intended as a concise test/demo; other examples implement more specific demos.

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


class test(gr.top_block):

    def __init__(self):
        gr.top_block.__init__(self, "Not titled yet", catch_exceptions=True)

        ##################################################
        # Variables
        ##################################################
        self.samp_rate = samp_rate = 1000000
        self.center_freq = center_freq = 10000
        self.band_width = band_width = 10000

        ##################################################
        # Blocks
        ##################################################
        self.uhd_usrp_sink_0_0 = uhd.usrp_sink(
            ",".join(("addr=192.168.10.2", "")),
            uhd.stream_args(
                cpu_format="fc32",
                args="",
                channels=list(range(0, 1)),
            ),
            "",
        )
        self.uhd_usrp_sink_0_0.set_samp_rate(samp_rate)
        self.uhd_usrp_sink_0_0.set_time_now(uhd.time_spec(time.time()), uhd.ALL_MBOARDS)

        self.uhd_usrp_sink_0_0.set_center_freq(center_freq, 0)
        self.uhd_usrp_sink_0_0.set_antenna("TX/RX", 0)
        self.uhd_usrp_sink_0_0.set_bandwidth(band_width, 0)
        self.uhd_usrp_sink_0_0.set_gain(50, 0)
        self.analog_sig_source_x_0 == analog.sig_source_c(
            samp_rate, analog.GR_SIN_WAVE, 10000, 1, 0, 0
        )
        sr1 = analog.sig_source_c(samp_rate, analog.GR_SIN_WAVE, 20000, 1, 0)
        self.analog_sig_source_x_0.append(sr1)

        # self.analog_sig_source_x_0 = analog.sig_source_c(
        #     samp_rate, analog.GR_SIN_WAVE, 10000, 1, 0, 0
        # )

        ##################################################
        # Connections
        ##################################################
        self.connect((self.analog_sig_source_x_0, 0), (self.uhd_usrp_sink_0_0, 0))

    def get_samp_rate(self):
        return self.samp_rate

    def set_samp_rate(self, samp_rate):
        self.samp_rate = samp_rate
        self.analog_sig_source_x_0.set_sampling_freq(self.samp_rate)
        self.uhd_usrp_sink_0_0.set_samp_rate(self.samp_rate)

    def get_center_freq(self):
        return self.center_freq

    def set_center_freq(self, center_freq):
        self.center_freq = center_freq
        self.uhd_usrp_sink_0_0.set_center_freq(self.center_freq, 0)

    def get_band_width(self):
        return self.band_width

    def set_band_width(self, band_width):
        self.band_width = band_width
        self.uhd_usrp_sink_0_0.set_bandwidth(self.band_width, 0)


def main(top_block_cls=test, options=None):
    tb = top_block_cls()

    def sig_handler(sig=None, frame=None):
        tb.stop()
        tb.wait()

        sys.exit(0)

    signal.signal(signal.SIGINT, sig_handler)
    signal.signal(signal.SIGTERM, sig_handler)

    tb.start()

    try:
        input("Press Enter to quit: ")
    except EOFError:
        pass
    tb.stop()
    tb.wait()


if __name__ == "__main__":
    main()
