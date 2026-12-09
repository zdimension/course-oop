#include "bode.hpp"
#include "capacitor.hpp"
#include "resistor.hpp"
#include "voltage_divider.hpp"

#include <cstddef>
#include <iostream>
#include <memory>

void print_table(const circuit::TransferFunction& transfer_function) {
    const circuit::BodeData data = circuit::sample_bode(transfer_function, 10.0, 1e6, 6);
    for (std::size_t i = 0; i < data.frequency_hz.size(); ++i) {
        std::cout << data.frequency_hz[i] << " Hz: " << data.gain_db[i] << " dB, "
                  << data.phase_degree[i] << " deg\n";
    }
}

int main() {
    const circuit::VoltageDivider resistive(std::make_unique<circuit::Resistor>("R1", 1000.0),
                                            std::make_unique<circuit::Resistor>("R2", 2000.0));
    std::cout << "Resistive divider: " << resistive.response(1000.0) << "\n\n";

    const circuit::VoltageDivider low_pass(std::make_unique<circuit::Resistor>("R", 1000.0),
                                           std::make_unique<circuit::Capacitor>("C", 100e-9));
    const circuit::VoltageDivider high_pass(std::make_unique<circuit::Capacitor>("C", 100e-9),
                                            std::make_unique<circuit::Resistor>("R", 1000.0));
    std::cout << "RC low-pass\n";
    print_table(low_pass);
    std::cout << "\nRC high-pass\n";
    print_table(high_pass);
}
