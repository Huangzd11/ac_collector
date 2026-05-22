#include "spi_ac/json_output.hpp"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace spi_ac {

namespace {

constexpr double kZeroEps = 1e-6;
constexpr const char* kPhase[] = {"A", "B", "C", "N"};
constexpr const char* kRateKeys[] = {"rate1", "rate2", "rate3", "rate4"};

int harmonic_order(int idx) { return (idx == 0) ? 0 : (idx + 1); }

bool any_float_significant(const float* vals, int n, const JsonOutputOptions& opts) {
    if (!opts.omit_zero) {
        return true;
    }
    for (int i = 0; i < n; ++i) {
        if (std::fabs(vals[i]) > kZeroEps) {
            return true;
        }
    }
    return false;
}

bool any_uint_significant(const uint32_t* vals, int n, const JsonOutputOptions& opts) {
    if (!opts.omit_zero) {
        return true;
    }
    for (int i = 0; i < n; ++i) {
        if (vals[i] != 0) {
            return true;
        }
    }
    return false;
}

void append_harmonics_flat(JsonWriter& w, const char* phase, const float har[21],
                           const char* prefix) {
    for (int i = 0; i < 21; ++i) {
        char key[32];
        const int order = harmonic_order(i);
        std::snprintf(key, sizeof(key), "%s_%s_h%d", phase, prefix, order);
        w.key_float_if_significant(key, har[i]);
    }
}

void write_phase_floats(JsonWriter& w, const char* const names[4], const float vals[4],
                        const JsonOutputOptions& opts) {
    for (int i = 0; i < 4; ++i) {
        if (opts.omit_zero) {
            w.key_float_if_significant(names[i], vals[i]);
        } else {
            w.key_float(names[i], vals[i]);
        }
    }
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

const AcPower* rate_ptr(const AcPowerRate& t, int idx) {
    switch (idx) {
        case 0: return &t.power_rate1;
        case 1: return &t.power_rate2;
        case 2: return &t.power_rate3;
        case 3: return &t.power_rate4;
        default: return &t.power_rate1;
    }
}

bool rate_has_significant_energy(const AcPower& p, const JsonOutputOptions& opts) {
    if (!opts.omit_zero) {
        return true;
    }
    for (int g = 0; g < 8; ++g) {
        const float* vals = power_group_ptr(p, g);
        if (any_float_significant(vals, 4, opts)) {
            return true;
        }
    }
    return false;
}

const char* mqtt_power_key(int rate_idx, int group, int phase) {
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
    std::snprintf(buf, sizeof(buf), "%s_rate%d", groups[group][phase], rate_idx + 1);
    return buf;
}

std::string host_timestamp_iso() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    struct tm local_tm {};
    localtime_r(&t, &local_tm);
    std::ostringstream os;
    os << std::put_time(&local_tm, "%Y-%m-%dT%H:%M:%S");
    return os.str();
}

}  // namespace

JsonWriter::JsonWriter(JsonOutputOptions opts) : opts_(opts) {}

bool JsonWriter::is_near_zero(double value) const {
    return opts_.omit_zero && std::fabs(value) <= kZeroEps;
}

void JsonWriter::comma() {
    if (!first_) {
        out_ += ',';
    }
    first_ = false;
}

void JsonWriter::newline_indent() {
    if (!opts_.pretty) {
        return;
    }
    out_ += '\n';
    for (int i = 0; i < depth_; ++i) {
        out_ += "  ";
    }
}

JsonWriter& JsonWriter::object_begin(const char* key) {
    comma();
    newline_indent();
    if (key) {
        out_ += '"';
        out_ += key;
        out_ += "\": ";
    }
    out_ += '{';
    first_ = true;
    ++depth_;
    return *this;
}

JsonWriter& JsonWriter::object_end() {
    --depth_;
    newline_indent();
    out_ += '}';
    first_ = false;
    return *this;
}

JsonWriter& JsonWriter::array_begin(const char* key) {
    comma();
    newline_indent();
    if (key) {
        out_ += '"';
        out_ += key;
        out_ += "\": ";
    }
    out_ += '[';
    first_ = true;
    return *this;
}

JsonWriter& JsonWriter::array_end() {
    newline_indent();
    out_ += ']';
    first_ = false;
    return *this;
}

JsonWriter& JsonWriter::key_raw(const char* key, const char* raw_value) {
    comma();
    newline_indent();
    out_ += '"';
    out_ += key;
    out_ += "\": ";
    out_ += raw_value;
    return *this;
}

JsonWriter& JsonWriter::key_string(const char* key, const std::string& value) {
    comma();
    newline_indent();
    out_ += '"';
    out_ += key;
    out_ += "\": \"";
    for (char c : value) {
        if (c == '"' || c == '\\') {
            out_ += '\\';
        }
        out_ += c;
    }
    out_ += '"';
    return *this;
}

