/* -*- c++ -*- */
/*
 * Copyright 2023 gr-apcma_sdr author.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "apcma_rx_impl.h"

#include <gnuradio/io_signature.h>

namespace gr {
namespace apcma_sdr {

using input_type  = gr_complex;
using output_type = float;
apcma_rx::sptr
apcma_rx::make(int sf, int code_def, int N_bits, int subslot_width, int sliding_width, float threshold, int extremum_weight) {
    return gnuradio::make_block_sptr<apcma_rx_impl>(sf, code_def, N_bits, subslot_width, sliding_width, threshold, extremum_weight);
}

/*
 * The private constructor
 */
apcma_rx_impl::apcma_rx_impl(int sf, int code_def, int N_bits, int subslot_width, int sliding_width, float threshold, int extremum_weight) : gr::block("apcma_rx",
                                                                                                                                                       gr::io_signature::make(1, 1, sizeof(input_type)),
                                                                                                                                                       gr::io_signature::make(0, 0, sizeof(output_type))) {
    m_sf              = sf;
    m_N_bits          = N_bits;
    m_code_def        = code_def;
    m_sliding_width   = sliding_width;
    m_subslot_width   = subslot_width;
    m_threshold       = threshold;
    m_extremum_weight = extremum_weight;

    if ( m_sliding_width > m_subslot_width ) {
        std::cerr << "Sliding width must be smaller than subslot width!" << std::endl;
        std::exit(1);
    }

    subslot_cnt = 0;
    sliding_cnt = 0;
    cut_file_flag;

    m_number_of_bins = (1u << m_sf);
    m_upchirp.resize(m_number_of_bins);
    m_downchirp.resize(m_number_of_bins);
    dechirped.resize(m_number_of_bins);
    fftw_out_vector.resize(m_number_of_bins);
    fft_mag.resize(m_number_of_bins);

    fftw_in  = (fftwf_complex *)fftwf_malloc(sizeof(fftwf_complex) * m_number_of_bins);
    fftw_out = (fftwf_complex *)fftwf_malloc(sizeof(fftwf_complex) * m_number_of_bins);
    fftw_p   = fftwf_plan_dft_1d(
          m_number_of_bins, fftw_in, fftw_out, FFTW_BACKWARD, FFTW_ESTIMATE);
    build_ref_chirps(&m_upchirp[0], &m_downchirp[0], m_sf);

    switch ( m_code_def ) {
    case 0: // Andi-4pulse
        m_length_c = (1u << (m_N_bits)) * 2 + 5;
        m_N_pulses = 4; // パルスの数を定義
        break;
    case 1: // PaDi-4pulse(1)
        m_length_c = (1u << (m_N_bits)) * 2 + 5;
        m_N_pulses = 4; // パルスの数を定義
        break;
    case 2: // PaDi-4pulse(2)
        m_length_c = (1u << (m_N_bits)) * 2 + 5;
        m_N_pulses = 4; // パルスの数を定義
        break;
    case 3: // PaDi-4pulse(3)
        m_length_c = (1u << (m_N_bits)) * 2 + 6;
        m_N_pulses = 4; // パルスの数を定義
        break;
    case 4: // Andi-5pulse
        m_length_c = (1u << (m_N_bits)) * 3 + 5;
        m_N_pulses = 5; // パルスの数を定義
        break;
    case 5: // PaDi-5pulse
        m_length_c = (1u << (m_N_bits)) * 3 + 6;
        m_N_pulses = 5; // パルスの数を定義
    default:
        std::cerr << "Error occured. Code definition doesn't match any of them." << std::endl;
        break;
    }

    make_codeword_table(false);
}

/*
 * Our virtual destructor.
 */
apcma_rx_impl::~apcma_rx_impl() {
    fftwf_free(fftw_in);
    fftwf_free(fftw_out);
    fftwf_destroy_plan(fftw_p);
}

void apcma_rx_impl::forecast(int noutput_items, gr_vector_int &ninput_items_required) {
    ninput_items_required[0] = 1 << (m_sf + 1);
}

/**
 * @brief APCMAのコードワードを作る
 *
 * @param do_print 標準出力にコードワードの一覧を表示させるか
 */
