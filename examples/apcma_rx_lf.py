#!/usr/bin/env python3
# -*- coding: utf-8 -*-

#
# SPDX-License-Identifier: GPL-3.0
#
# GNU Radio Python Flow Graph
# Title: APCMA receiving program
# Author: Atsushi Nakamura
# GNU Radio version: 3.10.8.0

# このファイルについて: examples/apcma_rx_lf.py
# 何をするプログラムか:
# 低周波向けの受信サンプルスクリプト（apcma_rx の変種）。
# 想定入出力（簡潔）: ライブ受信データ、ログ出力等。
# 注意: ハードウェア設定に注意してください。

from gnuradio import apcma_sdr
from gnuradio import filter
from gnuradio.filter import firdes
from gnuradio import gr
from gnuradio.fft import window
import sys
import signal
from argparse import ArgumentParser
from gnuradio.eng_arg import eng_float, intx
from gnuradio import eng_notation
from gnuradio import uhd
import time


class apcma_rx_lf(gr.top_block):
    def __init__(self):
        gr.top_block.__init__(self, "APCMA receiving program", catch_exceptions=True)

        ##################################################
        # Variables
        ##################################################
        self.samp_rate = samp_rate = 200e3
        self.band_width = band_width = 10e3
        self.center_freq = center_freq = 100e3
        self.transition_bw = transition_bw = 2000
        self.threshold = threshold = 60
        self.sf = sf = 7
        self.subslot_width = subslot_width = 128
        self.sliding_width = sliding_width = int((1 << sf))
        self.os_factor = os_factor = int(samp_rate / band_width)
        self.number_of_bits = number_of_bits = 4
        self.code_definition = code_definition = 4

        ##################################################
        # Blocks
        ##################################################

        self.uhd_usrp_source_0 = uhd.usrp_source(
            ",".join(("addr=192.168.10.3", "")),
            uhd.stream_args(
                cpu_format="fc32",
                args="",
                channels=list(range(0, 1)),
            ),
        )
        self.uhd_usrp_source_0.set_samp_rate(samp_rate)
        # No synchronization enforced.

        self.uhd_usrp_source_0.set_center_freq(int(center_freq), 0)
        self.uhd_usrp_source_0.set_antenna("RX2", 0)
        self.uhd_usrp_source_0.set_bandwidth(int(band_width), 0)
        self.uhd_usrp_source_0.set_gain(80, 0)
        self.uhd_usrp_source_0.set_min_output_buffer((2 ** (sf + 2)))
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
        self.connect(
            (self.freq_xlating_fir_filter_xxx_0, 0), (self.apcma_sdr_apcma_rx_0, 0)
        )
        self.connect(
            (self.uhd_usrp_source_0, 0), (self.freq_xlating_fir_filter_xxx_0, 0)
        )

    def get_samp_rate(self):
        return self.samp_rate

    def set_samp_rate(self, samp_rate):
        self.samp_rate = samp_rate
        self.set_os_factor(int(self.samp_rate / self.band_width))
        self.freq_xlating_fir_filter_xxx_0.set_taps(
            firdes.complex_band_pass(
                1,
                self.samp_rate,
                -self.samp_rate / (2 * self.os_factor),
                self.samp_rate / (2 * self.os_factor),
                self.transition_bw,
            )
        )
        self.uhd_usrp_source_0.set_samp_rate(self.samp_rate)

    def get_band_width(self):
        return self.band_width

    def set_band_width(self, band_width):
        self.band_width = band_width
        self.set_os_factor(int(self.samp_rate / self.band_width))
        self.uhd_usrp_source_0.set_bandwidth(int(self.band_width), 0)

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
        self.uhd_usrp_source_0.set_center_freq(int(self.center_freq), 0)


def main(top_block_cls=apcma_rx_lf, options=None):
    tb = top_block_cls()

    def sig_handler(sig=None, frame=None):
        tb.stop()
        tb.wait()

        sys.exit(0)

    signal.signal(signal.SIGINT, sig_handler)
    signal.signal(signal.SIGTERM, sig_handler)

    tb.start()

    # try:
    #     input("Press Enter to quit: ")
    # except EOFError:
    #     pass
    # tb.stop()
    tb.wait()


if __name__ == "__main__":
    main()
