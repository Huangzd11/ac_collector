#include "spi_ac/mqtt_data_map.hpp"

#include <cstdio>

namespace spi_ac {

namespace {

void add_float(std::vector<MqttPoint>& out, const char* name, float v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.3f", static_cast<double>(v));
    out.push_back({name, buf});
}

void add_phase_floats(std::vector<MqttPoint>& out, const char* names[4], const float vals[4]) {
    for (int i = 0; i < 4; ++i) {
        add_float(out, names[i], vals[i]);
    }
}

void add_harmonics(std::vector<MqttPoint>& out, const char* phase, const float har[21],
                   const char* prefix) {
    for (int i = 0; i < 21; ++i) {
        const int order = (i == 0) ? 0 : (i + 1);
        char name[32];
        std::snprintf(name, sizeof(name), "%s_%s_h%d", phase, prefix, order);
        add_float(out, name, har[i]);
    }
}

void add_rate_power(std::vector<MqttPoint>& out, const AcPower& p, int rate_idx) {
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
    const float* ptrs[] = {p.p_pos, p.p_neg, p.q_pos, p.q_neg, p.q1, p.q2, p.q3, p.q4};
    for (int g = 0; g < 8; ++g) {
        for (int ph = 0; ph < 4; ++ph) {
            char name[48];
            std::snprintf(name, sizeof(name), "%s_rate%d", groups[g][ph], rate_idx);
            add_float(out, name, ptrs[g][ph]);
        }
    }
}

const AcPower* rate_ptr(const AcPowerRate& t, int idx) {
    switch (idx) {
        case 0: return &t.power_rate1;
        case 1: return &t.power_rate2;
        case 2: return &t.power_rate3;
        case 3: return &t.power_rate4;
        default: return &t.power_rate1;
    }
}

}  // namespace

std::vector<MqttPoint> build_mqtt_points(const AcRealData& real, const AcPowerRate& totals) {
    std::vector<MqttPoint> out;
    out.reserve(400);

    add_float(out, "freq_hz", real.freq);

    static const char* vol_names[] = {"A_vol", "B_vol", "C_vol", "N_vol"};
    add_phase_floats(out, vol_names, real.vol);

    static const char* cur_names[] = {"A_cur", "B_cur", "C_cur", "N_cur"};
    add_phase_floats(out, cur_names, real.cur);

    static const char* pwat_names[] = {"A_pwat", "B_pwat", "C_pwat", "N_pwat"};
    add_phase_floats(out, pwat_names, real.pwr_p);

    static const char* qvar_names[] = {"A_qvar", "B_qvar", "C_qvar", "N_qvar"};
    add_phase_floats(out, qvar_names, real.pwr_q);

    static const char* sva_names[] = {"A_sva", "B_sva", "C_sva", "N_sva"};
    add_phase_floats(out, sva_names, real.pwr_s);

    static const char* pwrf_names[] = {"A_pwrf", "B_pwrf", "C_pwrf", "N_pwrf"};
    add_phase_floats(out, pwrf_names, real.pwr_f);

    static const char* vol_angle[] = {"A_vol_angle", "B_vol_angle", "C_vol_angle"};
    for (int i = 0; i < 3; ++i) {
        add_float(out, vol_angle[i], real.angle_vol[i]);
    }

    static const char* cur_angle[] = {"A_cur_angle", "B_cur_angle", "C_cur_angle"};
    for (int i = 0; i < 3; ++i) {
        add_float(out, cur_angle[i], real.angle_cur[i]);
    }

    static const char* vol_thd[] = {"A_vol_thd", "B_vol_thd", "C_vol_thd"};
    for (int i = 0; i < 3; ++i) {
        add_float(out, vol_thd[i], real.thd_vol[i]);
    }

    static const char* cur_thd[] = {"A_cur_thd", "B_cur_thd", "C_cur_thd"};
    for (int i = 0; i < 3; ++i) {
        add_float(out, cur_thd[i], real.thd_cur[i]);
    }

    static const char* vol_h1[] = {"A_vol_h1", "B_vol_h1", "C_vol_h1"};
    for (int i = 0; i < 3; ++i) {
        add_float(out, vol_h1[i], real.volt_fund[i]);
    }

    static const char* cur_h1[] = {"A_cur_h1", "B_cur_h1", "C_cur_h1"};
    for (int i = 0; i < 3; ++i) {
        add_float(out, cur_h1[i], real.curr_fund[i]);
    }

    for (int r = 0; r < 4; ++r) {
        add_rate_power(out, *rate_ptr(totals, r), r + 1);
    }

    static const char* phases[] = {"A", "B", "C"};
    for (int p = 0; p < 3; ++p) {
        add_harmonics(out, phases[p], real.har_vol[p], "vol");
        add_harmonics(out, phases[p], real.har_cur[p], "cur");
    }

    return out;
}

std::unordered_map<std::string, std::string> mqtt_points_map(const AcRealData& real,
                                                             const AcPowerRate& totals) {
    std::unordered_map<std::string, std::string> m;
    for (const auto& pt : build_mqtt_points(real, totals)) {
        m[pt.name] = pt.value;
    }
    return m;
}

}  // namespace spi_ac
