
#pragma once

#include <Arduino.h>
#include <WebServer.h>
#include <ArduinoJson.h>

#include "BluetoothManager.h"
#include "WebPage.h"

namespace HttpServer {

    inline WebServer server(80);

    // =========================================
    // RESPUESTA JSON
    // =========================================

    inline void sendJson(int code, JsonDocument& doc) {

        String json;
        serializeJson(doc, json);

        server.send(
            code,
            "application/json; charset=utf-8",
            json
        );
    }

    // =========================================
    // PAGINA PRINCIPAL
    // =========================================

    inline void handleRoot() {

        server.send_P(
            200,
            "text/html; charset=utf-8",
            INDEX_PAGE
        );
    }

    // =========================================
    // ESTADO DEL SERVIDOR
    // =========================================

    inline void handleStatus() {

        JsonDocument doc;

        doc["status"] = "ready";

        sendJson(200, doc);
    }

    // =========================================
    // ESTADO BLE
    // =========================================

    inline const char* getScanState() {

        switch (BluetoothManager::getState()) {

            case BluetoothManager::ScanState::SCANNING:
                return "scanning";

            case BluetoothManager::ScanState::COMPLETED:
                return "completed";

            case BluetoothManager::ScanState::ERROR:
                return "error";

            default:
                return "idle";
        }
    }

    // =========================================
    // API ESCANEO BLE
    // =========================================

    inline void handleScan() {

        if (server.hasArg("start") &&
            server.arg("start") == "1") {

            BluetoothManager::startScan();
        }

        JsonDocument doc;

        doc["state"] = getScanState();

        JsonArray devices = doc["devices"].to<JsonArray>();

        if (BluetoothManager::getState() ==
            BluetoothManager::ScanState::COMPLETED) {

            int count = BluetoothManager::getDeviceCount();

            for (int i = 0; i < count; i++) {

                auto device = BluetoothManager::getDeviceInfo(i);

                if (device.name == "Sin nombre") {
                    continue;
                }

                JsonObject item = devices.add<JsonObject>();

                item["name"] = device.name;
                item["address"] = device.address;
                item["rssi"] = device.rssi;
                item["uuid"] = device.uuid;
                item["type"] = BluetoothManager::getDeviceType(device.type);
            }
        }

        sendJson(200, doc);
    }

    // =========================================
    // INICIALIZAR SERVIDOR
    // =========================================

    inline void begin() {

        server.on("/", HTTP_GET, handleRoot);
        server.on("/api/bluetooth/status", HTTP_GET, handleStatus);
        server.on("/api/bluetooth/scan", HTTP_GET, handleScan);

        server.begin();

        Serial.println("[HTTP] Servidor iniciado");
        Serial.println("[HTTP] http://192.168.4.1");
    }

    inline void handle() {
        server.handleClient();
    }

}
