#!/usr/bin/env python3
# -*- coding: utf-8 -*-

#
# SPDX-License-Identifier: GPL-3.0
#
# GNU Radio Python Flow Graph
# Title: Transmitter of APCMA (low-frequency)
# Author: Atsushi Nakamura
# GNU Radio version: 3.10.3.0

# このファイルについて: examples/apcma_tx_lf.py
# 何をするプログラムか:
# 低周波帯域向けの送信サンプルスクリプト。
# 注意: 送信は法令に従って行ってください。

from gnuradio import apcma_sdr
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


class apcma_tx_lf(gr.top_block):
    def __init__(self):
        gr.top_block.__init__(self, "Transmitter of APCMA", catch_exceptions=True)

        ##################################################
        # Variables
        ##################################################
        self.samp_rate = samp_rate = 200e3
        # self.samp_rate = samp_rate = 200e3
        self.band_width = band_width = 10e3
        self.center_freq = center_freq = 100e3
        self.sf = sf = 7
        self.subslot_width = subslot_width = 128
        self.number_of_bits = number_of_bits = 4
        self.code_definition = code_definition = 4

        ##################################################
        # Blocks
        ##################################################

        self.uhd_usrp_sink_0 = uhd.usrp_sink(
            ",".join(("addr=192.168.10.2", "")),
            uhd.stream_args(
                cpu_format="fc32",
                args="",
                channels=list(range(0, 1)),
            ),
            "",
        )
        self.uhd_usrp_sink_0.set_samp_rate(samp_rate)
        self.uhd_usrp_sink_0.set_time_now(uhd.time_spec(time.time()), uhd.ALL_MBOARDS)

        self.uhd_usrp_sink_0.set_center_freq(center_freq, 0)
        self.uhd_usrp_sink_0.set_antenna("TX/RX", 0)
        self.uhd_usrp_sink_0.set_bandwidth(band_width, 0)
        self.uhd_usrp_sink_0.set_gain(80, 0)
        self.apcma_sdr_apcma_tx_0 = apcma_sdr.apcma_tx(
            sf,
            int(samp_rate),
            (int(samp_rate / band_width)),
            code_definition,
            number_of_bits,
            subslot_width,
            1,  # start value
            15,  # end value
            100,  # number of transmission
            500,  # aleep time
            False,  # sleep time のランダム化 T or F
        )

        ##################################################
        # Connections
        ##################################################
        self.connect((self.apcma_sdr_apcma_tx_0, 0), (self.uhd_usrp_sink_0, 0))

    def get_subslot_width(self):
        return self.subslot_width

    def set_subslot_width(self, subslot_width):
        self.subslot_width = subslot_width

    def get_sf(self):
        return self.sf

    def set_sf(self, sf):
        self.sf = sf

    def get_samp_rate(self):
        return self.samp_rate

    def set_samp_rate(self, samp_rate):
        self.samp_rate = samp_rate
        self.uhd_usrp_sink_0.set_samp_rate(self.samp_rate)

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
        self.uhd_usrp_sink_0.set_center_freq(self.center_freq, 0)

    def get_band_width(self):
        return self.band_width

    def set_band_width(self, band_width):
        self.band_width = band_width
        self.uhd_usrp_sink_0.set_bandwidth(self.band_width, 0)


def main(top_block_cls=apcma_tx_lf, options=None):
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
