// tariff_calc.cpp — calculates electricity bill from units
#include <iostream>
#include <cmath>
#include "json.hpp"

using json = nlohmann::json;

int main() {
    try {
        // 1. Read JSON from stdin (Python will send {"units": 310})
        json input;
        std::cin >> input;
        double units = input.at("units").get<double>();

        // 2. Pick slab rate
        double rate;
        if      (units <= 100) rate = 22.46;
        else if (units <= 200) rate = 24.85;
        else if (units <= 300) rate = 25.33;
        else if (units <= 400) rate = 26.33;
        else if (units <= 500) rate = 26.82;
        else if (units <= 600) rate = 27.81;
        else if (units <= 700) rate = 28.97;
        else                    rate = 30.30;

        // 3. Calculate all parts of the bill
        double energy   = units * rate;
        double fixed    = 200.0;
        double meter    = 50.0;
        double gst      = energy * 0.17;
        double tax      = energy * 0.10;
        double duty     = energy * 0.015;
        double total    = energy + fixed + meter + gst + tax + duty;

        // 4. Round to 2 decimals
        auto round2 = [](double v){ return std::round(v * 100.0) / 100.0; };

        // 5. Output JSON (Python will read this)
        json out = {
            {"units",         round2(units)},
            {"rate_per_unit", rate},
            {"energy_cost",   round2(energy)},
            {"gst",           round2(gst)},
            {"income_tax",    round2(tax)},
            {"electricity_duty", round2(duty)},
            {"fixed_charge",  round2(fixed)},
            {"meter_rent",    round2(meter)},
            {"total_bill",    round2(total)},
            {"range_low",     std::round(total * 0.95 / 10.0) * 10.0},
            {"range_high",    std::round(total * 1.05 / 10.0) * 10.0}
        };
        std::cout << out.dump() << std::endl;
        return 0;
    } catch (std::exception& e) {
        std::cout << "{\"error\":\"" << e.what() << "\"}" << std::endl;
        return 1;
    }
}