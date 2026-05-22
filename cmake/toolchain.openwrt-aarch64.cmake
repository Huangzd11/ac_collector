# OpenWrt aarch64 交叉编译工具链（解压至项目 toolchain/ 目录）
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64-openwrt-linux)

set(TOOLCHAIN_ROOT "${CMAKE_CURRENT_LIST_DIR}/../toolchain/openwrt-gcc-8.3.0")
set(CMAKE_C_COMPILER   "${TOOLCHAIN_ROOT}/bin/aarch64-openwrt-linux-gcc")
set(CMAKE_CXX_COMPILER "${TOOLCHAIN_ROOT}/bin/aarch64-openwrt-linux-g++")

# OpenWrt 工具链 gcc 在 specs 中读取 STAGING_DIR；未设置时会打印警告并回退到 /usr/include
set(ENV{STAGING_DIR} "${TOOLCHAIN_ROOT}")

set(CMAKE_FIND_ROOT_PATH "${TOOLCHAIN_ROOT}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
