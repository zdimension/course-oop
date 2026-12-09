#pragma once

#include <complex>

namespace circuit {

class TransferFunction {
public:
    virtual ~TransferFunction() = default;

    virtual std::complex<double> response(double frequency_hz) const = 0;
};

} // namespace circuit
