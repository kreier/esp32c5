/**
 * ESP32-C5 Multi-Band Performance Benchmark
 *
 * Measures and compares RF & network performance across all ESP32-C5 radios/bands:
 *   1. Wi-Fi 2.4 GHz (WIFI_BAND_MODE_2G_ONLY)  - Scan, RSSI, Assoc, TCP RTT & Throughput
 *   2. Wi-Fi 5 GHz   (WIFI_BAND_MODE_5G_ONLY)  - Scan, RSSI, Assoc, TCP RTT & Throughput
 *   3. Bluetooth LE 5.x (BLE)                  - Scan rate, Adv/s, PHY mix, Mean RSSI
 *   4. IEEE 802.15.4 Zigbee (CH 11-26)         - Sweep time, Frame rate, RSSI, LQI
 *   5. IEEE 802.15.4 Thread / Matter (CH 11-26)- Sweep time, Frame rate, RSSI, LQI
 *
 * Interactive over USB Serial (115200 baud). Wi-Fi credentials for active
 * throughput/RTT tests can be configured via Serial ('c') and saved in NVS.
 */

#include <WiFi.h>
#include <WiFiClient.h>
#include <Preferences.h>
#include <BLE.h>
#include <esp_wifi.h>

extern "C" {
  #include "esp_ieee802154.h"
}

#define RGB_LED_PIN 27

Preferences prefs;
String cfgSsid = "";
String cfgPass = "";
String cfgHost = ""; // Optional TCP/HTTP target IP (defaults to Gateway IP)
uint16_t cfgPort = 80;

struct BandResult {
  const char* name;
  bool        tested;
  uint32_t    scanMs;
  int         nodesFound;
  float       avgRssi;
  int         bestRssi;
  int         avgLqi;       // 802.15.4 only
  uint32_t    assocMs;      // Wi-Fi only
  float       rttMs;        // Wi-Fi TCP connect RTT
  float       throughputKbps;
  float       pktRate;      // pkt/s or dev/s
};

BandResult res2g     = {"Wi-Fi 2.4 GHz", false, 0, 0, -120, -120, 0, 0, 0, 0, 0};
BandResult res5g     = {"Wi-Fi 5 GHz",   false, 0, 0, -120, -120, 0, 0, 0, 0, 0};
BandResult resBle    = {"BLE 5.x / 4.x", false, 0, 0, -120, -120, 0, 0, 0, 0, 0};
BandResult resZigbee = {"Zigbee (15.4)", false, 0, 0, -120, -120, 0, 0, 0, 0, 0};
BandResult resMatter = {"Thread/Matter", false, 0, 0, -120, -120, 0, 0, 0, 0, 0};

// ===================== IEEE 802.15.4 STATS =====================
static volatile uint32_t i154ZigbeePkts = 0;
static volatile uint32_t i154MatterPkts = 0;
static volatile int32_t  i154ZigbeeRssiSum = 0;
static volatile int32_t  i154MatterRssiSum = 0;
static volatile int      i154ZigbeeBest = -120;
static volatile int      i154MatterBest = -120;
static volatile uint32_t i154ZigbeeLqiSum = 0;
static volatile uint32_t i154MatterLqiSum = 0;

void IRAM_ATTR onBench154Rx(uint8_t* frame, esp_ieee802154_frame_info_t* info) {
  if (frame && info && frame[0] >= 3) {
    uint16_t fcf = frame[1] | (frame[2] << 8);
    uint8_t frameType = fcf & 0x07;
    uint8_t frameVer  = (fcf >> 12) & 0x03;
    if (frameType != 2) { // Skip ACKs
      if (frameVer >= 2) {
        i154MatterPkts++;
        i154MatterRssiSum += info->rssi;
        i154MatterLqiSum  += info->lqi;
        if (info->rssi > i154MatterBest) i154MatterBest = info->rssi;
      } else {
        i154ZigbeePkts++;
        i154ZigbeeRssiSum += info->rssi;
        i154ZigbeeLqiSum  += info->lqi;
        if (info->rssi > i154ZigbeeBest) i154ZigbeeBest = info->rssi;
      }
    }
  }
  if (frame) esp_ieee802154_receive_handle_done(frame);
}

