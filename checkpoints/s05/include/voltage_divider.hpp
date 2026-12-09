#pragma once

#include "component.hpp"
#include "transfer_function.hpp"

#include <complex>
#include <memory>

namespace circuit {

class VoltageDivider : public TransferFunction {
public:
    VoltageDivider(std::unique_ptr<Component> upstream, std::unique_ptr<Component> downstream);

    std::complex<double> response(double frequency_hz) const override;

private:
    std::unique_ptr<Component> upstream_;
    std::unique_ptr<Component> downstream_;
};

} // namespace circuit
