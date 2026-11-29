
#pragma once

#include <Arduino.h>
#include <NimBLEDevice.h>

namespace BluetoothManager {

    enum class ScanState : uint8_t {
        IDLE,
        SCANNING,
        COMPLETED,
        ERROR
    };

    enum class DeviceType : uint8_t {
        BLE,
        BLUETOOTH_CLASSIC,
    };

    struct DeviceInfo {
        String name;
        String address;
        String uuid;
        int rssi;
        DeviceType type;
    };

    inline NimBLEScan* scanner = nullptr;
    inline ScanState state = ScanState::IDLE;

    // =========================================
    // INFORMACION DEL DISPOSITIVO
    // =========================================

    inline String getDeviceName(const NimBLEAdvertisedDevice* device) {

        if (device->haveName()) {
            return String(device->getName().c_str());
        }

        const auto& payload = device->getPayload();
        const uint8_t* data = payload.data();
        size_t length = payload.size();

        for (size_t pos = 0; pos < length;) {

            uint8_t fieldLength = data[pos];

            if (fieldLength == 0 || pos + fieldLength >= length) {
                break;
            }

            uint8_t type = data[pos + 1];

            if (type == 0x08 || type == 0x09) {

                String name;

                for (size_t i = 0; i < fieldLength - 1; i++) {

                    char c = static_cast<char>(data[pos + 2 + i]);

                    if (c >= 32 && c <= 126) {
                        name += c;
                    }
                }

                if (!name.isEmpty()) {
                    return name;
                }
            }

            pos += fieldLength + 1;
        }

        return "Sin nombre";
    }

    inline const char* getDeviceType(DeviceType type) {
        switch (type) {
            case DeviceType::BLE:
                return "BLE";

            case DeviceType::BLUETOOTH_CLASSIC:
                return "Bluetooth Classic";

            case DeviceType::WIFI:
                return "WiFi";

            default:
                return "Unknown";
        }
    }

    inline DeviceInfo getDeviceInfo(
        const NimBLEAdvertisedDevice* device
    ) {

        DeviceInfo info;

        info.name = getDeviceName(device);
        info.address = device->getAddress().toString().c_str();
        info.uuid = device->haveServiceUUID()
            ? device->getServiceUUID().toString().c_str()
            : "Sin UUID";

        info.rssi = device->getRSSI();
        info.type = DeviceType::BLE;

        return info;
    }

    // =========================================
    // INFORMACION DEL PAYLOAD BLE
    // =========================================

    inline void printAdvertisementData(
        const NimBLEAdvertisedDevice* device
    ) {

        const auto& payload = device->getPayload();
        const uint8_t* data = payload.data();
        size_t length = payload.size();

        for (size_t pos = 0; pos < length;) {

            uint8_t fieldLength = data[pos];

            if (fieldLength == 0 || pos + fieldLength >= length) {
                break;
            }

            uint8_t type = data[pos + 1];
            const uint8_t* field = &data[pos + 2];
            size_t fieldSize = fieldLength - 1;

            switch (type) {

                case 0x01:
                    if (fieldSize >= 1) {
                        Serial.printf("[BLE] Flags: 0x%02X\n", field[0]);
                    }
                    break;

                case 0x08:
                case 0x09:
                    Serial.printf(
                        "[BLE] Nombre anunciado: %.*s\n",
                        (int)fieldSize,
                        (const char*)field
                    );
                    break;

                case 0x0A:
                    if (fieldSize >= 1) {
                        Serial.printf(
                            "[BLE] TX Power: %d dBm\n",
                            (int8_t)field[0]
                        );
                    }
                    break;

                case 0x16:
                    if (fieldSize >= 2) {

                        Serial.printf(
                            "[BLE] Service UUID: %02X%02X\n",
                            field[1],
                            field[0]
                        );

                        Serial.print("[BLE] Service Data: ");

                        for (size_t i = 2; i < fieldSize; i++) {
                            Serial.printf("%02X ", field[i]);
                        }

                        Serial.println();
                    }
                    break;

                case 0xFF:
                    if (fieldSize >= 2) {

                        Serial.printf(
                            "[BLE] Manufacturer ID: 0x%02X%02X\n",
                            field[1],
                            field[0]
                        );

                        Serial.print("[BLE] Manufacturer Data: ");

                        for (size_t i = 2; i < fieldSize; i++) {
                            Serial.printf("%02X ", field[i]);
                        }

                        Serial.println();
                    }
                    break;

                default:
                    Serial.printf(
                        "[BLE] AD Type: 0x%02X | Bytes: %u\n",
                        type,
                        (unsigned)fieldSize
                    );
                    break;
            }

            pos += fieldLength + 1;
        }
    }

