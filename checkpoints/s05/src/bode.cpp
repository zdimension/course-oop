#include "bode.hpp"

#include <cmath>
#include <complex>
#include <stdexcept>

namespace circuit {

constexpr double pi = 3.14159265358979323846;

std::vector<double> logarithmic_frequencies(double minimum_hz, double maximum_hz, std::size_t count) {
    if (count < 2) {
        throw std::invalid_argument("at least two frequencies are needed");
    }
    if (minimum_hz <= 0.0 || maximum_hz <= minimum_hz) {
        throw std::invalid_argument("frequencies must satisfy 0 < minimum < maximum");
    }
    const double ratio = maximum_hz / minimum_hz;
    std::vector<double> frequencies;
    frequencies.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const double position = static_cast<double>(i) / static_cast<double>(count - 1);
        frequencies.push_back(minimum_hz * std::pow(ratio, position));
    }
    return frequencies;
}

BodeData sample_bode(const TransferFunction& transfer_function,
                     double minimum_hz, double maximum_hz, std::size_t count) {
    BodeData data;
    data.frequency_hz = logarithmic_frequencies(minimum_hz, maximum_hz, count);
    for (double frequency_hz : data.frequency_hz) {
        const std::complex<double> response = transfer_function.response(frequency_hz);
        data.gain_db.push_back(20.0 * std::log10(std::abs(response)));
        data.phase_degree.push_back(std::arg(response) * 180.0 / pi);
    }
    return data;
}

} // namespace circuit
