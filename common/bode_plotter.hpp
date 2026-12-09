#pragma once

#include "transfer_function.hpp"

#include <cstddef>
#include <string>

namespace course {

void save_bode_png(
    const circuit::TransferFunction& transfer_function,
    double minimum_hz,
    double maximum_hz,
    const std::string& output_path,
    const std::string& title,
    std::size_t point_count = 400);

} // namespace course
