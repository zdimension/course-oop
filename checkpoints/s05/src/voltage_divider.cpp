#include "voltage_divider.hpp"

#include <stdexcept>
#include <utility>

namespace circuit {

VoltageDivider::VoltageDivider(std::unique_ptr<Component> upstream, std::unique_ptr<Component> downstream)
    : upstream_(std::move(upstream)), downstream_(std::move(downstream)) {
    if (upstream_ == nullptr || downstream_ == nullptr) {
        throw std::invalid_argument("component must not be null");
    }
}

std::complex<double> VoltageDivider::response(double frequency_hz) const {
    const std::complex<double> z_downstream = downstream_->impedance(frequency_hz);
    return z_downstream / (upstream_->impedance(frequency_hz) + z_downstream);
}

} // namespace circuit
