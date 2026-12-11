cmake_minimum_required(VERSION 3.19)
project(qtMQTT LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Charts)

qt_standard_project_setup()

# Opcao para habilitar TLS/OpenSSL apenas se o broker exigir porta segura (8883)
option(MQTT_ENABLE_SSL "Habilita TLS/OpenSSL no cliente Paho MQTT" OFF)

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/external/paho.mqtt.cpp/CMakeLists.txt"
   OR NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/external/paho.mqtt.cpp/externals/paho.mqtt.c/CMakeLists.txt")
    message(FATAL_ERROR
        "Submodulos do Paho MQTT nao encontrados em external/paho.mqtt.cpp. "
        "Execute: git submodule update --init --recursive")
endif()

# Compilar as bibliotecas Paho C e C++ de forma estatica (evita problemas de DLL no Windows/MinGW)
set(PAHO_WITH_MQTT_C ON CACHE BOOL "" FORCE)
set(PAHO_WITH_SSL ${MQTT_ENABLE_SSL} CACHE BOOL "" FORCE)
set(PAHO_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(PAHO_BUILD_STATIC ON CACHE BOOL "" FORCE)

# Desabilitar exemplos, testes e empacotamento das bibliotecas externas
set(PAHO_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(PAHO_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(PAHO_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(PAHO_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(PAHO_ENABLE_CPACK OFF CACHE BOOL "" FORCE)

add_subdirectory(external/paho.mqtt.cpp)

qt_add_executable(qtMQTT
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    mqttclient.cpp
    mqttclient.h
    sensordata.cpp
    sensordata.h
)

target_link_libraries(qtMQTT
    PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::Charts
    PahoMqttCpp::paho-mqttpp3
)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/certs/mosquitto.org.crt")
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/certs/mosquitto.org.crt"
        "${CMAKE_CURRENT_BINARY_DIR}/mosquitto.org.crt"
        COPYONLY
    )
endif()

install(TARGETS qtMQTT
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET qtMQTT
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