// ===================== WIFI BENCHMARK (2.4G / 5G) =====================
void benchWifiBand(wifi_band_mode_t bandMode, BandResult& out) {
  const char* label = (bandMode == WIFI_BAND_MODE_5G_ONLY) ? "5 GHz" : "2.4 GHz";
  Serial.printf("\n[BENCH] Running Wi-Fi %s benchmark...\n", label);
  rgbLedWrite(RGB_LED_PIN, 0, bandMode == WIFI_BAND_MODE_5G_ONLY ? 36 : 20, 36);

  WiFi.disconnect(true);
  delay(100);
  WiFi.mode(WIFI_STA);
  WiFi.setBandMode(bandMode);

  uint32_t t0 = millis();
  int n = WiFi.scanNetworks(false, true, false, 150);
  uint32_t scanMs = millis() - t0;

  int32_t rssiSum = 0;
  int bestRssi = -120;
  for (int i = 0; i < n; i++) {
    int r = WiFi.RSSI(i);
    rssiSum += r;
    if (r > bestRssi) bestRssi = r;
  }

  out.tested = true;
  out.scanMs = scanMs;
  out.nodesFound = n;
  out.avgRssi = n > 0 ? (float)rssiSum / n : -120.0f;
  out.bestRssi = bestRssi;
  out.assocMs = 0;
  out.rttMs = 0;
  out.throughputKbps = 0;
  out.pktRate = n > 0 ? (n * 1000.0f / max<uint32_t>(1, scanMs)) : 0;

  Serial.printf("  Scan: %u ms | APs: %d | Best: %d dBm | Avg: %.1f dBm\n",
                scanMs, n, bestRssi, out.avgRssi);
  WiFi.scanDelete();

  if (cfgSsid.length() > 0 && n > 0) {
    Serial.printf("  Associating to '%s' on %s...", cfgSsid.c_str(), label);
    uint32_t a0 = millis();
    WiFi.begin(cfgSsid.c_str(), cfgPass.c_str());
    while (WiFi.status() != WL_CONNECTED && millis() - a0 < 8000) {
      delay(50);
    }
    if (WiFi.status() == WL_CONNECTED) {
      out.assocMs = millis() - a0;
      IPAddress targetIp;
      if (cfgHost.length() > 0) targetIp.fromString(cfgHost);
      else targetIp = WiFi.gatewayIP();

      Serial.printf(" OK (%u ms, CH %d, IP %s)\n",
                    out.assocMs, WiFi.channel(), WiFi.localIP().toString().c_str());

      // Measure TCP connect RTT (average of 5 connections)
      float rttSum = 0;
      int rttOk = 0;
      for (int k = 0; k < 5; k++) {
        WiFiClient c;
        uint32_t us0 = micros();
        if (c.connect(targetIp, cfgPort, 1500)) {
          rttSum += (micros() - us0) / 1000.0f;
          rttOk++;
          c.stop();
        }
        delay(20);
      }
      if (rttOk > 0) out.rttMs = rttSum / rttOk;

      // Measure HTTP/TCP receive + TX throughput burst (up to 1.5s)
      WiFiClient client;
      if (client.connect(targetIp, cfgPort, 2000)) {
        uint32_t txBytes = 0;
        uint32_t rxBytes = 0;
        const char* req = "GET / HTTP/1.1\r\nHost: esp32c5\r\nConnection: close\r\n\r\n";
        uint32_t b0 = micros();
        txBytes += client.print(req);
        uint32_t waitStart = millis();
        uint8_t buf[512];
        while ((client.connected() || client.available()) && millis() - waitStart < 1500) {
          int avail = client.available();
          if (avail > 0) {
            int rd = client.read(buf, min((int)sizeof(buf), avail));
            if (rd > 0) rxBytes += rd;
          } else {
            delay(1);
          }
        }
        uint32_t elapsedUs = max((uint32_t)1, micros() - b0);
        client.stop();
        out.throughputKbps = ((txBytes + rxBytes) * 8.0f * 1000.0f) / elapsedUs;
      }

      Serial.printf("  Target %s:%u -> TCP RTT: %.2f ms | Burst Throughput: %.1f kbps\n",
                    targetIp.toString().c_str(), cfgPort, out.rttMs, out.throughputKbps);
    } else {
      Serial.println(" not reachable on this band (or timeout).");
    }
    WiFi.disconnect(true);
  }
  rgbLedWrite(RGB_LED_PIN, 0, 20, 6);
}

