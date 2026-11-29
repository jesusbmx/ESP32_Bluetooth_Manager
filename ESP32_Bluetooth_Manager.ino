
#include "Config.h"
#include "WiFiManager.h"
#include "BluetoothManager.h"
#include "HttpServer.h"
#include "SerialMenu.h"

void setup() {
    Serial.begin(Config::SERIAL_BAUDRATE);
    delay(500);

    Serial.println("\n[BOOT] ESP32 Bluetooth Manager");

    // Inicializar WiFi AP
    if (!WiFiManager::begin()) {
        Serial.println("[ERROR] WiFi AP");
        return;
    }

    // Inicializar Bluetooth
    BluetoothManager::begin();

    // Inicializar servidor HTTP
    HttpServer::begin();

    SerialMenu::begin();
}

void loop() {
    HttpServer::handle();
    BluetoothManager::update();
    SerialMenu::update();
}