    // =========================================
    // MOSTRAR DISPOSITIVO
    // =========================================

    inline void printDeviceInfo(
        const NimBLEAdvertisedDevice* device,
        bool showPayload = false
    ) {

        DeviceInfo info = getDeviceInfo(device);

        Serial.printf("[BLE] MAC: %s\n", info.address.c_str());
        Serial.printf("[BLE] Nombre: %s\n", info.name.c_str());
        Serial.printf("[BLE] RSSI: %d dBm\n", info.rssi);
        Serial.printf("[BLE] UUID: %s\n", info.uuid.c_str());

        if (showPayload) {

            Serial.print("[BLE] Payload HEX: ");

            for (uint8_t byte : device->getPayload()) {
                Serial.printf("%02X ", byte);
            }

            Serial.println();

            printAdvertisementData(device);
        }

        Serial.println("================================");
    }

    // =========================================
    // INICIALIZAR
    // =========================================

    inline bool begin() {

        NimBLEDevice::init("");

        scanner = NimBLEDevice::getScan();

        if (scanner == nullptr) {
            state = ScanState::ERROR;
            return false;
        }

        scanner->setActiveScan(true);
        scanner->setInterval(100);
        scanner->setWindow(80);

        Serial.println("[BLE] Scanner inicializado");

        return true;
    }

    // =========================================
    // INICIAR ESCANEO
    // =========================================

    inline bool startScan(uint32_t duration = 5) {

        if (scanner == nullptr || scanner->isScanning()) {
            return false;
        }

        scanner->clearResults();

        if (!scanner->start(duration * 1000, false, true)) {

            state = ScanState::ERROR;

            Serial.println("[BLE] Error al iniciar escaneo");

            return false;
        }

        state = ScanState::SCANNING;

        Serial.println("[BLE] Escaneo iniciado");

        return true;
    }

    // =========================================
    // ACTUALIZAR ESCANEO
    // =========================================

    inline void update() {

        if (state != ScanState::SCANNING || scanner == nullptr) {
            return;
        }

        if (scanner->isScanning()) {
            return;
        }

        state = ScanState::COMPLETED;

        NimBLEScanResults results = scanner->getResults();

        Serial.printf(
            "\n[BLE] Escaneo finalizado. Dispositivos: %d\n",
            results.getCount()
        );

        for (int i = 0; i < results.getCount(); i++) {

            const NimBLEAdvertisedDevice* device =
                results.getDevice(i);

            if (getDeviceName(device) == "Sin nombre") {
                continue;
            }

            printDeviceInfo(device, true);
        }
    }

    // =========================================
    // CONSULTAR RESULTADOS
    // =========================================

    inline ScanState getState() {
        return state;
    }

    inline NimBLEScanResults getResults() {
        return scanner->getResults();
    }

    inline int getDeviceCount() {
        return scanner != nullptr
            ? scanner->getResults().getCount()
            : 0;
    }

    inline DeviceInfo getDeviceInfo(int index) {

        if (scanner == nullptr || index < 0 ||
            index >= getDeviceCount()) {
            return {};
        }

        return getDeviceInfo(scanner->getResults().getDevice(index));
    }

}