// ===================== BLE 5.x BENCHMARK =====================
void benchBle() {
  Serial.println("\n[BENCH] Running Bluetooth LE 5.x / 4.x benchmark (4s scan)...");
  rgbLedWrite(RGB_LED_PIN, 0, 0, 48);

  BLEScan scan = BLE.getScan();
  scan.setActiveScan(true);
  scan.setInterval(80);
  scan.setWindow(79);
  scan.clearResults();

  uint32_t t0 = millis();
  BLEScan::Results results = scan.startBlocking(4000);
  uint32_t scanMs = millis() - t0;

  int total = results.size();
  int ble5 = 0, ble4 = 0;
  int32_t rssiSum = 0;
  int bestRssi = -120;
  uint32_t totalBytes = 0;

  for (const BLEAdvertisedDevice& d : results) {
    int r = d.getRSSI();
    rssiSum += r;
    if (r > bestRssi) bestRssi = r;
    size_t plen = d.getPayloadLength();
    totalBytes += plen;
    if (!d.isLegacyAdvertisement() || plen > 31) ble5++;
    else ble4++;
  }

  resBle.tested = true;
  resBle.scanMs = scanMs;
  resBle.nodesFound = total;
  resBle.avgRssi = total > 0 ? (float)rssiSum / total : -120.0f;
  resBle.bestRssi = bestRssi;
  resBle.pktRate = total * 1000.0f / max<uint32_t>(1, scanMs);
  resBle.throughputKbps = (totalBytes * 8.0f) / max<uint32_t>(1, scanMs); // kbps observed payload

  Serial.printf("  Scan: %u ms | Devices: %d (BLE5: %d, BLE4: %d) | Best: %d dBm | Avg: %.1f dBm | %.1f dev/s\n",
                scanMs, total, ble5, ble4, bestRssi, resBle.avgRssi, resBle.pktRate);
  rgbLedWrite(RGB_LED_PIN, 0, 20, 6);
}

