
// Compile command
// g++ -I /home/haselab/miniconda3/envs/gr310/include/ -lfftw3f ./fft_time_measure.cc
// Description
// FFT ライブラリの処理時間計測のためのプログラム
#include <boost/dynamic_bitset.hpp>
#include <chrono>
#include <complex>
#include <fftw3.h>
#include <fstream>
#include <inttypes.h>
#include <iostream>
#include <random>
#include <sstream>
#include <string.h>
#include <vector>
#include <volk/volk.h>

int main(int argc, char const *argv[]) {
    int                              N = 4096;
    std::random_device               rnd;
    std::mt19937                     mt(rnd());
    std::uniform_real_distribution<> rand_float(-1.0, +1.0);
    std::vector<std::complex<float>> upchirp(N);
    std::vector<std::complex<float>> downchirp(N);
    std::vector<std::complex<float>> dechirped(N);

    float phase;
    for ( int n = 0; n < N; n++ ) {
        // the scaling factor of 0.9 is here to avoid to saturate the USRP_SINK
        phase        = 2.0 * M_PI * (n * n / (2 * N) - 0.5 * n);
        upchirp[n]   = std::complex<float>(float(std::cos(phase)), float(std::sin(phase)));
        downchirp[n] = std::complex<float>(float(std::cos(-phase)), float(std::sin(-phase)));
    }

    fftwf_complex *fftw_in  = (fftwf_complex *)fftwf_malloc(sizeof(fftwf_complex) * N);
    fftwf_complex *fftw_out = (fftwf_complex *)fftwf_malloc(sizeof(fftwf_complex) * N);

    std::vector<float> fft_mag(N);

    fftwf_plan fftw_p = fftwf_plan_dft_1d(N, fftw_in, fftw_out, FFTW_FORWARD, FFTW_MEASURE);
    bool       flag   = true;

    const int times = 100000;
    auto      start = std::chrono::system_clock::now(); // 計測スタート時刻を保存
    if ( flag ) {
        for ( int i = 0; i < times; i++ ) {
            volk_32fc_x2_multiply_32fc(&dechirped[0], &upchirp[0], &downchirp[0], N);
            for ( int ii = 0; ii < N; ii++ ) {
                fftw_in[ii][0] = dechirped[ii].imag();
                fftw_in[ii][1] = dechirped[ii].real();
            }
            fftwf_execute(fftw_p);
            // Magnitudeを計算
            for ( uint32_t i = 0; i < N; i++ ) {
                fft_mag[i] = fftw_out[i][0] * fftw_out[i][0] + fftw_out[i][1] * fftw_out[i][1];
            }
        }
    } else {
        std::vector<std::complex<float>> fftw_out_vector(N);
        for ( int i = 0; i < times; i++ ) {
            volk_32fc_x2_multiply_32fc(&dechirped[0], &upchirp[0], &downchirp[0], N);
            memcpy(fftw_in, &dechirped[0], sizeof(fftwf_complex) * N);
            fftwf_execute(fftw_p);
            memcpy(&fftw_out_vector[0], fftw_out, sizeof(fftwf_complex) * N);
            // Magnitudeを計算
            volk_32fc_magnitude_squared_32f(&fft_mag[0], &fftw_out_vector[0], N);
        }
    }
    auto end  = std::chrono::system_clock::now(); // 計測終了時刻を保存
    auto dur  = end - start;                      // 要した時間を計算
    auto msec = std::chrono::duration_cast<std::chrono::milliseconds>(dur).count();
    // 要した時間をミリ秒（1/1000秒）に変換して表示
    std::cout << msec << " milli sec \n";

    return 0;
}
