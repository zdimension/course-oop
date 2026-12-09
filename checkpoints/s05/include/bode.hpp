#pragma once

#include "transfer_function.hpp"

#include <cstddef>
#include <vector>

namespace circuit {

struct BodeData {
    std::vector<double> frequency_hz;
    std::vector<double> gain_db;
    std::vector<double> phase_degree;
};

std::vector<double> logarithmic_frequencies(double minimum_hz, double maximum_hz, std::size_t count);

BodeData sample_bode(const TransferFunction& transfer_function,
                     double minimum_hz, double maximum_hz, std::size_t count);

} // namespace circuit
