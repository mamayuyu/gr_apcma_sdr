/* -*- c++ -*- */
/*
 * Copyright 2023 gr-apcma_sdr author.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "multiple_adder_impl.h"
#include <gnuradio/io_signature.h>

namespace gr {
namespace apcma_sdr {

using input_type  = gr_complex;
using output_type = gr_complex;
multiple_adder::sptr
multiple_adder::make(int input_num) {
    return gnuradio::make_block_sptr<multiple_adder_impl>(
        input_num);
}

/*
 * The private constructor
 */
multiple_adder_impl::multiple_adder_impl(int input_num)
    : gr::sync_block("multiple_adder",
                     gr::io_signature::make(input_num, input_num, sizeof(input_type)),
                     gr::io_signature::make(1, 1, sizeof(output_type))) {}

/*
 * Our virtual destructor.
 */
multiple_adder_impl::~multiple_adder_impl() {
}

int multiple_adder_impl::work(int                        noutput_items,
                              gr_vector_const_void_star &input_items,
                              gr_vector_void_star       &output_items) {
    auto out = static_cast<output_type *>(output_items[0]);

    for ( int i = 0; i < noutput_items; i++ ) {
        out[i] = 0;
        for ( int j = 0; j < input_items.size(); j++ ) {
            out[i] += ((input_type *)input_items[j])[i];
        }
    }
    consume_each(noutput_items);
    return noutput_items;
}

} /* namespace apcma_sdr */
} /* namespace gr */
