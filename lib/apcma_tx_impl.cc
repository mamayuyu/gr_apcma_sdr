/* -*- c++ -*- */
/*
 * Copyright 2023 gr-apcma_sdr author.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "apcma_tx_impl.h"


namespace gr {
namespace apcma_sdr {

using input_type  = float;
using output_type = gr_complex;
apcma_tx::sptr
    apcma_tx::make( uint8_t sf, uint32_t samp_rate, uint32_t band_width, uint8_t code_def, uint32_t N_bits, uint32_t subslot_width, uint32_t start_var, uint32_t end_var, uint32_t number_of_transmission, uint32_t frame_period ) {
    return gnuradio::make_block_sptr<apcma_tx_impl>(
        sf, samp_rate, band_width, code_def, N_bits, subslot_width, start_var, end_var, number_of_transmission, frame_period );
}


/*
     * The private constructor
     */
apcma_tx_impl::apcma_tx_impl( uint8_t sf, uint32_t samp_rate, uint32_t band_width, uint8_t code_def, uint32_t N_bits, uint32_t subslot_width, uint32_t start_var, uint32_t end_var, uint32_t number_of_transmission, uint32_t frame_period ):
    gr::block( "apcma_tx",
               gr::io_signature::make( 0, 0, sizeof( input_type ) ),
               gr::io_signature::make( 1, 1, sizeof( output_type ) ) ) {
    m_sf         = sf;
    m_samp_rate  = samp_rate;
    m_band_width = band_width;
    m_os_factor  = samp_rate / band_width;

    m_code_def      = code_def;
    m_N_bits        = N_bits;
    m_subslot_width = subslot_width;

    m_number_of_bins      = ( 1u << m_sf );
    m_samples_per_pulse   = m_number_of_bins * m_os_factor;
    m_samples_per_subslot = m_subslot_width * m_os_factor;
    m_upchirp.resize( m_samples_per_pulse );
    build_upchirp( &m_upchirp[0], 0, sf, m_os_factor );

    m_start_var = start_var;
    m_end_var   = end_var;
    m_list_send_data.resize( m_end_var - m_start_var + 1 );
    for ( int i = 0; i < ( m_end_var - m_start_var + 1 ); i++ ) {
        m_list_send_data[i] = m_start_var + i;
    }
    m_number_of_transmission = number_of_transmission;

    transmission_state = ON_SLEEPING;
    m_avg_interval     = frame_period;
    m_message_cnt      = 0;
    m_send_index       = 0;

    make_codeword_table( false );
}

/*
     * Our virtual destructor.
     */
apcma_tx_impl::~apcma_tx_impl() {
}

void
    apcma_tx_impl::forecast( int noutput_items, gr_vector_int &ninput_items_required ) {
    ninput_items_required[0] = 0;
}


// void
//     apcma_tx_impl::set_min_noutput_items( int min_noutput_items ) {
//     m_min_noutput_items = min_noutput_items;
// }

void
    apcma_tx_impl::make_codeword_table( bool do_print ) {
    // APCMA パラメータの設定
    switch ( m_code_def ) {
        case 0:    // Andi-4pulse
            m_length_c = ( 1u << ( m_N_bits ) ) * 2 + 5;
            m_N_pulses = 4;    // パルスの数を定義
            break;
        case 1:    // PaDi-4pulse(1)
            m_length_c = ( 1u << ( m_N_bits ) ) * 2 + 5;
            m_N_pulses = 4;    // パルスの数を定義
            break;
        case 2:    // PaDi-4pulse(2)
            m_length_c = ( 1u << ( m_N_bits ) ) * 2 + 5;
            m_N_pulses = 4;    // パルスの数を定義
            break;
        case 3:    // PaDi-4pulse(3)
            m_length_c = ( 1u << ( m_N_bits ) ) * 2 + 6;
            m_N_pulses = 4;    // パルスの数を定義
            break;
        case 4:    // Andi-5pulse
            m_length_c = ( 1u << ( m_N_bits ) ) * 3 + 5;
            m_N_pulses = 5;    // パルスの数を定義
            break;
        case 5:    // PaDi-5pulse
            m_length_c = ( 1u << ( m_N_bits ) ) * 3 + 6;
            m_N_pulses = 5;    // パルスの数を定義
            break;
        default:
            std::cerr << "Error occured. Code definition doesn't match any of them."
                      << std::endl;
            break;
    }

    /*
    この式の意味 :   第1項 -> 最終パルス以外のguard slotを含めた部分
                    第2項 -> guard slot以外のパルス間隔
                    第3項 -> 最終パルス
    */
    m_pulse_train_length = m_number_of_bins / m_subslot_width * ( 2 * ( m_N_pulses - 1 ) ) + ( m_length_c - ( m_N_pulses * 2 - 1 ) ) + 1;
    m_slot_cnt           = m_pulse_train_length;

    auto v_mid_pulse = get_mid_pulse_vec( m_code_def, m_N_bits );
    codeword_table.resize( 1u << m_N_bits );
    for ( int i = 0; i < ( 1u << m_N_bits ); i++ ) {
        codeword_table[i].resize( m_pulse_train_length, false );
    }
    for ( int i = 0; i < ( 1u << m_N_bits ); i++ ) {
        switch ( m_code_def ) {
            case 0:
                // 最初のパルス
                // 1stパルス&guard slot(=m_samples_per_symbol / m_subslot_width * 2) + send data(=i)
                // 最後のパルスのインデックス(=m_pulse_train_length - 1) - (1stパルス&guard slot(=m_samples_per_symbol / m_subslot_width * 2) + send data(=i))
                // 最後のパルス(=m_pulse_train_length - 1)
                codeword_table[i][0]                                                                         = true;
                codeword_table[i][m_number_of_bins / m_subslot_width * 2 + i]                                = true;
                codeword_table[i][m_pulse_train_length - 1 - ( m_number_of_bins / m_subslot_width * 2 + i )] = true;
                codeword_table[i][m_pulse_train_length - 1]                                                  = true;
                break;
            case 4:
                // 最初のパルス
                // 1stパルス&guard slot(=m_samples_per_symbol / m_subslot_width * 2) + send data(=i)
                // 最後のパルスのインデックス(=m_pulse_train_length - 1) - (1stパルス&guard slot(=m_samples_per_symbol / m_subslot_width * 2) + send data(=i))
                // 最後のパルス(=m_pulse_train_length - 1)
                codeword_table[i][0]                                                                     = true;
                codeword_table[i][m_number_of_bins / m_subslot_width * 2 + i]                            = true;
                codeword_table[i][m_number_of_bins / m_subslot_width * 4 + i + v_mid_pulse[i] - 1]       = true;
                codeword_table[i][m_pulse_train_length - 1 - m_number_of_bins / m_subslot_width * 2 - i] = true;
                codeword_table[i][m_pulse_train_length - 1]                                              = true;
                break;
        }
        if ( do_print )
            std::cout << i << " : " << codeword_table[i] << std::endl;
    }
}

