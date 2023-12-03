#include <boost/dynamic_bitset.hpp>
#include <fftw3.h>
#include <fstream>
#include <inttypes.h>
#include <iostream>
#include <random>
#include <sstream>
#include <volk/volk.h>

void one_process() {
    int                              N = 128;
    std::random_device               rnd;
    std::mt19937                     mt(rnd());
    std::uniform_real_distribution<> rand_float(-1.0, +1.0);
    // vector -> fftw_complex -> vector

    fftwf_complex                   *fftw_in_1 = (fftwf_complex *)fftwf_malloc(sizeof(fftwf_complex) * N);
    fftwf_complex                   *fftw_in_2 = (fftwf_complex *)fftwf_malloc(sizeof(fftwf_complex) * N);
    std::vector<std::complex<float>> previous_vector(N);

    for ( uint32_t i = 0u; i < N; i++ ) {
        float real         = rand_float(mt);
        float imag         = rand_float(mt);
        previous_vector[i] = std::complex(real, imag);
        fftw_in_1[i][0]    = real;
        fftw_in_1[i][1]    = imag;
    }
    memcpy(fftw_in_2, &previous_vector[0], sizeof(fftwf_complex) * N);

    for ( uint32_t i = 0u; i < N; i++ ) {
        assert(fftw_in_2[i][0] == fftw_in_1[i][0]);
        assert(fftw_in_2[i][1] == fftw_in_1[i][1]);
    }

    fftwf_complex *fftw_out_1 = (fftwf_complex *)fftwf_malloc(sizeof(fftwf_complex) * N);
    fftwf_complex *fftw_out_2 = (fftwf_complex *)fftwf_malloc(sizeof(fftwf_complex) * N);

    fftwf_plan fftw_p1 = fftwf_plan_dft_1d(N, fftw_in_1, fftw_out_1, FFTW_FORWARD, FFTW_ESTIMATE);
    fftwf_plan fftw_p2 = fftwf_plan_dft_1d(N, fftw_in_2, fftw_out_2, FFTW_FORWARD, FFTW_ESTIMATE);
    fftwf_execute(fftw_p1);
    fftwf_execute(fftw_p2);

    for ( uint32_t i = 0u; i < N; i++ ) {
        assert(fftw_out_1[i][0] == fftw_out_2[i][0]);
        assert(fftw_out_1[i][1] == fftw_out_2[i][1]);
    }

    std::vector<float> fft_mag_1(N);
    std::vector<float> fft_mag_2(N);

    for ( uint32_t i = 0u; i < N; i++ ) {
        fft_mag_1[i] = fftw_out_1[i][0] * fftw_out_1[i][0] + fftw_out_1[i][1] * fftw_out_1[i][1];
    }
    std::vector<std::complex<float>> fftw_out_vector_2(N);
    memcpy(&fftw_out_vector_2[0], fftw_out_2, sizeof(fftwf_complex) * N);
    volk_32fc_magnitude_squared_32f(&fft_mag_2[0], &fftw_out_vector_2[0], N);
    for ( uint32_t i = 0u; i < N; i++ ) {
        assert(fft_mag_1[i] == fft_mag_2[i]);
    }
}

int main() {
    for ( int i = 0; i < 100; i++ )
        one_process();
    return 0;
}
