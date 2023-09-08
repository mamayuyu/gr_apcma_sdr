/* -*- c++ -*- */
/*
 * Copyright 2023 gr-apcma_sdr author.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_APCMA_SDR_APCMA_TX_IMPL_H
#define INCLUDED_APCMA_SDR_APCMA_TX_IMPL_H

#include "mid_pulse_list.h"
#include "utilities.h"

#include <boost/dynamic_bitset.hpp>
#include <fstream>
#include <gnuradio/apcma_sdr/apcma_tx.h>
#include <gnuradio/block.h>
#include <gnuradio/io_signature.h>
#include <inttypes.h>
#include <iostream>
#include <random>
#include <sstream>

#define RED              "\033[31m" /* Red */
#define ON_SLEEPING      0
#define ON_SENDING       1
#define FINISHED_SENDING 2
namespace gr {
namespace apcma_sdr {
template <typename _Ty>
std::ostream &
    operator<<( std::ostream &ostr, const std::vector<_Ty> &v ) {
    if ( v.empty() ) {
        ostr << "{ }";
        return ostr;
    }
    ostr << "{" << v.front();
    for ( auto itr = ++v.begin(); itr != v.end(); itr++ ) {
        ostr << ", " << *itr;
    }
    ostr << "}";
    return ostr;
}
class apcma_tx_impl: public apcma_tx {
  private:
    uint8_t  m_sf;                   ///< Transmission spreading factor
    uint32_t m_samp_rate;            ///< Transmission sampling rate
    uint32_t m_band_width;           ///< Transmission bandwidth
    int      m_os_factor;            ///< oversampling factor based on sampling rate and bandwidth

    uint32_t m_number_of_bins;       ///< number of bin per one chirp signal
    uint32_t m_samples_per_pulse;    ///< samples per pulse
    uint32_t m_samples_per_subslot;

    uint8_t               m_code_def;
    uint32_t              m_subslot_width;
    uint32_t              m_N_bits;
    uint32_t              m_N_pulses;
    uint32_t              m_length_c;
    std::vector<uint32_t> m_l_pulse_interval;
    std::vector<uint32_t> m_l_mid_pulse;
    uint32_t              message_length;

    uint32_t              m_start_var;
    uint32_t              m_end_var;
    std::vector<uint32_t> m_list_send_data;
    uint32_t              m_send_data;
    uint32_t              m_send_index;
    uint64_t              m_number_of_transmission;

    uint32_t           m_avg_interval;
    uint32_t           m_interval_samples;
    std::mt19937       mt;                                        // メルセンヌ・ツイスタの32ビット版
    std::random_device rnd;                                       // 非決定的な乱数生成器

    std::vector<gr_complex> m_upchirp;                            ///< reference upchirp

    uint32_t                             m_pulse_train_length;    ///< Pulse train length for high-throughput APCMA
    std::vector<boost::dynamic_bitset<>> codeword_table;          ///< Codeword table
    boost::dynamic_bitset<>              m_send_train;
    std::vector<gr_complex>              m_send_samples;

    uint64_t m_samples_cnt;
    uint64_t m_slot_cnt;
    uint64_t m_message_cnt;
    int      transmission_state;


    void init_transmission();
    void make_codeword_table( bool do_print );
    void set_min_noutput_items( int m );


  public:
    apcma_tx_impl( uint8_t sf, uint32_t samp_rate, uint32_t band_width, uint8_t code_def, uint32_t N_bits, uint32_t subslot_width, uint32_t start_var, uint32_t end_var, uint32_t number_of_transmission, uint32_t frame_period );
    ~apcma_tx_impl();

    // Where all the action really happens
    void forecast( int noutput_items, gr_vector_int &ninput_items_required );

    int general_work( int                        noutput_items,
                      gr_vector_int             &ninput_items,
                      gr_vector_const_void_star &input_items,
                      gr_vector_void_star       &output_items );
};

}    // namespace apcma_sdr
}    // namespace gr

#endif /* INCLUDED_APCMA_SDR_APCMA_TX_IMPL_H */
