/**
 * @file main.cpp
 * @brief spi-ac-cli：周期采集 DI=0x0102，可选 MQTT 上报与查询应答
 */

#include <csignal>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>

#include <unistd.h>

#include "spi_ac/config_paths.hpp"
#include "spi_ac/console_log.hpp"
#include "spi_ac/energy.hpp"
#include "spi_ac/error.hpp"
#include "spi_ac/json_output.hpp"
#include "spi_ac/ac_config.hpp"
#include "spi_ac/mqtt_service.hpp"
#include "spi_ac/sampler.hpp"
#include "spi_ac/transport.hpp"

namespace {

using namespace spi_ac;

#define SPI_AC_LOG_INFO(log, msg) (log).log_info(__FILE__, __LINE__, (msg))
#define SPI_AC_LOG_WARN(log, msg) (log).log_warn(__FILE__, __LINE__, (msg))
#define SPI_AC_LOG_ERROR(log, msg) (log).log_error(__FILE__, __LINE__, (msg))

volatile bool g_stop = false;

void on_signal(int) { g_stop = true; }

struct CliOptions {
    std::string device{"/dev/spi-ac"};
    std::string power_path{kDefaultPowerPath};
    std::string config_path{};
    bool config_given{false};
    bool interval_given{false};
    std::string log_dir{"log"};
    int interval_sec{60};
    std::string output_path{};
    bool once{false};
    bool debug{false};
    bool json_full{false};
    int rx_offset{-1};
    MqttConfig mqtt{};
};

void print_usage(const char* prog) {
    std::cerr
        << "用法: " << prog << " [选项]\n"
        << "  默认周期采集 DI=0x0102 实时数据，累计电能并输出 JSON。\n"
        << "\n常用:\n"
        << "  -c FILE                   加载运行配置（周期、MQTT 等，见 conf/ac_config.json）\n"
        << "  -p FILE                   电能累计文件（默认 ac_power.json）\n"
        << "\n采集选项:\n"
        << "  --device /dev/spi-ac       SPI 设备路径\n"
        << "  --log-dir DIR              日志目录（spi-ac-YYYY-MM-DD.log）\n"
        << "  --no-log                   关闭文件日志\n"
        << "  --interval 60              采集周期（秒），覆盖配置文件中的 interval_sec\n"
        << "  --output FILE              JSON 仅写入该文件\n"
        << "  --once                     单次采集后退出\n"
        << "  --json-full                完整 JSON（默认精简：单行、省略近零字段）\n"
        << "  --debug                    SPI 十六进制调试\n"
        << "  --rx-offset -1|0|1         应答偏移\n"
        << "  -h, --help                 显示帮助\n"
        << "\n示例:\n"
        << "  " << prog << " -c conf/ac_config.json -p ac_power.json\n";
}

CliOptions parse_options(int argc, char** argv) {
    CliOptions opt;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if ((arg == "-c" || arg == "--config" || arg == "--mqtt-config") && i + 1 < argc) {
            opt.config_path  = argv[++i];
            opt.config_given = true;
        } else if ((arg == "-p" || arg == "--power") && i + 1 < argc) {
            opt.power_path = argv[++i];
        } else if (arg == "--device" && i + 1 < argc) {
            opt.device = argv[++i];
        } else if (arg == "--log-dir" && i + 1 < argc) {
            opt.log_dir = argv[++i];
        } else if (arg == "--no-log") {
            opt.log_dir.clear();
        } else if (arg == "--interval" && i + 1 < argc) {
            opt.interval_sec    = std::atoi(argv[++i]);
            opt.interval_given  = true;
        } else if (arg == "--output" && i + 1 < argc) {
            opt.output_path = argv[++i];
        } else if (arg == "--once") {
            opt.once = true;
        } else if (arg == "--json-full") {
            opt.json_full = true;
        } else if (arg == "--debug") {
            opt.debug = true;
        } else if (arg == "--rx-offset" && i + 1 < argc) {
            opt.rx_offset = std::atoi(argv[++i]);
        } else if (arg == "-h" || arg == "--help") {
            print_usage(argv[0]);
            std::exit(0);
        } else {
            std::cerr << "未知参数: " << arg << "\n";
            print_usage(argv[0]);
            std::exit(1);
        }
    }
    return opt;
}

bool emit_json_line(const std::string& json, const CliOptions& opt, ConsoleLog& log) {
    if (opt.output_path.empty()) {
        log.log_info(__FILE__, __LINE__, json);
        return true;
    }
    std::ofstream f(opt.output_path, std::ios::app);
    if (!f) {
        SPI_AC_LOG_ERROR(log, "无法写入: " + opt.output_path);
        return false;
    }
    f << json << '\n';
    if (!opt.log_dir.empty()) {
        log.log_info(__FILE__, __LINE__, json, false);
    }
    return true;
}

