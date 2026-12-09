#include "bode_plotter.hpp"
#include "capacitor.hpp"
#include "resistor.hpp"
#include "voltage_divider.hpp"

#include <memory>

int main() {
    const circuit::VoltageDivider low_pass(std::make_unique<circuit::Resistor>("R", 1000.0),
                                           std::make_unique<circuit::Capacitor>("C", 100e-9));
    const circuit::VoltageDivider high_pass(std::make_unique<circuit::Capacitor>("C", 100e-9),
                                            std::make_unique<circuit::Resistor>("R", 1000.0));
    course::save_bode_png(low_pass, 10.0, 1e6, "rc_low_pass.png", "RC passe-bas");
    course::save_bode_png(high_pass, 10.0, 1e6, "rc_high_pass.png", "RC passe-haut");
}
