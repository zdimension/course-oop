#pragma once

#include <string>

namespace circuit {

enum class RcFilterKind { LowPass, HighPass };

std::string to_string(RcFilterKind kind);

} // namespace circuit
