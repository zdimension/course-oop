#include "bode_plotter.hpp"

#include "bode.hpp"

#include <matplot/matplot.h>

namespace course {

void save_bode_png(
    const circuit::TransferFunction& transfer_function,
    double minimum_hz,
    double maximum_hz,
    const std::string& output_path,
    const std::string& title,
    std::size_t point_count) {
    const circuit::BodeData data = circuit::sample_bode(
        transfer_function,
        minimum_hz,
        maximum_hz,
        point_count);

    auto figure = matplot::figure(true);
    figure->size(1000, 800);

    matplot::subplot(2, 1, 0);
    matplot::semilogx(data.frequency_hz, data.gain_db);
    matplot::grid(matplot::on);
    matplot::title(title);
    matplot::ylabel("Gain (dB)");

    matplot::subplot(2, 1, 1);
    matplot::semilogx(data.frequency_hz, data.phase_degree);
    matplot::grid(matplot::on);
    matplot::xlabel("Fréquence (Hz)");
    matplot::ylabel("Phase (°)");

    figure->save(output_path);
}

} // namespace course