void
    apcma_tx_impl::init_transmission() {
    m_message_cnt++;
    if ( m_message_cnt > m_number_of_transmission ) {
        printf( "Finished sending!\n" );
        std::exit( 1 );
    }
    //////////////送信データを決めるブロック/////////////////////////////////////
    m_send_data = m_list_send_data[m_send_index];
    if ( m_send_data < m_start_var || m_end_var < m_send_data ) {
        std::cerr << RED << "Send data is out of range.";
        std::cerr << RED << "(" << __FILE__ << ":" << __LINE__ << ")" << std::endl;
        std::exit( 1 );
    }
    printf( "Frame_cnt: %d,\tSend data: %d\n", m_message_cnt, m_send_data );
    m_send_index = ( m_send_index + 1 ) % ( m_list_send_data.size() );
    ///////////////////////////////////////////////////////////////////////////


    m_send_train = codeword_table[m_send_data];
    m_send_samples.resize( ( m_send_train.size() + ( m_number_of_bins / m_subslot_width - 1 ) ) * m_samples_per_subslot, gr_complex( 0.0, 0.0 ) );
    for ( int i = 0; i < m_send_train.size(); i++ ) {
        if ( m_send_train[i] ) {
            std::memcpy( &m_send_samples[0] + i * m_samples_per_subslot,
                         &m_upchirp[0],
                         m_samples_per_pulse * sizeof( gr_complex ) );
        }
    }

    m_interval_samples = int( m_avg_interval / 1000 * m_samp_rate );    // TODO: WaitのRandom化
    m_samples_cnt      = 0;
    transmission_state = ON_SLEEPING;
}

int
    apcma_tx_impl::general_work( int                        noutput_items,
                                 gr_vector_int             &ninput_items,
                                 gr_vector_const_void_star &input_items,
                                 gr_vector_void_star       &output_items ) {
    auto out = static_cast<output_type *>( output_items[0] );

    uint32_t output_offset = 0;
    if ( transmission_state == FINISHED_SENDING ) {
        init_transmission();
    }
    switch ( transmission_state ) {
        case ON_SLEEPING:    // 符号間休止を定義するcase
            if ( noutput_items < m_interval_samples ) {
                std::fill( out + output_offset, out + output_offset + noutput_items, gr_complex( 0.0, 0.0 ) );
                output_offset += noutput_items;
                m_interval_samples -= noutput_items;
            } else {
                std::fill( out + output_offset, out + output_offset + m_interval_samples, gr_complex( 0.0, 0.0 ) );
                output_offset += m_interval_samples;
                m_interval_samples -= m_interval_samples;
                transmission_state = ON_SENDING;
            }
            break;
        case ON_SENDING:
            // while ( true ) {
            //     printf( "loop, %d, %d\n", m_samples_per_pulse, noutput_items );
            //     if ( m_send_train[m_slot_cnt] ) {
            //         if ( m_samples_per_pulse - m_samples_cnt <= noutput_items - output_offset ) {
            //             memcpy( &out[output_offset], &m_upchirp[m_samples_cnt], ( m_samples_per_pulse - m_samples_cnt ) * sizeof( gr_complex ) );
            //             output_offset += m_samples_per_pulse;
            //             m_slot_cnt += m_samples_per_pulse / m_samples_per_subslot;
            //         } else {
            //             break;
            //         }
            //     } else {
            //         if ( m_samples_per_subslot <= noutput_items - output_offset ) {
            //             std::fill( out + output_offset, out + output_offset + m_samples_per_subslot, gr_complex( 0.0, 0.0 ) );
            //             output_offset += m_samples_per_subslot;
            //             m_slot_cnt++;
            //         } else {
            //             break;
            //         }
            //     }
            // }

            if ( noutput_items < m_send_samples.size() - m_samples_cnt ) {
                memcpy( &out[0], &m_send_samples[m_samples_cnt], noutput_items * sizeof( gr_complex ) );
                output_offset += noutput_items;
                m_samples_cnt += noutput_items;
            } else {
                memcpy( &out[0], &m_send_samples[m_samples_cnt], ( m_send_samples.size() - m_samples_cnt ) * sizeof( gr_complex ) );
                output_offset += m_send_samples.size() - m_samples_cnt;
                transmission_state = FINISHED_SENDING;
            }
            break;
    }
    return output_offset;
}

} /* namespace apcma_sdr */
} /* namespace gr */
