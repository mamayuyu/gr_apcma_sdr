/* -*- c++ -*- */
/*
 * Copyright 2023 gr-apcma_sdr author.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_APCMA_SDR_MULTIPLE_ADDER_H
#define INCLUDED_APCMA_SDR_MULTIPLE_ADDER_H

#include <gnuradio/apcma_sdr/api.h>
#include <gnuradio/sync_block.h>

namespace gr {
namespace apcma_sdr {

/*!
 * \brief <+description of block+>
 * \ingroup apcma_sdr
 *
 */
class APCMA_SDR_API multiple_adder : virtual public gr::sync_block {
  public:
    typedef std::shared_ptr<multiple_adder> sptr;

    /*!
     * \brief Return a shared_ptr to a new instance of apcma_sdr::multiple_adder.
     *
     * To avoid accidental use of raw pointers, apcma_sdr::multiple_adder's
     * constructor is in a private implementation
     * class. apcma_sdr::multiple_adder::make is the public interface for
     * creating new instances.
     */
    static sptr make(int input_num = 2);
};

} // namespace apcma_sdr
} // namespace gr

#endif /* INCLUDED_APCMA_SDR_MULTIPLE_ADDER_H */