void apcma_rx_impl::make_codeword_table(bool do_print) {

    /*
    この式の意味 :   第1項 -> 最終パルス以外のguard slotを含めた部分
                    第2項 -> guard slot以外のパルス間隔
                    第3項 -> 最終パルス
    */

    // std::ofstream outputFile("/home/haselab/gr-apcma_sdr_fv/results/codeword_table.txt");
    m_pulse_train_length = m_number_of_bins / m_subslot_width * (2 * (m_N_pulses - 1)) + (m_length_c - (m_N_pulses * 2 - 1)) + 1;
    pulse_train.resize(m_pulse_train_length, false);

    // std::cout << "m_N_bits : " << m_N_bits << std::endl;
    // std::cout << "m_code_def : " << m_code_def << std::endl;

    auto v_mid_pulse = get_mid_pulse_vec(m_code_def, m_N_bits);
    codeword_table.resize(std::pow(2, m_N_bits));
    for ( int i = 0; i < std::pow(2, m_N_bits); i++ ) {
        codeword_table[i].resize(m_pulse_train_length, false);
    }
    for ( int i = 0; i < std::pow(2, m_N_bits); i++ ) {
        switch ( m_code_def ) {
        case 0: // 4P-AnDi
            codeword_table[i][0]                                                                     = true;
            codeword_table[i][m_number_of_bins / m_subslot_width * 2 + i]                            = true;
            codeword_table[i][m_pulse_train_length - 1 - m_number_of_bins / m_subslot_width * 2 - i] = true;
            codeword_table[i][m_pulse_train_length - 1]                                              = true;
            break;
        case 4: // 5P-AnDI
            codeword_table[i][0]                                                                     = true;
            codeword_table[i][m_number_of_bins / m_subslot_width * 2 + i]                            = true;
            codeword_table[i][m_number_of_bins / m_subslot_width * 4 + i + v_mid_pulse[i] - 1]       = true;
            codeword_table[i][m_pulse_train_length - 1 - m_number_of_bins / m_subslot_width * 2 - i] = true;
            codeword_table[i][m_pulse_train_length - 1]                                              = true;
            break;
        }

        // outputFile << codeword_table[i] << std::endl;
        if ( do_print )
            std::cout << i << " : " << codeword_table[i] << std::endl;
    }
}

/////////////////////////////////////////////////////////////////////////////////////////
// // std::complex<float>型のIQデータをバイナリファイルに保存する関数
// void save_complex_data_to_binary_file(const std::complex<float>* data, int data_size, const std::string& filename) {
//     std::ofstream outfile(filename, std::ios::binary);
//     if (!outfile) {
//         std::cerr << "ファイルを開くことができませんでした: " << filename << std::endl;
//         return;
//     }
//     // std::complex<float>型のデータをバイナリ形式で書き込む
//     outfile.write(reinterpret_cast<const char*>(data), data_size * sizeof(std::complex<float>));
//     outfile.close();
// }

// // IQデータを分割して保存する関数
// void divide_and_save_iq_data(const std::complex<float>* input, int input_size, int sliding_cnt, int m_number_of_bins) {
//     const int start_index = sliding_cnt + 60;
//     if (start_index < 0 || start_index >= input_size) {
//         std::cerr<<"start_index"<<start_index<<std::endl;
//         std::cerr<<"input_size"<<input_size<<std::endl;
//         std::cerr << "無効な開始インデックスです。" << std::endl;
//         return;
//     }

//     int current_index = start_index;
//     int file_count = 0;

//     while (current_index < input_size) {
//         std::vector<std::complex<float>> bin_data;
//         for (int i = 0; i < m_number_of_bins && current_index < input_size; ++i, ++current_index) {
//             bin_data.push_back(input[current_index]);
//         }

//         // ファイル名を設定する
//         std::ostringstream filename;
//         filename << "/home/wai/iq_data/devide_data/bin_file_" << std::setw(4) << std::setfill('0') << file_count << ".bin";

//         // バイナリファイルとして保存する
//         save_complex_data_to_binary_file(bin_data.data(), bin_data.size(), filename.str());

//         ++file_count;
//     }
// }

// // デマングル関数
// std::string demangle(const char* mangled_name) {
//     int status;
//     char* demangled = abi::__cxa_demangle(mangled_name, nullptr, nullptr, &status);
//     if (status == 0) {
//         std::string demangled_str(demangled);
//         free(demangled);
//         return demangled_str;
//     } else {
//         return "Error: Failed to demangle the type name.";
//     }
// }
//////////////////////////////////////////////////////////////////////////////////////////

