#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <esp_wifi.h>
#include <vector>
#include <algorithm>
#include <mutex>
#include "Image.h"
#include "config.h"
#include "Monitor.h"

bool controlled = false;
bool resettingMac = false;

WebServer server(80);
DNSServer dnsServer;

const char PAGE_HEAD[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="zh-Hant"><head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
body { background:#111; color:white; font-family:sans-serif; text-align:center; padding:40px 20px; }
img { display:block; width:100%; max-width:600px; margin:0 auto; border-radius:8px; }
</style></head><body><h2>)HTML";

const char PAGE_MIDDLE[] PROGMEM = R"HTML(</h2>
<img src="/rick.jpg" alt="Rickroll">)HTML";

const char PAGE_TAIL[] PROGMEM = R"HTML(</body></html>)HTML";

struct Device {
    String mac;
    int rssi;
};

struct Session {
    uint8_t mac[6];
    unsigned long since;
};

std::vector<Device> deviceList;
std::vector<Session> sessions;
std::vector<String> blockedList;
std::mutex blockedMutex;

unsigned long lastCheck = 0;
unsigned long lastLed = 0;
unsigned long lastKickCheck = 0;
unsigned long emptySince = 0;

bool ledState = false;
bool initialized = false;

String formatMac(const uint8_t *mac) {
    char buffer[18];

    snprintf(
        buffer,
        sizeof(buffer),
        "%02X:%02X:%02X:%02X:%02X:%02X",
        mac[0], mac[1], mac[2],
        mac[3], mac[4], mac[5]
    );

    return String(buffer);
}

bool isBlocked(const String &mac) {
    std::lock_guard<std::mutex> lock(blockedMutex);

    return std::find(
        blockedList.begin(),
        blockedList.end(),
        mac
    ) != blockedList.end();
}

void addBlocked(const String &mac) {
    if (!isBlocked(mac)) {
        std::lock_guard<std::mutex> lock(blockedMutex);
        blockedList.push_back(mac);
        Serial.println("Blocked MAC: " + mac);
    }
}

void checkConnections() {
    wifi_sta_list_t stationList;

    if (esp_wifi_ap_get_sta_list(&stationList) != ESP_OK) {
        Serial.println("Failed to get station list");
        return;
    }

    std::vector<Device> currentList;

    for (int i = 0; i < stationList.num; i++) {
        wifi_sta_info_t station = stationList.sta[i];

        currentList.push_back({
            formatMac(station.mac),
            station.rssi
        });
    }

    std::sort(
        currentList.begin(),
        currentList.end(),
        [](const Device &a, const Device &b) {
            return a.mac < b.mac;
        }
    );

    bool changed = !initialized ||
                   currentList.size() != deviceList.size();

    if (!changed) {
        for (size_t i = 0; i < currentList.size(); i++) {
            if (currentList[i].mac != deviceList[i].mac) {
                changed = true;
                break;
            }
        }
    }
    
    if (changed) {
        Serial.println("\n===== Connected Devices =====");
        Serial.printf("Connected: %d\n", stationList.num);

        for (size_t i = 0; i < currentList.size(); i++) {
            const Device &device = currentList[i];

            Serial.printf(
                "Device %d | MAC: %s | RSSI: %d dBm\n",
                (int)i + 1,
                device.mac.c_str(),
                device.rssi
            );
        }

        Serial.println("Device List Changed");
        Serial.printf("Temporarily Blocked: %d\n", (int)blockedList.size());
        Serial.println("=============================");
    }

    deviceList = currentList;
    initialized = true;
}

void kickExpired() {
    wifi_sta_list_t stationList;

    if (esp_wifi_ap_get_sta_list(&stationList) != ESP_OK) {
        return;
    }

    unsigned long now = millis();
    std::vector<Session> current;

    for (int i = 0; i < stationList.num; i++) {
        const uint8_t *mac = stationList.sta[i].mac;
        Session session;
        memcpy(session.mac, mac, 6);
        session.since = now;

        for (const Session &known : sessions) {
            if (memcmp(known.mac, mac, 6) == 0) {
                session.since = known.since;
                break;
            }
        }

        if (now - session.since >= KICK_AFTER_MS) {
            uint16_t aid = 0;

            if (esp_wifi_ap_get_sta_aid(mac, &aid) == ESP_OK && aid != 0 &&
                esp_wifi_deauth_sta(aid) == ESP_OK) {
                Serial.println("Time is up, disconnected: " + formatMac(mac));
                continue;
            }
        }

        current.push_back(session);
    }

    sessions = current;
}

void handlePage() {
    Serial.println("Portal page opened");

    server.sendHeader("Cache-Control", "no-store");

    String page;
    page.reserve(512);
    page += String(F(PAGE_HEAD));
    page += TITLE;
    page += String(F(PAGE_MIDDLE));
    page += DESCRIPTION;
    page += String(F(PAGE_TAIL));

    server.send(200, "text/html", page);
}

void handleRedirect() {
    Serial.println("Portal check: " + server.hostHeader() + server.uri());

    server.sendHeader(
        "Location",
        "http://" + WiFi.softAPIP().toString() + "/"
    );
    server.sendHeader("Cache-Control", "no-store");
    server.send(302, "text/plain", "");
}