JsonWriter& JsonWriter::key_hex(const char* key, uint32_t value) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "\"0x%08X\"", value);
    return key_raw(key, buf);
}

JsonWriter& JsonWriter::key_uint(const char* key, uint64_t value) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%llu", static_cast<unsigned long long>(value));
    return key_raw(key, buf);
}

JsonWriter& JsonWriter::key_int(const char* key, int64_t value) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%lld", static_cast<long long>(value));
    return key_raw(key, buf);
}

JsonWriter& JsonWriter::key_float(const char* key, double value, int precision) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.*f", precision, value);
    return key_raw(key, buf);
}

bool JsonWriter::key_float_if_significant(const char* key, double value, int precision) {
    if (is_near_zero(value)) {
        return false;
    }
    key_float(key, value, precision);
    return true;
}

bool JsonWriter::key_uint_if_significant(const char* key, uint64_t value) {
    if (opts_.omit_zero && value == 0) {
        return false;
    }
    key_uint(key, value);
    return true;
}

JsonWriter& JsonWriter::key_bool(const char* key, bool value) {
    return key_raw(key, value ? "true" : "false");
}

JsonWriter& JsonWriter::value_uint(uint64_t value) {
    comma();
    newline_indent();
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%llu", static_cast<unsigned long long>(value));
    out_ += buf;
    return *this;
}

JsonWriter& JsonWriter::value_string(const char* value) {
    comma();
    newline_indent();
    out_ += '"';
    out_ += value;
    out_ += '"';
    return *this;
}

void append_real_data_json(JsonWriter& w, const AcRealData& d, bool include_di,
                           JsonOutputOptions opts) {
    if (include_di) {
        w.key_raw("di", "\"0x0102\"");
    }

    w.object_begin("meta");
    w.key_hex("head", d.head);
    w.key_uint("sn", d.sn);
    w.key_hex("state", d.state);
    w.key_hex("end", d.end);
    w.object_end();

    w.object_begin("analog");
    w.key_float("freq_hz", d.freq);

    static const char* vol_names[] = {"A_vol", "B_vol", "C_vol", "N_vol"};
    write_phase_floats(w, vol_names, d.vol, opts);

    static const char* cur_names[] = {"A_cur", "B_cur", "C_cur", "N_cur"};
    write_phase_floats(w, cur_names, d.cur, opts);

    static const char* pwat_names[] = {"A_pwat", "B_pwat", "C_pwat", "N_pwat"};
    write_phase_floats(w, pwat_names, d.pwr_p, opts);

    static const char* qvar_names[] = {"A_qvar", "B_qvar", "C_qvar", "N_qvar"};
    write_phase_floats(w, qvar_names, d.pwr_q, opts);

    static const char* sva_names[] = {"A_sva", "B_sva", "C_sva", "N_sva"};
    write_phase_floats(w, sva_names, d.pwr_s, opts);

    static const char* pwrf_names[] = {"A_pwrf", "B_pwrf", "C_pwrf", "N_pwrf"};
    write_phase_floats(w, pwrf_names, d.pwr_f, opts);

    static const char* vol_angle[] = {"A_vol_angle", "B_vol_angle", "C_vol_angle"};
    for (int i = 0; i < 3; ++i) {
        if (opts.omit_zero) {
            w.key_float_if_significant(vol_angle[i], d.angle_vol[i]);
        } else {
            w.key_float(vol_angle[i], d.angle_vol[i]);
        }
    }

    static const char* cur_angle[] = {"A_cur_angle", "B_cur_angle", "C_cur_angle"};
    for (int i = 0; i < 3; ++i) {
        if (opts.omit_zero) {
            w.key_float_if_significant(cur_angle[i], d.angle_cur[i]);
        } else {
            w.key_float(cur_angle[i], d.angle_cur[i]);
        }
    }

    static const char* vol_thd[] = {"A_vol_thd", "B_vol_thd", "C_vol_thd"};
    for (int i = 0; i < 3; ++i) {
        if (opts.omit_zero) {
            w.key_float_if_significant(vol_thd[i], d.thd_vol[i]);
        } else {
            w.key_float(vol_thd[i], d.thd_vol[i]);
        }
    }

    static const char* cur_thd[] = {"A_cur_thd", "B_cur_thd", "C_cur_thd"};
    for (int i = 0; i < 3; ++i) {
        if (opts.omit_zero) {
            w.key_float_if_significant(cur_thd[i], d.thd_cur[i]);
        } else {
            w.key_float(cur_thd[i], d.thd_cur[i]);
        }
    }

    static const char* vol_h1[] = {"A_vol_h1", "B_vol_h1", "C_vol_h1"};
    for (int i = 0; i < 3; ++i) {
        if (opts.omit_zero) {
            w.key_float_if_significant(vol_h1[i], d.volt_fund[i]);
        } else {
            w.key_float(vol_h1[i], d.volt_fund[i]);
        }
    }

    static const char* cur_h1[] = {"A_cur_h1", "B_cur_h1", "C_cur_h1"};
    for (int i = 0; i < 3; ++i) {
        if (opts.omit_zero) {
            w.key_float_if_significant(cur_h1[i], d.curr_fund[i]);
        } else {
            w.key_float(cur_h1[i], d.curr_fund[i]);
        }
    }
    w.object_end();

    struct PulseGroup {
        const char* name;
        const uint32_t* vals;
    };
    const PulseGroup pulse_groups[] = {
        {"p_pos", d.p_pos}, {"p_neg", d.p_neg}, {"q_pos", d.q_pos}, {"q_neg", d.q_neg},
        {"q1", d.q1},       {"q2", d.q2},       {"q3", d.q3},       {"q4", d.q4},
    };
    bool any_pulse = false;
    for (const auto& g : pulse_groups) {
        if (any_uint_significant(g.vals, 4, opts)) {
            any_pulse = true;
            break;
        }
    }
    if (any_pulse) {
        w.object_begin("pulses");
        for (const auto& g : pulse_groups) {
            if (!any_uint_significant(g.vals, 4, opts)) {
                continue;
            }
            w.object_begin(g.name);
            for (int i = 0; i < 4; ++i) {
                w.key_uint_if_significant(kPhase[i], g.vals[i]);
            }
            w.object_end();
        }
        w.object_end();
    }

    static const char* phases[] = {"A", "B", "C"};
    bool any_harmonic = false;
    for (int p = 0; p < 3; ++p) {
        if (any_float_significant(d.har_vol[p], 21, opts) ||
            any_float_significant(d.har_cur[p], 21, opts)) {
            any_harmonic = true;
            break;
        }
    }
    if (any_harmonic) {
        w.object_begin("harmonics");
        for (int p = 0; p < 3; ++p) {
            const bool phase_has =
                any_float_significant(d.har_vol[p], 21, opts) ||
                any_float_significant(d.har_cur[p], 21, opts);
            if (!phase_has) {
                continue;
            }
            w.object_begin(phases[p]);
            if (any_float_significant(d.har_vol[p], 21, opts)) {
                w.object_begin("voltage");
                append_harmonics_flat(w, phases[p], d.har_vol[p], "vol");
                w.object_end();
            }
            if (any_float_significant(d.har_cur[p], 21, opts)) {
                w.object_begin("current");
                append_harmonics_flat(w, phases[p], d.har_cur[p], "cur");
                w.object_end();
            }
            w.object_end();
        }
        w.object_end();
    }
}