/**
 * @brief
 * 現在ののsubslotにパルスの立ち上がりが存在するかを返す関数
 * @param input 入力信号のポインタ
 * @param virtual_freq_offset 周波数オフセットの参照渡し
 * @return true subslot is on
 * @return false subslot is off
 * @comment fftwライブラリの配列に(から)memcpyでコピーするようにしたが(20231203)、
 * これはfftw_complex*とstd::vector<gr_complex>のメモリの配置が同じであると仮定しているため、
 * 潜在的にバグを含んでいるかもしれない。現時点で不整合などは起きていないが、FFTの結果がおかしく
 * なったりしたらこの部分を疑うこと。
 */
bool apcma_rx_impl::pulse_detection(const gr_complex *input, std::vector<int> &virtual_freq_offset) {
    bool has_detected_pulse = false;
    for ( uint32_t sliding_cnt = 0; sliding_cnt < m_subslot_width; sliding_cnt += m_sliding_width ) {
        // Multiply with ideal downchirp
        volk_32fc_x2_multiply_32fc(&dechirped[0], &input[sliding_cnt], &m_downchirp[0], m_number_of_bins);

        // for ( int i = 0; i < m_number_of_bins; ++i ) {
        //     std::cout << dechirped[i] << " ";
        // }
        // std::cout << std::endl;

        ////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        for ( int j = 0; j < m_number_of_bins; ++j ) {

            // std::cout <<cnt<< " "<< std::endl;

            // std::cout <<input[sliding_cnt + j] << " "<< std::endl;

            // std::cout <<"subslot_cnt : "<<subslot_cnt<<"   index :  "<< j <<"  data : "<<input[sliding_cnt + j]<< "  sizeof(data) :  "<<sizeof(input[sliding_cnt + j])<< std::endl;
        }
        // std::cout <<" ++++++++++++++++++++++++++++++++++++"<< std::endl;
        // //std::cout <<"sliding_cnt"<<sliding_cnt<<std::endl; //sliding_cnt=0 without sliding window

        // // input配列の型を表示
        // // std::cout << "input配列の型: " << demangle(typeid(input).name()) << std::endl;

        // // input配列の要素の型を表示
        // // std::cout << "input配列の要素の型: " << demangle(typeid(input[0]).name()) << std::endl;

        // // int input_size = sizeof(input) / sizeof(input[0]);  // 入力配列のサイズ

        cut_file_flag = input[0];
        // // // IQデータを分割して保存する
        // // divide_and_save_iq_data(input, input_size, sliding_cnt, m_number_of_bins);
        // // std::cout<<input<<std::endl;
        //////////////////////////////////////////////////////////////////////////////////////////////////////////////////

        // FFT using FFTW3 library
        memcpy(fftw_in, &dechirped[0], sizeof(fftwf_complex) * m_number_of_bins);
        fftwf_execute(fftw_p);

        // Magnitudeを計算
        memcpy(&fftw_out_vector[0], fftw_out, sizeof(fftwf_complex) * m_number_of_bins);
        volk_32fc_magnitude_squared_32f(&fft_mag[0], &fftw_out_vector[0], m_number_of_bins);

        // for (uint32_t i=0; i < m_number_of_bins;i++){
        //     //printf("%8ld %4.9f",i,fft_mag[i]);
        //     printf("%4.9f",fft_mag[i]);
        //     printf(" ");

        //     if (i==m_number_of_bins-1){
        //         printf("\n");
        //     }
        // }

        // fft_magの平均を導出
        // double fft_mag_mean = std::accumulate(fft_mag.begin(), fft_mag.end(), 0.0) / (double)m_number_of_bins;
        // printf("%3.10f\n", fft_mag_mean);

        // fft_magの最大値を導出
        // double fft_mag_max = *std::max_element(fft_mag.begin(), fft_mag.end());
        //  printf("%d %3.10f\n", subslot_cnt,fft_mag_max);

        // if ( fft_mag_max > m_threshold )
        //  //printf("%3.10f\n", fft_mag_max);

        // std::cout<<"subslot_width"<<m_subslot_width<<std::endl;
        // std::cout<<"sliding_width"<<m_sliding_width<<std::endl;

        // ピークを検出
        boost::dynamic_bitset<> is_peak_bin(m_number_of_bins, false);

        for ( uint32_t i = 0; i < m_number_of_bins; i++ ) {
            bool is_above_threshold = (fft_mag[i] > m_threshold); // threholdを超えているか判断

            float current_value = fft_mag[i];
            bool  is_extremum   = true;
            // 隣接する要素をチェック
            for ( int32_t j = -m_extremum_weight; j <= m_extremum_weight; ++j ) {
                if ( i + j < 0 || i + j >= m_number_of_bins )
                    continue; // 範囲外のインデックスを無視
                if ( j == 0 )
                    continue; // 自分自身を無視

                // 隣接する要素が現在の要素より大きい場合、極値ではない
                if ( fft_mag[i + j] > current_value ) {
                    is_extremum = false;
                    break;
                }
            }

            if ( is_above_threshold && is_extremum ) {
                is_peak_bin[i] = true;
            }
        }

        // subslotに対応した周波数binのいずれかがtrueか否か
        for ( uint32_t i = 0; i < m_sliding_width; i++ ) {
            uint32_t index = (m_number_of_bins - (m_sliding_width - 1) + i) % m_number_of_bins;
            if ( is_peak_bin[index] ) {
                has_detected_pulse = true;
                virtual_freq_offset.push_back(sliding_cnt + (m_number_of_bins - index) % m_number_of_bins);
            }
        }
    }
    return has_detected_pulse;
}

