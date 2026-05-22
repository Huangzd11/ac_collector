#!/usr/bin/env bash
# 交叉编译 spi-ac-cli（OpenWrt aarch64）
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TC_TAR="/home/huangzd/openwrt-gcc-8.3.0.tar.gz"
TC_DIR="$ROOT/toolchain/openwrt-gcc-8.3.0"

if [[ ! -x "$TC_DIR/bin/aarch64-openwrt-linux-g++" ]]; then
  mkdir -p "$ROOT/toolchain"
  tar -xzf "$TC_TAR" -C "$ROOT/toolchain"
fi

# 与 cmake/toolchain.openwrt-aarch64.cmake 一致，抑制 OpenWrt gcc 的 STAGING_DIR 警告
export STAGING_DIR="$TC_DIR"

cmake -B "$ROOT/build-arm" -Wno-dev \
  -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/toolchain.openwrt-aarch64.cmake" \
  -DCMAKE_BUILD_TYPE=Release \
  -DSPI_AC_BUILD_TESTS=OFF \
  -DSPI_AC_ENABLE_MQTT=ON

cmake --build "$ROOT/build-arm" -j"$(nproc)"
echo "产物: $ROOT/build-arm/spi-ac-cli"
file "$ROOT/build-arm/spi-ac-cli"
# 确认 MQTT 已编入（应能看到 MQTTClient 相关符号）
if nm "$ROOT/build-arm/spi-ac-cli" 2>/dev/null | grep -q "MQTTClient_connect"; then
  echo "MQTT: 已静态编入 spi-ac-cli（无需网关安装 libpaho-mqtt3c）"
else
  echo "MQTT: 警告 - 未检测到 MQTT 符号，请检查构建日志" >&2
fi
