#!/usr/bin/env python3
# -*- coding: utf-8 -*-

# このファイルについて: examples/operation_check.py
# 何をするプログラムか:
# フローグラフや環境の動作確認用サンプルスクリプト（examples）。
# 注意: ハードウェア依存の設定が含まれる可能性があります。

#
# SPDX-License-Identifier: GPL-3.0
#
# GNU Radio Python Flow Graph
# Title: Operation check
# Author: Atsushi Nakamura
# GNU Radio version: 3.10.3.0

# NOTE: Auto-added header — short description and sibling-file summary.
# What this program does: example script for operation checks and demos.
# Sibling files in the same directory (examples/):
# - apcma_rx.py, apcma_tx.py, apcma_tx_lf.py, apcma_rx_lf.py, apcma_rx_params_from_json.py,
#   default.py, noise.py, sineWave.py, test.py
# Differences: each example script demonstrates different usage/flows; check individual files to see concrete differences.

from gnuradio import apcma_sdr
from gnuradio import blocks
from gnuradio import filter
from gnuradio.filter import firdes
from gnuradio import gr
from gnuradio.fft import window
import sys
import signal
from argparse import ArgumentParser
from gnuradio.eng_arg import eng_float, intx
from gnuradio import eng_notation


class operation_check(gr.top_block):
    def __init__(self):
        gr.top_block.__init__(self, "Operation check", catch_exceptions=True)

        ##################################################
        # Variables
        ##################################################
        self.samp_rate = samp_rate = 1e6
        self.band_width = band_width = 250e3
        self.transition_bw = transition_bw = 2000
        self.threshold = threshold = 10
        self.subslot_width = subslot_width = 128
        self.sliding_width = sliding_width = 128
        self.sf = sf = 7
        self.os_factor = os_factor = int(samp_rate / band_width)
        self.number_of_bits = number_of_bits = 8
        self.code_definition = code_definition = 4
        self.center_freq = center_freq = 920e6

        ##################################################
        # Blocks
        ##################################################
        self.freq_xlating_fir_filter_xxx_0 = filter.freq_xlating_fir_filter_ccc(
            os_factor,
            firdes.complex_band_pass(
                1,
                samp_rate,
                -samp_rate / (2 * os_factor),
                samp_rate / (2 * os_factor),
                transition_bw,
            ),
            0,
            samp_rate,
        )
        self.blocks_throttle_0 = blocks.throttle(
            gr.sizeof_gr_complex * 1, samp_rate, True
        )
        self.apcma_sdr_apcma_tx_0 = apcma_sdr.apcma_tx(
            sf,
            int(samp_rate),
            os_factor,
            code_definition,
            number_of_bits,
            subslot_width,
            128,
            128,
            1000,
            5000,
            True,
        )
        self.apcma_sdr_apcma_rx_0 = apcma_sdr.apcma_rx(
            sf,
            code_definition,
            number_of_bits,
            subslot_width,
            sliding_width,
            threshold,
            3,
        )

        ##################################################
        # Connections
        ##################################################
        self.connect((self.apcma_sdr_apcma_tx_0, 0), (self.blocks_throttle_0, 0))
        self.connect(
            (self.blocks_throttle_0, 0), (self.freq_xlating_fir_filter_xxx_0, 0)
        )
        self.connect(
            (self.freq_xlating_fir_filter_xxx_0, 0), (self.apcma_sdr_apcma_rx_0, 0)
        )

    def get_samp_rate(self):
        return self.samp_rate

    def set_samp_rate(self, samp_rate):
        self.samp_rate = samp_rate
        self.set_os_factor(int(self.samp_rate / self.band_width))
        self.blocks_throttle_0.set_sample_rate(self.samp_rate)
        self.freq_xlating_fir_filter_xxx_0.set_taps(
            firdes.complex_band_pass(
                1,
                self.samp_rate,
                -self.samp_rate / (2 * self.os_factor),
                self.samp_rate / (2 * self.os_factor),
                self.transition_bw,
            )
        )

    def get_band_width(self):
        return self.band_width

    def set_band_width(self, band_width):
        self.band_width = band_width
        self.set_os_factor(int(self.samp_rate / self.band_width))

    def get_transition_bw(self):
        return self.transition_bw

    def set_transition_bw(self, transition_bw):
        self.transition_bw = transition_bw
        self.freq_xlating_fir_filter_xxx_0.set_taps(
            firdes.complex_band_pass(
                1,
                self.samp_rate,
                -self.samp_rate / (2 * self.os_factor),
                self.samp_rate / (2 * self.os_factor),
                self.transition_bw,
            )
        )

    def get_threshold(self):
        return self.threshold

    def set_threshold(self, threshold):
        self.threshold = threshold

    def get_subslot_width(self):
        return self.subslot_width

    def set_subslot_width(self, subslot_width):
        self.subslot_width = subslot_width

    def get_sliding_width(self):
        return self.sliding_width

    def set_sliding_width(self, sliding_width):
        self.sliding_width = sliding_width

    def get_sf(self):
        return self.sf

    def set_sf(self, sf):
        self.sf = sf

    def get_os_factor(self):
        return self.os_factor

    def set_os_factor(self, os_factor):
        self.os_factor = os_factor
        self.freq_xlating_fir_filter_xxx_0.set_taps(
            firdes.complex_band_pass(
                1,
                self.samp_rate,
                -self.samp_rate / (2 * self.os_factor),
                self.samp_rate / (2 * self.os_factor),
                self.transition_bw,
            )
        )

    def get_number_of_bits(self):
        return self.number_of_bits

    def set_number_of_bits(self, number_of_bits):
        self.number_of_bits = number_of_bits

    def get_code_definition(self):
        return self.code_definition

    def set_code_definition(self, code_definition):
        self.code_definition = code_definition

    def get_center_freq(self):
        return self.center_freq

    def set_center_freq(self, center_freq):
        self.center_freq = center_freq


def main(top_block_cls=operation_check, options=None):
    if gr.enable_realtime_scheduling() != gr.RT_OK:
        print("Error: failed to enable real-time scheduling.")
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
