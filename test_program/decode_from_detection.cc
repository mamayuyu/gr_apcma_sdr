
#include "mid_pulse_list.h"

#include <algorithm>
#include <boost/dynamic_bitset.hpp>
#include <fstream>
#include <inttypes.h>
#include <iostream>
#include <iterator>
#include <omp.h>
#include <stdint.h>
#include <stdio.h>
#include <vector>


/**
 * @brief APCMAのコードワードを作る
 * 
 * @param do_print 標準出力にコードワードの一覧を表示させるか
 */
std::vector<boost::dynamic_bitset<>>
    make_codeword_table( int sf, int subslot_width, int N_bits, int code_def ) {
    int number_of_bins     = 1 << sf;
    int length_c           = ( 1 << N_bits ) * 3 + 5;
    int N_pulses           = 5;
    /*
    この式の意味 :   第1項 -> 最終パルス以外のguard slotを含めた部分
                    第2項 -> guard slot以外のパルス間隔
                    第3項 -> 最終パルス
    */
    int pulse_train_length = number_of_bins / subslot_width * ( 2 * ( N_pulses - 1 ) ) + ( length_c - ( N_pulses * 2 - 1 ) ) + 1;

    auto                                 v_mid_pulse = get_mid_pulse_vec( code_def, N_bits );
    std::vector<boost::dynamic_bitset<>> codeword_table;
    codeword_table.resize( std::pow( 2, N_bits ) );
    for ( int i = 0; i < std::pow( 2, N_bits ); i++ ) {
        codeword_table[i].resize( pulse_train_length, false );
    }
    for ( int i = 0; i < std::pow( 2, N_bits ); i++ ) {
        switch ( code_def ) {
            case 0:
                codeword_table[i][0]                                                               = true;
                codeword_table[i][number_of_bins / subslot_width * 2 + i]                          = true;
                codeword_table[i][pulse_train_length - 1 - number_of_bins / subslot_width * 2 - i] = true;
                codeword_table[i][pulse_train_length - 1]                                          = true;
            case 4:
                codeword_table[i][0]                                                               = true;
                codeword_table[i][number_of_bins / subslot_width * 2 + i]                          = true;
                codeword_table[i][number_of_bins / subslot_width * 4 + i + v_mid_pulse[i] - 1]     = true;
                codeword_table[i][pulse_train_length - 1 - number_of_bins / subslot_width * 2 - i] = true;
                codeword_table[i][pulse_train_length - 1]                                          = true;
        }
    }
    return codeword_table;
}

int
    main( int argc, char const *argv[] ) {
    printf( "Enter file path.\n>" );
    std::string file_path;
    std::cin >> file_path;
    std::ifstream    ifs( file_path );
    std::vector<int> input_slot_number;
    std::string      str, temp;
    while ( getline( ifs, str ) ) {
        std::stringstream ss( str );
        ss >> temp;
        input_slot_number.push_back( stoi( temp ) );
    }
    int sf                 = 7;
    int N_bits             = 8;
    int subslot_width      = 4;
    int code_def           = 4;
    int number_of_bins     = 1 << sf;
    int length_c           = ( 1 << N_bits ) * 3 + 5;
    int N_pulses           = 5;
    int pulse_train_length = number_of_bins / subslot_width * ( 2 * ( N_pulses - 1 ) ) + ( length_c - ( N_pulses * 2 - 1 ) ) + 1;

    auto                    codeword_table = make_codeword_table( sf, subslot_width, N_bits, code_def );
    boost::dynamic_bitset<> pulse_train;
    pulse_train.resize( pulse_train_length, false );
    int last_slot = input_slot_number[input_slot_number.size() - 1];
    for ( int ii = 0; ii < last_slot; ii++ ) {
        auto             result = std::find( input_slot_number.begin(), input_slot_number.end(), ii + 1 );
        std::vector<int> decoded_val;
        if ( result != input_slot_number.end() ) {
            pulse_train.set( pulse_train_length - 1 );
        }

        //shift register
        if ( pulse_train[0] && pulse_train[pulse_train_length - 1] ) {
            {
                for ( int i = 0; i < ( 1 << N_bits ); i++ ) {
                    {
                        if ( codeword_table[i].is_subset_of( pulse_train ) ) {
                            decoded_val.push_back( i );
                        }
                    }
                }
            }
        }
        pulse_train >>= 1;

        // print decoded value
        for ( uint32_t i = 0; i < decoded_val.size(); i++ ) {
            printf( "%d\n", decoded_val[i] );
        }
    }


    return 0;
}