// ===================== IEEE 802.15.4 (ZIGBEE & THREAD/MATTER) =====================
void benchIeee802154(uint32_t dwellPerChMs = 180) {
  Serial.printf("\n[BENCH] Running IEEE 802.15.4 (Zigbee & Thread/Matter) CH 11-26 sweep (%u ms/ch)...\n", dwellPerChMs);
  rgbLedWrite(RGB_LED_PIN, 36, 0, 44);

  i154ZigbeePkts = 0; i154MatterPkts = 0;
  i154ZigbeeRssiSum = 0; i154MatterRssiSum = 0;
  i154ZigbeeBest = -120; i154MatterBest = -120;
  i154ZigbeeLqiSum = 0; i154MatterLqiSum = 0;

  esp_ieee802154_event_cb_list_t cbList = {};
  cbList.rx_done_cb = onBench154Rx;
  esp_ieee802154_event_callback_list_register(cbList);

  uint32_t t0 = millis();
  if (esp_ieee802154_enable() == ESP_OK) {
    esp_ieee802154_set_promiscuous(true);
    esp_ieee802154_set_rx_when_idle(true);
    for (uint8_t ch = 11; ch <= 26; ch++) {
      esp_ieee802154_set_channel(ch);
      esp_ieee802154_receive();
      unsigned long chStart = millis();
      while (millis() - chStart < dwellPerChMs) {
        if (esp_ieee802154_get_state() == ESP_IEEE802154_RADIO_IDLE) {
          esp_ieee802154_receive();
        }
        delay(2);
      }
    }
    esp_ieee802154_sleep();
    esp_ieee802154_disable();
  }
  uint32_t scanMs = millis() - t0;
  esp_ieee802154_event_callback_list_unregister();

  resZigbee.tested = true;
  resZigbee.scanMs = scanMs;
  resZigbee.nodesFound = i154ZigbeePkts;
  resZigbee.avgRssi = i154ZigbeePkts > 0 ? (float)i154ZigbeeRssiSum / i154ZigbeePkts : -120.0f;
  resZigbee.bestRssi = i154ZigbeeBest;
  resZigbee.avgLqi = i154ZigbeePkts > 0 ? (int)(i154ZigbeeLqiSum / i154ZigbeePkts) : 0;
  resZigbee.pktRate = i154ZigbeePkts * 1000.0f / max<uint32_t>(1, scanMs);
  resZigbee.throughputKbps = 250.0f; // IEEE 802.15.4 O-QPSK PHY rate

  resMatter.tested = true;
  resMatter.scanMs = scanMs;
  resMatter.nodesFound = i154MatterPkts;
  resMatter.avgRssi = i154MatterPkts > 0 ? (float)i154MatterRssiSum / i154MatterPkts : -120.0f;
  resMatter.bestRssi = i154MatterBest;
  resMatter.avgLqi = i154MatterPkts > 0 ? (int)(i154MatterLqiSum / i154MatterPkts) : 0;
  resMatter.pktRate = i154MatterPkts * 1000.0f / max<uint32_t>(1, scanMs);
  resMatter.throughputKbps = 250.0f; // IEEE 802.15.4 O-QPSK PHY rate

  Serial.printf("  Sweep: %u ms | Zigbee: %lu pkts (avg %.1f dBm, LQI %d) | Thread/Matter: %lu pkts (avg %.1f dBm, LQI %d)\n",
                scanMs, (unsigned long)i154ZigbeePkts, resZigbee.avgRssi, resZigbee.avgLqi,
                (unsigned long)i154MatterPkts, resMatter.avgRssi, resMatter.avgLqi);
  rgbLedWrite(RGB_LED_PIN, 0, 20, 6);
}

// ===================== SUMMARY TABLE & JSON =====================
void printRow(const BandResult& r) {
  if (!r.tested) {
    Serial.printf("| %-14s |   -   |   -   |    -     |    -     |   -   |    -    |     -      |\n", r.name);
    return;
  }
  Serial.printf("| %-14s | %5u | %5d | %6.1f   | %5d    | %5u | %6.2f  | %8.1f   |\n",
                r.name, r.scanMs, r.nodesFound, r.avgRssi, r.bestRssi,
                r.assocMs, r.rttMs, r.throughputKbps);
}

void printComparisonTable() {
  Serial.println("\n================ ESP32-C5 MULTI-BAND PERFORMANCE SUMMARY ================");
  Serial.println("| Radio / Band   | Scan  | Count | Avg RSSI | Best     | Assoc | TCP RTT | Rate/PHY   |");
  Serial.println("|                | (ms)  |       | (dBm)    | (dBm)    | (ms)  | (ms)    | (kbps)     |");
  Serial.println("|----------------|-------|-------|----------|----------|-------|---------|------------|");
  printRow(res2g);
  printRow(res5g);
  printRow(resBle);
  printRow(resZigbee);
  printRow(resMatter);
  Serial.println("=========================================================================");

  Serial.printf("#BENCH:{\"2g\":{\"scan_ms\":%u,\"aps\":%d,\"avg_rssi\":%.1f,\"best_rssi\":%d,\"assoc_ms\":%u,\"rtt_ms\":%.2f,\"kbps\":%.1f},"
                "\"5g\":{\"scan_ms\":%u,\"aps\":%d,\"avg_rssi\":%.1f,\"best_rssi\":%d,\"assoc_ms\":%u,\"rtt_ms\":%.2f,\"kbps\":%.1f},"
                "\"ble\":{\"scan_ms\":%u,\"devs\":%d,\"avg_rssi\":%.1f,\"best_rssi\":%d,\"dev_s\":%.2f},"
                "\"zigbee\":{\"scan_ms\":%u,\"pkts\":%d,\"avg_rssi\":%.1f,\"lqi\":%d,\"pkt_s\":%.2f},"
                "\"matter\":{\"scan_ms\":%u,\"pkts\":%d,\"avg_rssi\":%.1f,\"lqi\":%d,\"pkt_s\":%.2f}}\n",
                res2g.scanMs, res2g.nodesFound, res2g.avgRssi, res2g.bestRssi, res2g.assocMs, res2g.rttMs, res2g.throughputKbps,
                res5g.scanMs, res5g.nodesFound, res5g.avgRssi, res5g.bestRssi, res5g.assocMs, res5g.rttMs, res5g.throughputKbps,
                resBle.scanMs, resBle.nodesFound, resBle.avgRssi, resBle.bestRssi, resBle.pktRate,
                resZigbee.scanMs, resZigbee.nodesFound, resZigbee.avgRssi, resZigbee.avgLqi, resZigbee.pktRate,
                resMatter.scanMs, resMatter.nodesFound, resMatter.avgRssi, resMatter.avgLqi, resMatter.pktRate);
}