std::string real_data_to_json(const AcRealData& d) {
    JsonWriter w;
    w.object_begin();
    append_real_data_json(w, d);
    w.object_end();
    return w.str();
}

void append_power_rate_json(JsonWriter& w, const AcPowerRate& totals, JsonOutputOptions opts) {
    for (int r = 0; r < 4; ++r) {
        const AcPower& p = *rate_ptr(totals, r);
        if (!rate_has_significant_energy(p, opts)) {
            continue;
        }
        w.object_begin(kRateKeys[r]);
        for (int g = 0; g < 8; ++g) {
            const float* vals = power_group_ptr(p, g);
            if (!any_float_significant(vals, 4, opts)) {
                continue;
            }
            for (int ph = 0; ph < 4; ++ph) {
                if (opts.omit_zero) {
                    w.key_float_if_significant(mqtt_power_key(r, g, ph), vals[ph]);
                } else {
                    w.key_float(mqtt_power_key(r, g, ph), vals[ph]);
                }
            }
        }
        w.object_end();
    }
}

std::string power_rate_to_json(const AcPowerRate& totals) {
    JsonWriter w;
    w.object_begin();
    append_power_rate_json(w, totals);
    w.object_end();
    return w.str();
}

std::string tick_to_json(const AcRealData& real, const AcPowerRate& totals, AcError real_err,
                         bool energy_saved, JsonOutputOptions opts) {
    JsonWriter w(opts);
    w.object_begin();
    w.key_string("host_time", host_timestamp_iso());
    w.key_string("real_err", to_string(real_err));
    w.key_bool("energy_saved", energy_saved);
    if (real_err == AcError::Ok) {
        w.object_begin("realtime");
        append_real_data_json(w, real, true, opts);
        w.object_end();
    }
    if (energy_saved) {
        JsonOutputOptions energy_opts = opts;
        bool any_rate = false;
        for (int r = 0; r < 4; ++r) {
            if (rate_has_significant_energy(*rate_ptr(totals, r), energy_opts)) {
                any_rate = true;
                break;
            }
        }
        if (any_rate) {
            w.object_begin("energy_totals");
            append_power_rate_json(w, totals, opts);
            w.object_end();
        }
    }
    w.object_end();
    return w.str();
}

}  // namespace spi_ac