int tick_once(AcSampler& sampler, AcEnergyStore& store, const CliOptions& opt, ConsoleLog& log,
              AcMqttService* mqtt) {
    SPI_AC_LOG_INFO(log, "正在采集数据：");

    AcRealData real{};
    const AcError real_err = sampler.fetch_real(real);

    bool energy_saved = false;
    if (real_err == AcError::Ok) {
        store.accumulate(real);
        energy_saved = store.save();
        if (!energy_saved) {
            SPI_AC_LOG_WARN(log, "保存电能文件失败: " + opt.power_path);
        }
    } else {
        SPI_AC_LOG_WARN(log, "采集失败: " + std::string(to_string(real_err)));
    }

    JsonOutputOptions json_opts{};
    if (!opt.json_full) {
        json_opts.pretty    = false;
        json_opts.omit_zero = true;
    }
    const std::string json =
        tick_to_json(real, store.totals(), real_err, energy_saved, json_opts);
    if (!emit_json_line(json, opt, log)) {
        return 1;
    }

    if (mqtt && mqtt->is_connected()) {
        mqtt->update_snapshot(real, store.totals());
        if (opt.mqtt.periodic_report && real_err == AcError::Ok) {
            mqtt->publish_notify();
        }
    }
    return (real_err == AcError::Ok) ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc >= 2 && (std::string(argv[1]) == "-h" || std::string(argv[1]) == "--help")) {
        print_usage(argv[0]);
        return 0;
    }

    CliOptions opt = parse_options(argc, argv);
    if (opt.interval_sec < 1) {
        opt.interval_sec = 1;
    }

    ConsoleLog log(opt.log_dir);

    if (opt.config_given) {
        AcConfig ac_cfg;
        if (!load_ac_config(opt.config_path, ac_cfg)) {
            SPI_AC_LOG_ERROR(log, "无法加载配置: " + opt.config_path);
            return 1;
        }
        opt.mqtt = ac_cfg.mqtt;
        if (!opt.interval_given) {
            opt.interval_sec = ac_cfg.interval_sec;
        }
    }

    std::unique_ptr<AcMqttService> mqtt_svc;
    if (opt.mqtt.enabled) {
        mqtt_svc = std::make_unique<AcMqttService>(opt.mqtt, &log);
        if (!mqtt_svc->is_available()) {
            SPI_AC_LOG_ERROR(log, "MQTT 未编译进本程序，请重新交叉编译 spi-ac-cli");
            return 1;
        }
    }

    SpidevConfig dev_cfg{};
    dev_cfg.device_path = opt.device;

    auto transport = make_linux_transport(dev_cfg);
    if (!transport->open()) {
        SPI_AC_LOG_ERROR(log, "无法打开设备: " + dev_cfg.device_path);
        return 1;
    }

    SamplerConfig samp_cfg{};
    samp_cfg.debug_hex = opt.debug;
    samp_cfg.rx_offset = opt.rx_offset;
    AcSampler sampler(std::move(transport), samp_cfg);

    AcEnergyStore store(opt.power_path);
    store.load();

    AcMqttService* mqtt_ptr = mqtt_svc.get();

    const auto start_mqtt = [&]() -> bool {
        if (!mqtt_svc) {
            return true;
        }
        if (mqtt_svc->is_connected()) {
            return true;
        }
        if (!mqtt_svc->start()) {
            SPI_AC_LOG_ERROR(log, "MQTT 启动失败，请检查 " + opt.config_path + " 与 Broker");
            return false;
        }
        return true;
    };

    if (opt.once) {
        if (!start_mqtt()) {
            return 1;
        }
        const int rc = tick_once(sampler, store, opt, log, mqtt_ptr);
        if (mqtt_svc) {
            mqtt_svc->stop();
        }
        return rc;
    }

    std::signal(SIGINT, on_signal);
    std::signal(SIGTERM, on_signal);

    {
        std::ostringstream os;
        os << "spi-ac-cli 已启动，周期 " << opt.interval_sec << "s"
           << "，电能 " << opt.power_path;
        if (opt.mqtt.enabled) {
            os << "，MQTT 上报 " << opt.mqtt.publish_topic << "，应答 "
               << opt.mqtt.response_topic << "，订阅 " << opt.mqtt.subscribe_topic;
        } else {
            os << "，MQTT 未启用（需在 ac_config.json 中 enabled:true）";
        }
        os << "，按 Ctrl+C 退出";
        SPI_AC_LOG_INFO(log, os.str());
    }

    if (!start_mqtt()) {
        return 1;
    }

    while (!g_stop) {
        (void)tick_once(sampler, store, opt, log, mqtt_ptr);
        for (int s = 0; s < opt.interval_sec && !g_stop; ++s) {
            if (mqtt_ptr) {
                mqtt_ptr->loop_yield(200);
            }
            sleep(1);
        }
    }

    if (mqtt_svc) {
        mqtt_svc->stop();
    }
    SPI_AC_LOG_INFO(log, "spi-ac-cli 已停止");
    return 0;
}