void printMenu() {
  Serial.println("\n--- ESP32-C5 Multi-Band Benchmark Menu ---");
  Serial.println("  a - Run ALL benchmarks (2.4G Wi-Fi, 5G Wi-Fi, BLE, Zigbee, Thread/Matter)");
  Serial.println("  1 - Benchmark Wi-Fi 2.4 GHz only");
  Serial.println("  2 - Benchmark Wi-Fi 5 GHz only");
  Serial.println("  3 - Benchmark BLE 5.x / 4.x only");
  Serial.println("  4 - Benchmark IEEE 802.15.4 (Zigbee & Thread/Matter)");
  Serial.println("  c - Configure Wi-Fi SSID/Pass/Host for active RTT & throughput tests");
  Serial.println("  p - Print latest comparison table");
  Serial.println("  h - Show menu");
}

String readLineBlocking() {
  while (!Serial.available()) delay(10);
  String s = Serial.readStringUntil('\n');
  s.trim();
  return s;
}

void configureWifiTarget() {
  Serial.println("\n[CONFIG] Enter Wi-Fi SSID (leave blank to skip active assoc tests):");
  cfgSsid = readLineBlocking();
  Serial.println("[CONFIG] Enter Wi-Fi Password:");
  cfgPass = readLineBlocking();
  Serial.println("[CONFIG] Enter Target IP for TCP RTT/Throughput (blank = Gateway IP):");
  cfgHost = readLineBlocking();

  prefs.begin("c5_bench", false);
  prefs.putString("ssid", cfgSsid);
  prefs.putString("pass", cfgPass);
  prefs.putString("host", cfgHost);
  prefs.end();
  Serial.printf("[CONFIG] Saved SSID='%s', Host='%s'\n",
                cfgSsid.c_str(), cfgHost.length() ? cfgHost.c_str() : "Gateway");
}

void runAllBenchmarks() {
  benchWifiBand(WIFI_BAND_MODE_2G_ONLY, res2g);
  benchWifiBand(WIFI_BAND_MODE_5G_ONLY, res5g);
  benchBle();
  benchIeee802154(180);
  printComparisonTable();
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  rgbLedWrite(RGB_LED_PIN, 0, 20, 6);

  prefs.begin("c5_bench", true);
  cfgSsid = prefs.getString("ssid", "");
  cfgPass = prefs.getString("pass", "");
  cfgHost = prefs.getString("host", "");
  prefs.end();

  BLE.begin("");
  printMenu();
  runAllBenchmarks();
}

void loop() {
  if (!Serial.available()) {
    delay(20);
    return;
  }
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;

  char c = tolower(cmd.charAt(0));
  if (c == 'a') runAllBenchmarks();
  else if (c == '1') { benchWifiBand(WIFI_BAND_MODE_2G_ONLY, res2g); printComparisonTable(); }
  else if (c == '2') { benchWifiBand(WIFI_BAND_MODE_5G_ONLY, res5g); printComparisonTable(); }
  else if (c == '3') { benchBle(); printComparisonTable(); }
  else if (c == '4') { benchIeee802154(180); printComparisonTable(); }
  else if (c == 'c') configureWifiTarget();
  else if (c == 'p') printComparisonTable();
  else if (c == 'h') printMenu();
}
