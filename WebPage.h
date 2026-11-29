
#pragma once

#include <Arduino.h>

const char INDEX_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>ESP32 Bluetooth Manager</title>

<style>
:root {
    color-scheme: dark;
    --bg: #0b1120;
    --panel: #111c30;
    --border: #26364d;
    --text: #e5edf8;
    --muted: #8293aa;
    --blue: #38a5f5;
    --green: #21c58e;
}

* {
    box-sizing: border-box;
}

body {
    margin: 0;
    background: var(--bg);
    color: var(--text);
    font-family: Arial, sans-serif;
}

header {
    padding: 20px;
    border-bottom: 1px solid var(--border);
    display: flex;
    justify-content: space-between;
    align-items: center;
}

h1 {
    font-size: 19px;
    margin: 0;
}

.status {
    color: var(--green);
    font-size: 12px;
}

main {
    max-width: 1000px;
    margin: auto;
    padding: 20px;
}

.toolbar {
    display: flex;
    gap: 10px;
    flex-wrap: wrap;
    align-items: center;
    margin-bottom: 20px;
}

button, select {
    background: var(--panel);
    color: var(--text);
    border: 1px solid var(--border);
    padding: 12px 16px;
    border-radius: 8px;
    cursor: pointer;
}

button.primary {
    background: var(--blue);
    border-color: var(--blue);
    color: #07111d;
    font-weight: bold;
}

button:disabled {
    opacity: .5;
    cursor: not-allowed;
}

.panel {
    background: var(--panel);
    border: 1px solid var(--border);
    border-radius: 12px;
    padding: 18px;
    margin-bottom: 18px;
}

.panel h2 {
    font-size: 15px;
    margin: 0 0 15px;
}

.device {
    padding: 14px;
    border: 1px solid var(--border);
    border-radius: 9px;
    margin-bottom: 9px;
    cursor: pointer;
}

.device:hover,
.device.selected {
    border-color: var(--blue);
}

.device strong {
    display: block;
    margin-bottom: 7px;
}

.device small {
    color: var(--muted);
}

#devices,
#details {
    color: var(--muted);
    font-size: 13px;
}

#connect {
    margin-top: 15px;
}

@media (min-width: 700px) {
    .layout {
        display: grid;
        grid-template-columns: 1.5fr 1fr;
        gap: 18px;
    }
}
</style>
</head>

<body>

<header>
    <h1>Bluetooth Manager</h1>
    <span class="status">● ESP32 ONLINE</span>
</header>

<main>

    <div class="toolbar">

        <button class="primary" id="scanButton" onclick="scan()">
            ↻ Escanear dispositivos
        </button>

        <select id="filter" onchange="renderDevices()">
            <option value="all">Todos</option>
            <option value="BLE">BLE</option>
            <option value="Classic">Classic</option>
        </select>

        <span id="scanStatus" class="status">
            Listo para escanear
        </span>

    </div>

    <div class="layout">

        <section class="panel">
            <h2>Dispositivos encontrados</h2>

            <div id="devices">
                Presiona Escanear para buscar dispositivos.
            </div>
        </section>

        <section class="panel">

            <h2>Detalle del dispositivo</h2>

            <div id="details">
                Selecciona un dispositivo para ver sus detalles.
            </div>

            <button id="connect" class="primary" disabled>
                Conectar dispositivo
            </button>

        </section>

    </div>

</main>

<script>

let devices = [];
let selected = null;
let scanning = false;

function renderDevices() {

    const filter = document.getElementById("filter").value;
    const container = document.getElementById("devices");

    const filtered = devices.filter(device =>
        filter === "all" || device.type === filter
    );

    if (!filtered.length) {
        container.textContent = "No hay dispositivos encontrados.";
        return;
    }

    container.innerHTML = "";

    filtered.forEach(device => {

        const item = document.createElement("div");

        item.className = "device" +
            (selected === device ? " selected" : "");

        const name = document.createElement("strong");

        name.textContent =
            device.name || "Dispositivo desconocido";

        const info = document.createElement("small");

        info.textContent =
            `${device.type} · ${device.mac || device.address} · ${device.rssi} dBm`;

        item.append(name, info);

        item.onclick = () => selectDevice(device);

        container.appendChild(item);

    });
}

function selectDevice(device) {

    selected = device;

    document.getElementById("details").textContent =
        `${device.name || "Desconocido"} | ${device.mac || device.address} | ${device.type} | RSSI: ${device.rssi} dBm`;

    document.getElementById("connect").disabled = false;

    renderDevices();
}

const sleep = ms =>
    new Promise(resolve => setTimeout(resolve, ms));

async function scan() {

    if (scanning) return;

    scanning = true;

    const button = document.getElementById("scanButton");
    const status = document.getElementById("scanStatus");

    button.disabled = true;

    status.textContent = "Iniciando escaneo...";

    devices = [];
    selected = null;

    document.getElementById("details").textContent =
        "Selecciona un dispositivo para ver sus detalles.";

    document.getElementById("connect").disabled = true;

    renderDevices();

    try {

        // Iniciar escaneo BLE
        let response = await fetch(
            "/api/bluetooth/scan?start=1"
        );

        if (!response.ok) {
            throw new Error("HTTP " + response.status);
        }

        let data = await response.json();

        // Consultar el estado hasta finalizar
        for (let attempt = 0; attempt < 30; attempt++) {

            if (data.state === "completed") break;

            if (data.state === "error") {
                throw new Error("Error en el escaneo BLE");
            }

            status.textContent = "Escaneando dispositivos...";

            await sleep(500);

            response = await fetch("/api/bluetooth/scan");

            if (!response.ok) {
                throw new Error("HTTP " + response.status);
            }

            data = await response.json();

        }

        if (data.state !== "completed") {
            throw new Error("Tiempo de espera agotado");
        }

        devices = data.devices || [];

        renderDevices();

        status.textContent =
            `Escaneo finalizado · ${devices.length} dispositivos`;

    } catch (error) {

        console.error("[BLE]", error);

        status.textContent =
            "Error: " + error.message;

    } finally {

        scanning = false;

        button.disabled = false;

    }
}

</script>

</body>
</html>
)rawliteral";
