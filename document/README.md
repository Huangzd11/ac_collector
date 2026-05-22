# spi-ac 交流模拟量采集

## 构建（本机开发 + 测试）

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## 交叉编译（OpenWrt aarch64）

```bash
./scripts/build-arm.sh
```

## CLI 用法

`spi-ac-cli` 默认 **周期采集 DI=0x0102** 实时数据，累计电能并输出 JSON。

```bash
# 默认仅采集（不上报 MQTT）；启用 MQTT 需 -c
./build/spi-ac-cli -p ac_power.json
./build/spi-ac-cli -c conf/ac_config.json -p ac_power.json

# 单次采集
./build/spi-ac-cli --once
./build/spi-ac-cli --once --json-full      # 完整 JSON（默认已精简输出）
./build/spi-ac-cli --once --debug          # SPI 十六进制到 stderr（不进日期日志）

# 日志：默认 log/spi-ac-YYYY-MM-DD.log，与控制台同格式同步
# 示例：[2026-05-22 10:01:35] [main.cpp:235] [INFO] spi-ac-cli 已启动
./build/spi-ac-cli --log-dir /var/log/spi-ac
./build/spi-ac-cli --no-log                # 关闭文件日志

# 周期采集 + 独立 JSON Lines（jsonl 为纯 JSON；日志文件仍带 INFO 前缀）
./build/spi-ac-cli --interval 60 --output /var/log/spi-ac.jsonl --power ./ac_power.json

# 编辑 conf/ac_config.json 后启动（周期 interval_sec、MQTT 等）
cp conf/ac_config.json.example conf/ac_config.json
./build/spi-ac-cli -c conf/ac_config.json -p ac_power.json
```

网关联调见 [联调指南.md](联调指南.md)。网关现场部署与日常运行见 [网关程序使用说明.md](网关程序使用说明.md)。

JSON 结构概要：

| 段 | 内容 |
|----|------|
| `host_time` / `real_err` | 主机时间戳与采集结果 |
| `realtime.meta` | head / sn / state |
| `realtime.analog` | freq_hz、A_vol、功率、相角、THD、基波等 |
| `realtime.pulses` | p_pos / p_neg / q1~q4 各相脉冲 |
| `realtime.harmonics` | 三相谐波 h0、h2…h21 |
| `energy_totals` | 四费率累计电能 |

## 库接口

头文件位于 `include/spi_ac/`，静态库目标 `spi_ac`。
