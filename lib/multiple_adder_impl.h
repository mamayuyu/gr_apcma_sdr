/* -*- c++ -*- */
/*
 * Copyright 2023 gr-apcma_sdr author.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_APCMA_SDR_MULTIPLE_ADDER_IMPL_H
#define INCLUDED_APCMA_SDR_MULTIPLE_ADDER_IMPL_H

#include <gnuradio/apcma_sdr/multiple_adder.h>

namespace gr {
namespace apcma_sdr {

class multiple_adder_impl : public multiple_adder {
  private:
    // Nothing to declare in this block.

  public:
    multiple_adder_impl(int input_num);
    ~multiple_adder_impl();

    // Where all the action really happens
    int work(
        int                        noutput_items,
        gr_vector_const_void_star &input_items,
        gr_vector_void_star       &output_items);
};

} // namespace apcma_sdr
} // namespace gr

#endif /* INCLUDED_APCMA_SDR_MULTIPLE_ADDER_IMPL_H */
