
#pragma once

namespace Config {

    // =====================================
    // WIFI ACCESS POINT
    // =====================================
    constexpr char WIFI_SSID[] = "ESP32_Bluetooth_Manager";
    constexpr char WIFI_PASSWORD[] = "BTManager32";

    constexpr uint8_t WIFI_CHANNEL = 6;
    constexpr uint8_t WIFI_MAX_CLIENTS = 4;

    // =====================================
    // BLUETOOTH
    // =====================================
    constexpr uint32_t BLE_SCAN_DURATION = 5;

    // =====================================
    // SERIAL
    // =====================================
    constexpr uint32_t SERIAL_BAUDRATE = 115200;

}
