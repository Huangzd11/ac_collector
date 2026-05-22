# 运行时配置目录

| 文件 | 说明 |
|------|------|
| `ac_config.json` | 运行配置（采集周期、MQTT 等） |
| `ac_config.json.example` | 配置模板 |

程序启动示例：

```bash
./spi-ac-cli -c conf/ac_config.json -p ac_power.json
```

`ac_config.json` 字段说明：

| 字段 | 说明 |
|------|------|
| `interval_sec` | 周期采集间隔（秒），默认 60；命令行 `--interval` 可覆盖 |
| `enabled` | 是否启用 MQTT |
| `periodic_report` | 周期采集成功后是否主动上报 |
| `broker` | MQTT 代理地址（如 `tcp://127.0.0.1:1883`） |
| `client_id` | 客户端 ID |
| `username` / `password` | 认证（空字符串表示无） |
| `qos` | 发布 QoS（0/1/2） |
| `publish_topic` | 周期主动上报主题 |
| `response_topic` | 查询应答发布主题 |
| `subscribe_topic` | 下发查询订阅主题 |

查询联调：

```bash
mosquitto_pub -t '/data/down/request/acSample' -m '{"data":{"allData":"1","devlist":[]}}'
mosquitto_sub -t '/data/up/response/acSample' -v
```

程序加载时会剥离 `//` 行注释（`tcp://` 不受影响）；仓库内 `ac_config.json` 请保持标准 JSON，字段说明见上表。