int apcma_rx_impl::general_work(int                        noutput_items,
                                gr_vector_int             &ninput_items,
                                gr_vector_const_void_star &input_items,
                                gr_vector_void_star       &output_items) {
    auto in = static_cast<const input_type *>(input_items[0]);

    std::vector<int> decoded_val;
    //////////////////////////////////////////////////////////////////
    // std::string filename="/home/wai/gr-apcma_sdr/results/c.csv";
    // // 追記モードでファイルを開く
    // std::ofstream outFile(filename, std::ios::app);
    // if (!outFile.is_open()) {
    //     std::cerr << "Failed to open file " << filename << std::endl;
    //     return 1;
    // }
    /////////////////////////////////////////////////////////////////

    // Pulse detecting
    std::vector<int> virtual_freq_offset;
    bool             is_subslot_on = pulse_detection(&in[0], virtual_freq_offset);
    if ( is_subslot_on ) {
        pulse_train.set(m_pulse_train_length - 1);
        ////////////////////////////////////
        printf("%lu ", subslot_cnt);
        for ( int freq_offset : virtual_freq_offset ) {
            printf("%d ", freq_offset);

            // if ( freq_offset == 0 ) {
            //     std::cout << cut_file_flag << std::endl;
            // }
        }
        printf("\n");

        /////////////////////////////////////
    }

    ////////////////////// shift register /////////////////////////////

    std::cout << "m_pulse_train_length :" << m_pulse_train_length << std::endl;
    std::cout << "m_number_of_bins / m_subslot_width :" << m_number_of_bins / m_subslot_width << std::endl;
    std::cout << " m_N_pulses :" << m_N_pulses << std::endl;
    std::cout << "m_length_c :" << m_length_c << std::endl;

    // std::cout << "m_code_def " << m_code_def << std::endl;
    std::cout << m_pulse_train_length << std::endl;
    if ( pulse_train[0] && pulse_train[m_pulse_train_length - 1] ) {
        std::cout << pulse_train << std::endl;
    }
    // #pragma omp parallel
    //         {
    // #pragma omp for
    //             for ( int i = 0; i < (1 << m_N_bits); i++ ) {
    // #pragma omp critical(crit_cout)
    //                 {
    //                     if ( codeword_table[i].is_subset_of(pulse_train) ) {
    //                         decoded_val.push_back(i);
    //                     }
    //                 }
    //             }
    // #pragma omp barrier
    //         }
    //     }
    pulse_train >>= 1;

    //     // print decoded value
    //     for ( uint32_t i = 0; i < decoded_val.size(); i++ ) {
    //         printf("RX:\tdata -> %d\n", decoded_val[i]);
    //         //   printf("%d\n", decoded_val[i]);
    //         // std::cout << "decoded_val:" << decoded_val[i] << std::endl;
    // }
    //     /////////////////////////////////////////////////////////

    subslot_cnt++;
    consume_each(m_subslot_width);
    return m_subslot_width;
}
} // namespace apcma_sdr
} // namespace gr
