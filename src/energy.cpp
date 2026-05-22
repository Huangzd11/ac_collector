#include "spi_ac/energy.hpp"

#include <ctime>
#include <fstream>
#include <sstream>

namespace spi_ac {

namespace {

constexpr const char* kRateKeys[] = {"rate1", "rate2", "rate3", "rate4"};

/** 与 ac_app/task_mqtt.h 中电能 JSON 键名一致 */
const char* power_field_name(int rate_idx, int group, int phase) {
    static const char* groups[][4] = {
        {"A_wat_pos", "B_wat_pos", "C_wat_pos", "N_wat_pos"},
        {"A_wat_neg", "B_wat_neg", "C_wat_neg", "N_wat_neg"},
        {"A_var_pos", "B_var_pos", "C_var_pos", "N_var_pos"},
        {"A_var_neg", "B_var_neg", "C_var_neg", "N_var_neg"},
        {"A_var_q1", "B_var_q1", "C_var_q1", "N_var_q1"},
        {"A_var_q2", "B_var_q2", "C_var_q2", "N_var_q2"},
        {"A_var_q3", "B_var_q3", "C_var_q3", "N_var_q3"},
        {"A_var_q4", "B_var_q4", "C_var_q4", "N_var_q4"},
    };
    static char buf[48];
    const int r = rate_idx + 1;
    snprintf(buf, sizeof(buf), "%s_rate%d", groups[group][phase], r);
    return buf;
}

const float* power_group_ptr(const AcPower& p, int group) {
    switch (group) {
        case 0: return p.p_pos;
        case 1: return p.p_neg;
        case 2: return p.q_pos;
        case 3: return p.q_neg;
        case 4: return p.q1;
        case 5: return p.q2;
        case 6: return p.q3;
        case 7: return p.q4;
        default: return p.p_pos;
    }
}

AcPower* mutable_rate(AcPowerRate& totals, int rate_idx) {
    switch (rate_idx) {
        case 0: return &totals.power_rate1;
        case 1: return &totals.power_rate2;
        case 2: return &totals.power_rate3;
        case 3: return &totals.power_rate4;
        default: return &totals.power_rate1;
    }
}

std::string trim(const std::string& s) {
    std::size_t b = s.find_first_not_of(" \t\r\n\"");
    std::size_t e = s.find_last_not_of(" \t\r\n\",");
    if (b == std::string::npos) {
        return {};
    }
    return s.substr(b, e - b + 1);
}

}  // namespace

AcPower pulses_to_power(const uint32_t* pulses, int count, uint32_t pulse_const) {
    AcPower out{};
    float* dst = reinterpret_cast<float*>(&out);
    const int n = count < 32 ? count : 32;
    for (int i = 0; i < n; ++i) {
        dst[i] = static_cast<float>(pulses[i]) / static_cast<float>(pulse_const);
    }
    return out;
}

int AcEnergyStore::hour_to_rate_index(int hour, const AcRateConfig& rates) {
    const uint8_t* slots[] = {rates.rate1, rates.rate2, rates.rate3, rates.rate4};
    for (int i = 0; i < 4; ++i) {
        if (hour >= slots[i][0] && hour <= slots[i][1]) {
            return i;
        }
    }
    return -1;
}

AcEnergyStore::AcEnergyStore(std::string json_path, AcRateConfig rates, uint32_t pulse_const)
    : json_path_(std::move(json_path)), rates_(rates), pulse_const_(pulse_const) {
    load();
}

void AcEnergyStore::accumulate(const AcRealData& real) {
    const std::time_t now = std::time(nullptr);
    struct tm local_tm {};
    localtime_r(&now, &local_tm);
    const int rate_idx = hour_to_rate_index(local_tm.tm_hour, rates_);
    if (rate_idx < 0) {
        return;
    }

    const auto* pulses = reinterpret_cast<const uint32_t*>(&real.p_pos[0]);
    const AcPower delta = pulses_to_power(pulses, 32, pulse_const_);
    AcPower* slot = mutable_rate(totals_, rate_idx);

    for (int g = 0; g < 8; ++g) {
        const float* src = power_group_ptr(delta, g);
        float* dst       = const_cast<float*>(power_group_ptr(*slot, g));
        for (int p = 0; p < 4; ++p) {
            dst[p] += src[p];
        }
    }
}

bool AcEnergyStore::save() const {
    std::ostringstream os;
    os << "{\n";
    for (int r = 0; r < 4; ++r) {
        const AcPower& p = *mutable_rate(const_cast<AcPowerRate&>(totals_), r);
        os << "  \"" << kRateKeys[r] << "\": {\n";
        for (int g = 0; g < 8; ++g) {
            const float* vals = power_group_ptr(p, g);
            for (int ph = 0; ph < 4; ++ph) {
                os << "    \"" << power_field_name(r, g, ph) << "\": \""
                   << vals[ph] << "\"";
                if (!(r == 3 && g == 7 && ph == 3)) {
                    os << ",\n";
                } else {
                    os << "\n";
                }
            }
        }
        os << "  }";
        if (r < 3) {
            os << ",\n";
        } else {
            os << "\n";
        }
    }
    os << "}\n";

    std::ofstream f(json_path_, std::ios::trunc);
    if (!f) {
        return false;
    }
    f << os.str();
    return true;
}

bool AcEnergyStore::load() {
    std::ifstream f(json_path_);
    if (!f) {
        return false;
    }

    std::string content((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());

    for (int r = 0; r < 4; ++r) {
        AcPower& p = *mutable_rate(totals_, r);
        for (int g = 0; g < 8; ++g) {
            float* vals = const_cast<float*>(power_group_ptr(p, g));
            for (int ph = 0; ph < 4; ++ph) {
                const std::string key = power_field_name(r, g, ph);
                const std::string quoted = "\"" + key + "\"";
                const auto pos = content.find(quoted);
                if (pos == std::string::npos) {
                    continue;
                }
                const auto colon = content.find(':', pos);
                const auto q1    = content.find('"', colon + 1);
                const auto q2    = content.find('"', q1 + 1);
                if (colon == std::string::npos || q1 == std::string::npos || q2 == std::string::npos) {
                    continue;
                }
                vals[ph] = std::stof(trim(content.substr(q1 + 1, q2 - q1 - 1)));
            }
        }
    }
    return true;
}

}  // namespace spi_ac
