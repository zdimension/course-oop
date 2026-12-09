#include "bode.hpp"
#include "capacitor.hpp"
#include "filter_kind.hpp"
#include "inductor.hpp"
#include "parallel.hpp"
#include "resistor.hpp"
#include "series.hpp"
#include "voltage_divider.hpp"

#include <cassert>
#include <cmath>
#include <complex>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace circuit;

bool near(std::complex<double> actual, std::complex<double> expected) {
    return std::abs(actual - expected) < 1e-9;
}

bool resistor_rejected(const std::string& name, double resistance_ohm) {
    try {
        Resistor resistor(name, resistance_ohm);
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

bool capacitor_rejected(double capacitance_farad) {
    try {
        Capacitor capacitor("C1", capacitance_farad);
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

bool inductor_rejected(double inductance_henry) {
    try {
        Inductor inductor("L1", inductance_henry);
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

bool frequency_rejected(const Component& component, double frequency_hz) {
    try {
        component.impedance(frequency_hz);
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

bool empty_rejected(const Component& circuit) {
    try {
        circuit.impedance(1000.0);
    } catch (const std::logic_error&) {
        return true;
    }
    return false;
}

int main() {
    assert(resistor_rejected("R1", -1000.0));
    assert(resistor_rejected("R1", 0.0));
    assert(resistor_rejected("", 1000.0));
    assert(!resistor_rejected("R1", 1000.0));
    assert(capacitor_rejected(0.0));
    assert(capacitor_rejected(-100e-9));
    assert(!capacitor_rejected(100e-9));
    assert(inductor_rejected(0.0));
    assert(inductor_rejected(-10e-3));
    assert(!inductor_rejected(10e-3));

    Resistor resistor("R1", 1000.0);
    Capacitor capacitor("C1", 100e-9);
    Inductor inductor("L1", 10e-3);
    assert(frequency_rejected(resistor, 0.0));
    assert(frequency_rejected(capacitor, 0.0));
    assert(frequency_rejected(inductor, -1000.0));
    assert(!frequency_rejected(capacitor, 1000.0));
    assert(near(resistor.impedance(1000.0), {1000.0, 0.0}));
    assert(near(capacitor.impedance(1000.0), {0.0, -1591.5494309189535}));
    assert(near(inductor.impedance(1000.0), {0.0, 62.831853071795862}));

    bool name_rejected = false;
    try {
        Series series("");
    } catch (const std::invalid_argument&) {
        name_rejected = true;
    }
    assert(name_rejected);

    Series series("S1");
    Parallel parallel("P1");
    assert(empty_rejected(series));
    assert(empty_rejected(parallel));
    assert(series.description() == "S1 = Series()");

    auto r1 = std::make_unique<Resistor>("R1", 1000.0);
    series.add(std::move(r1));
    bool null_rejected = false;
    try {
        series.add(std::move(r1));
    } catch (const std::invalid_argument&) {
        null_rejected = true;
    }
    assert(null_rejected);
    series.add(std::make_unique<Resistor>("R2", 2000.0));
    assert(series.description() == "S1 = Series(R1 (1000 ohm), R2 (2000 ohm))");
    assert(near(series.impedance(1000.0), {3000.0, 0.0}));
    assert(frequency_rejected(series, 0.0));

    null_rejected = false;
    try {
        parallel.add(nullptr);
    } catch (const std::invalid_argument&) {
        null_rejected = true;
    }
    assert(null_rejected);
    parallel.add(std::make_unique<Resistor>("R1", 1000.0));
    parallel.add(std::make_unique<Resistor>("R2", 2000.0));
    assert(near(parallel.impedance(1000.0), {2000.0 / 3.0, 0.0}));

    assert(to_string(RcFilterKind::LowPass) == "low-pass");
    assert(to_string(RcFilterKind::HighPass) == "high-pass");
    bool kind_rejected = false;
    try {
        to_string(static_cast<RcFilterKind>(42));
    } catch (const std::invalid_argument&) {
        kind_rejected = true;
    }
    assert(kind_rejected);

    // Session 5: voltage divider and Bode data.
    const VoltageDivider resistive(std::make_unique<Resistor>("R1", 1000.0),
                                   std::make_unique<Resistor>("R2", 2000.0));
    assert(near(resistive.response(50.0), {2.0 / 3.0, 0.0}));
    assert(near(resistive.response(1e6), {2.0 / 3.0, 0.0}));

    bool null_divider_rejected = false;
    try {
        VoltageDivider divider(std::make_unique<Resistor>("R1", 1000.0), nullptr);
    } catch (const std::invalid_argument&) {
        null_divider_rejected = true;
    }
    assert(null_divider_rejected);

    const double cutoff_hz = 1.0 / (2.0 * 3.14159265358979323846 * 1000.0 * 100e-9);
    const VoltageDivider low_pass(std::make_unique<Resistor>("R", 1000.0),
                                  std::make_unique<Capacitor>("C", 100e-9));
    const VoltageDivider high_pass(std::make_unique<Capacitor>("C", 100e-9),
                                   std::make_unique<Resistor>("R", 1000.0));
    assert(std::abs(std::abs(low_pass.response(cutoff_hz)) - 1.0 / std::sqrt(2.0)) < 1e-12);
    assert(std::abs(std::arg(low_pass.response(cutoff_hz)) * 180.0 / 3.14159265358979323846 + 45.0) < 1e-9);
    assert(std::abs(std::arg(high_pass.response(cutoff_hz)) * 180.0 / 3.14159265358979323846 - 45.0) < 1e-9);

    const std::vector<double> frequencies = logarithmic_frequencies(10.0, 1000.0, 3);
    assert(frequencies.size() == 3);
    assert(std::abs(frequencies[0] - 10.0) < 1e-9);
    assert(std::abs(frequencies[1] - 100.0) < 1e-9);
    assert(std::abs(frequencies[2] - 1000.0) < 1e-9);

    bool frequencies_rejected = false;
    try {
        logarithmic_frequencies(1000.0, 10.0, 3);
    } catch (const std::invalid_argument&) {
        frequencies_rejected = true;
    }
    assert(frequencies_rejected);

    const BodeData data = sample_bode(low_pass, cutoff_hz, 100.0 * cutoff_hz, 3);
    assert(data.frequency_hz.size() == 3 && data.gain_db.size() == 3 && data.phase_degree.size() == 3);
    assert(std::abs(data.gain_db[0] + 3.0103) < 1e-4);
    assert(std::abs(data.gain_db[1] + 20.0432) < 1e-4);
    assert(std::abs(data.gain_db[2] + 40.0004) < 1e-4);
    assert(std::abs(data.phase_degree[0] + 45.0) < 1e-9);
}
