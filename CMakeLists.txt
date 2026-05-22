cmake_minimum_required(VERSION 3.16)
project(spi-ac VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# 供 clangd / C++ IntelliSense 解析头文件与宏（生成 build/compile_commands.json）
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(SPI_AC_BUILD_TESTS "构建 GoogleTest 单元测试" ON)
option(SPI_AC_BUILD_CLI "构建 spi-ac-cli" ON)
option(SPI_AC_ENABLE_MQTT "启用 MQTT（Paho MQTT C）" ON)

set(SPI_AC_LIB_SOURCES
    src/crc.cpp
    src/time.cpp
    src/protocol.cpp
    src/sampler.cpp
    src/energy.cpp
    src/json_output.cpp
    src/console_log.cpp
    src/ac_config.cpp
    src/mqtt_data_map.cpp
    src/mqtt_payload.cpp
    src/transport/mock_spi.cpp
    src/transport/linux_spidev.cpp
)

if(SPI_AC_ENABLE_MQTT)
    list(APPEND SPI_AC_LIB_SOURCES src/mqtt_service.cpp)
endif()

add_library(spi_ac STATIC ${SPI_AC_LIB_SOURCES})

target_include_directories(spi_ac
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_options(spi_ac PRIVATE -Wall -Wextra)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_link_libraries(spi_ac PUBLIC pthread)
endif()

if(SPI_AC_ENABLE_MQTT)
    set(SPI_AC_USE_FETCH_PAHO FALSE)

    # 交叉编译：内嵌静态 paho，不依赖网关上的 libpaho-mqtt3c.so
    if(CMAKE_CROSSCOMPILING)
        set(SPI_AC_USE_FETCH_PAHO TRUE)
    else()
        find_path(SPI_AC_PAHO_INCLUDE NAMES MQTTClient.h)
        find_library(SPI_AC_PAHO_LIB NAMES paho-mqtt3c paho-mqtt3c-static)
        if(SPI_AC_PAHO_INCLUDE AND SPI_AC_PAHO_LIB)
            message(STATUS "MQTT: 使用系统 libpaho-mqtt3c")
        else()
            set(SPI_AC_USE_FETCH_PAHO TRUE)
        endif()
    endif()

    if(SPI_AC_USE_FETCH_PAHO)
        include(FetchContent)
        FetchContent_Declare(
            paho_mqtt_c
            GIT_REPOSITORY https://github.com/eclipse/paho.mqtt.c.git
            GIT_TAG v1.3.13
            GIT_SHALLOW TRUE
        )
        set(PAHO_BUILD_STATIC TRUE CACHE BOOL "" FORCE)
        set(PAHO_WITH_SSL FALSE CACHE BOOL "" FORCE)
        set(PAHO_ENABLE_TESTING FALSE CACHE BOOL "" FORCE)
        set(PAHO_BUILD_EXAMPLES FALSE CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(paho_mqtt_c)
        set(SPI_AC_PAHO_INCLUDE "${paho_mqtt_c_SOURCE_DIR}/src")
        if(TARGET paho-mqtt3c-static)
            set(SPI_AC_PAHO_LIB paho-mqtt3c-static)
        elseif(TARGET paho-mqtt3c)
            set(SPI_AC_PAHO_LIB paho-mqtt3c)
        endif()
        if(CMAKE_CROSSCOMPILING)
            message(STATUS "MQTT: 交叉编译内嵌静态 paho.mqtt.c")
        else()
            message(STATUS "MQTT: 使用 FetchContent paho.mqtt.c")
        endif()
    endif()

    if(SPI_AC_PAHO_INCLUDE AND SPI_AC_PAHO_LIB)
        target_compile_definitions(spi_ac PUBLIC SPI_AC_HAVE_PAHO_MQTT=1)
        target_include_directories(spi_ac PRIVATE "${SPI_AC_PAHO_INCLUDE}")
        target_link_libraries(spi_ac PUBLIC "${SPI_AC_PAHO_LIB}")
    else()
        message(WARNING "MQTT 已启用但未找到 Paho 库，mqtt_service 将不可用")
    endif()
endif()

# 交叉编译时默认不构建测试（需本机 gtest）
if(CMAKE_CROSSCOMPILING)
    set(SPI_AC_BUILD_TESTS OFF CACHE BOOL "交叉编译关闭测试" FORCE)
endif()

if(SPI_AC_BUILD_TESTS)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    enable_testing()
    add_executable(spi_ac_tests
        tests/test_crc.cpp
        tests/test_protocol.cpp
        tests/test_protocol_crc.cpp
        tests/test_sampler.cpp
        tests/test_energy.cpp
        tests/test_json_output.cpp
        tests/test_mqtt_payload.cpp
        tests/test_ac_config.cpp
        tests/test_console_log.cpp
    )
    target_link_libraries(spi_ac_tests PRIVATE spi_ac GTest::gtest_main)
    target_include_directories(spi_ac_tests PRIVATE tests)
    include(GoogleTest)
    gtest_discover_tests(spi_ac_tests)
endif()

if(SPI_AC_BUILD_CLI)
    add_executable(spi-ac-cli apps/spi-ac-cli/main.cpp)
    target_link_libraries(spi-ac-cli PRIVATE spi_ac)
endif()