void blockViewer(const IPAddress &ip) {
    wifi_sta_list_t stationList;

    if (esp_wifi_ap_get_sta_list(&stationList) != ESP_OK || stationList.num == 0) {
        return;
    }

    std::vector<esp_netif_pair_mac_ip_t> clients(stationList.num);

    for (int i = 0; i < stationList.num; i++) {
        memcpy(clients[i].mac, stationList.sta[i].mac, 6);
    }

    if (esp_netif_dhcps_get_clients_by_mac(
            WiFi.AP.netif(), clients.size(), clients.data()
        ) != ESP_OK) {
        return;
    }

    for (const auto &client : clients) {
        if (client.ip.addr == (uint32_t)ip) {
            addBlocked(formatMac(client.mac));
            return;
        }
    }
}

void handleImage() {
    server.sendHeader("Cache-Control", "no-store");
    server.setContentLength(IMAGE_SIZE);
    server.send(200, "image/jpeg", "");

    if (server.method() != HTTP_HEAD) {
        IPAddress viewer = server.client().remoteIP();

        if (server.client().write(IMAGE, IMAGE_SIZE) == IMAGE_SIZE) {
            blockViewer(viewer);
        }
    }
}

bool startPortal() {
    if (!WiFi.softAP(SSID, PASS, 1, 0, MAX_CONNECTION)) {
        Serial.println("Failed to start Access Point");
        return false;
    }

    if (!dnsServer.start(53, "*", WiFi.softAPIP())) {
        Serial.println("Failed to start DNS server");
        return false;
    }

    Serial.println("Access Point Started");
    Serial.printf("ssid: %s\n", SSID);
    Serial.printf("IP: %s\n", WiFi.softAPIP().toString().c_str());
    Serial.printf("AP MAC: %s\n", WiFi.softAPmacAddress().c_str());

    return true;
}

bool resetMac() {
    uint8_t apMac[] = {
        0x02, 0x11, 0x22, 0x33, 0x44, 0x55
    };

    Serial.println("Stopping Access Point...");

    {
        std::lock_guard<std::mutex> lock(blockedMutex);
        blockedList.clear();
    }
    deviceList.clear();
    sessions.clear();
    initialized = false;
    emptySince = 0;

    dnsServer.stop();

    // MAC changed
    esp_wifi_stop();
    delay(200);

    esp_err_t result = esp_wifi_set_mac(WIFI_IF_AP, apMac);

    if (result != ESP_OK) {
        Serial.printf("Failed to set AP MAC: %d\n", result);
    }

    result = esp_wifi_start();

    if (result != ESP_OK) {
        Serial.printf("Failed to restart WiFi: %d\n", result);
        return false;
    }

    return startPortal();
}

void resetWhenEmpty() {
    if (blockedList.empty() || resettingMac) {
        return;
    }

    wifi_sta_list_t stationList;

    if (esp_wifi_ap_get_sta_list(&stationList) != ESP_OK) {
        return;
    }

    if (stationList.num > 0) {
        emptySince = 0;
        return;
    }

    if (emptySince == 0) {
        emptySince = millis();
        return;
    }

    if (millis() - emptySince < 2000) {
        return;
    }

    resettingMac = true;

    Serial.println("No connected devices.");
    Serial.println("Resetting AP MAC...");

    resetMac();

    resettingMac = false;
}

void setup() {
    pinMode(LED_PIN, OUTPUT);
    Serial.begin(115200);

    WiFi.onEvent([](WiFiEvent_t event, WiFiEventInfo_t info) {
        if (event == ARDUINO_EVENT_WIFI_AP_STACONNECTED) {
            String mac = formatMac(
                info.wifi_ap_staconnected.mac
            );

            if (isBlocked(mac)) {
                Serial.println("Rejected blocked device: " + mac);

                esp_wifi_deauth_sta(
                    info.wifi_ap_staconnected.aid
                );

                return;
            }

            emptySince = 0;

            Serial.println("Device Connected: " + mac);

            digitalWrite(LED_PIN, HIGH);
            delay(500);
            digitalWrite(LED_PIN, LOW);
            delay(500);
            digitalWrite(LED_PIN, HIGH);
            ledState = true;
            lastLed = millis();
        }

        if (event == ARDUINO_EVENT_WIFI_AP_STADISCONNECTED) {
            String mac = formatMac(
                info.wifi_ap_stadisconnected.mac
            );
            digitalWrite(LED_PIN, HIGH);
            delay(2000);
            digitalWrite(LED_PIN, LOW);
            delay(2000);
            digitalWrite(LED_PIN, HIGH);
            Serial.println("Device Disconnected: " + mac);
        }
    });

    WiFi.mode(WIFI_AP);

    if (!startPortal()) {
        return;
    }

    server.on("/", handlePage);
    server.on("/rick.jpg", handleImage);
    server.onNotFound(handleRedirect);

    server.begin();

    Serial.println("HTTP Server Started");
    digitalWrite(LED_PIN, HIGH);
    Monitor::printStats(); 
}

void loop() {
    dnsServer.processNextRequest();
    server.handleClient();

    unsigned long now = millis();

    if (now - lastCheck >= 3000 || lastCheck == 0) {
        lastCheck = now;
        checkConnections();
    }

    if (now - lastKickCheck >= 100) {
        lastKickCheck = now;
        kickExpired();
    }

    resetWhenEmpty();
    Monitor::printEvery(5000);
}
