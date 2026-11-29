
#pragma once

#include <Arduino.h>
#include "BluetoothManager.h"

namespace SerialMenu {

    // =========================================
    // MENU
    // =========================================

    inline void printMenu() {

        Serial.println("\n======= BLE SCANNER =======");
        Serial.println("[1] Iniciar escaneo BLE");
        Serial.println("[2] Consultar estado");
        Serial.println("[3] Mostrar resultados");
        Serial.println("[0] Actualizar menu");
        Serial.println("===========================");
        Serial.print("Selecciona una opcion: ");
    }

    // =========================================
    // ESTADO
    // =========================================

    inline void showStatus() {

        Serial.print("\n[BLE] Estado: ");

        switch (BluetoothManager::getState()) {

            case BluetoothManager::ScanState::IDLE:
                Serial.println("Inactivo");
                break;

            case BluetoothManager::ScanState::SCANNING:
                Serial.println("Escaneando...");
                break;

            case BluetoothManager::ScanState::COMPLETED:
                Serial.println("Completado");
                break;

            case BluetoothManager::ScanState::ERROR:
                Serial.println("Error");
                break;
        }
    }

    // =========================================
    // RESULTADOS
    // =========================================

    inline void showResults() {

        if (BluetoothManager::getState() !=
            BluetoothManager::ScanState::COMPLETED) {

            Serial.println("\n[BLE] No hay un escaneo completado.");
            return;
        }

        int count = BluetoothManager::getDeviceCount();

        Serial.printf(
            "\n[BLE] Dispositivos encontrados: %d\n",
            count
        );

        for (int i = 0; i < count; i++) {

            auto device = BluetoothManager::getDeviceInfo(i);

            if (device.name == "Sin nombre") {
                continue;
            }

            Serial.printf("\n[%d] %s\n", i + 1, device.name.c_str());

            Serial.printf("    MAC:  %s\n", device.address.c_str());
            Serial.printf("    RSSI: %d dBm\n", device.rssi);
            Serial.printf("    UUID: %s\n", device.uuid.c_str());
        }
    }

    // =========================================
    // INICIALIZAR
    // =========================================

    inline void begin() {
        printMenu();
    }

    // =========================================
    // ACTUALIZAR MENU
    // =========================================

    inline void update() {

        if (!Serial.available()) {
            return;
        }

        char option = Serial.read();

        if (option == '\n' || option == '\r') {
            return;
        }

        switch (option) {

            case '1':

                if (BluetoothManager::startScan(5)) {
                    Serial.println("\n[BLE] Escaneo iniciado.");
                } else {
                    Serial.println("\n[BLE] No se pudo iniciar el escaneo.");
                }

                break;

            case '2':
                showStatus();
                break;

            case '3':
                showResults();
                break;

            case '0':
                printMenu();
                return;

            default:
                Serial.println("\n[ERROR] Opcion invalida.");
                break;
        }

        Serial.print("\nSelecciona una opcion: ");
    }

}
