// tips_calc.cpp — generates personalised saving tips
#include <iostream>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include "json.hpp"

using json = nlohmann::json;

struct Tip {
    std::string text;
    double units;
    double rupees;
};

int main() {
    try {
        json in;
        std::cin >> in;

        double ac_count = in.value("ac_count", 0.0);
        double ac_hours = in.value("ac_hours", 0.0);
        double ac_temp  = in.value("ac_temp", 24.0);
        double pump     = in.value("water_pump_hours", 0.0);
        const double RATE = 26.0;

        std::vector<Tip> tips;

        if (ac_count > 0 && ac_hours > 0) {
            // Tip 1: raise AC 1 degree (~6% savings)
            double u = ac_count * ac_hours * 30 * 1.5 * 0.06;
            char buf[200];
            snprintf(buf, 200, "Set AC to %.0f degrees instead of %.0f",
                     ac_temp + 1, ac_temp);
            tips.push_back({buf, std::round(u * 10) / 10, std::round(u * RATE)});

            // Tip 2: one less hour/day
            double cut = std::min(1.0, ac_hours);
            double u2 = ac_count * cut * 30 * 1.5;
            char buf2[200];
            snprintf(buf2, 200, "Run AC less per day (%.1f hrs vs %.1f hrs)",
                     ac_hours - cut, ac_hours);
            tips.push_back({buf2, std::round(u2 * 10) / 10, std::round(u2 * RATE)});
        }

        if (pump > 0) {
            double u3 = pump * 0.25 * 30 * 0.75;
            tips.push_back({"Reduce water pump by 15 min/day",
                            std::round(u3 * 10) / 10, std::round(u3 * RATE)});
        }

        // Always add fridge tip
        tips.push_back({"Set fridge to 4C and clean coils",
                        12.0, 12.0 * RATE});

        // Sort by savings (highest first), keep top 3
        std::sort(tips.begin(), tips.end(),
                  [](const Tip& a, const Tip& b){ return a.rupees > b.rupees; });
        if (tips.size() > 3) tips.resize(3);

        // Build output JSON
        double total_u = 0, total_rs = 0;
        json arr = json::array();
        for (auto& t : tips) {
            arr.push_back({{"tip_en", t.text},
                           {"save_units", t.units},
                           {"save_rs", t.rupees}});
            total_u += t.units;
            total_rs += t.rupees;
        }

        json out = {
            {"tips", arr},
            {"total_units_saved", std::round(total_u * 10) / 10},
            {"total_rs_saved", std::round(total_rs)}
        };
        std::cout << out.dump() << std::endl;
    } catch (std::exception& e) {
        std::cout << "{\"error\":\"" << e.what() << "\"}" << std::endl;
        return 1;
    }
    return 0;
}