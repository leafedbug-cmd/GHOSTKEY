/**
 * GHOSTKEY - Offline TOTP Authenticator
 * ESP32-C3 Super Mini with 0.42" OLED (72x40, SSD1306)
 * 
 * A minimalist, security-focused TOTP token generator that:
 * - Syncs time once via NTP
 * - Disconnects WiFi for security
 * - Displays TOTP codes with visual countdown
 * 
 * Hardware:
 * - MCU: ESP32-C3 (RISC-V)
 * - Display: I2C OLED SSD1306 (72x40) on SDA=GPIO5, SCL=GPIO6
 */

#include <Arduino.h>
#include <WiFi.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <U8g2lib.h>
#include <TOTP.h>
#include "config.h"

// ==================== HARDWARE CONFIGURATION ====================
#define OLED_SDA 5
#define OLED_SCL 6
#define OLED_WIDTH 72
#define OLED_HEIGHT 40

// Display initialization for SSD1306 72x40
U8G2_SSD1306_72X40_ER_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE, /* clock=*/ OLED_SCL, /* data=*/ OLED_SDA);

// ==================== NTP & TIME SYNC ====================
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, NTP_SERVER, 0, 60000); // UTC time, update every 60s

// ==================== TOTP CONFIGURATION ====================
TOTP totp(TOTP_SECRET, TOTP_SECRET_LENGTH);
uint8_t* hmacKey;
uint32_t timeStep = 30; // TOTP time step in seconds

// ==================== STATE MANAGEMENT ====================
bool timeSynced = false;
bool wifiConnected = false;
unsigned long lastCodeUpdate = 0;
char currentCode[7] = "------"; // 6 digits + null terminator
uint32_t currentEpochTime = 0;

// ==================== FUNCTION PROTOTYPES ====================
void connectWiFi();
void syncTime();
void disconnectWiFi();
void updateTOTP();
void drawUI();
uint32_t getEpochTime();
uint8_t getTimeProgress();

// ==================== SETUP ====================
void setup() {
  Serial.begin(115200);
  delay(100);
  
  Serial.println("\n\n=================================");
  Serial.println("    GHOSTKEY v1.0");
  Serial.println("    Offline TOTP Authenticator");
  Serial.println("=================================\n");

  // Initialize I2C with custom pins
  Wire.begin(OLED_SDA, OLED_SCL);
  
  // Initialize display
  u8g2.begin();
  u8g2.setContrast(255); // Maximum brightness
  
  // Show boot screen
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.drawStr(8, 15, "GHOSTKEY");
  u8g2.setFont(u8g2_font_5x7_tr);
  u8g2.drawStr(6, 30, "Syncing...");
  u8g2.sendBuffer();
  
  Serial.println("[BOOT] Display initialized");
  
  // Convert hex secret to bytes
  hmacKey = new uint8_t[TOTP_SECRET_LENGTH];
  for (int i = 0; i < TOTP_SECRET_LENGTH; i++) {
    hmacKey[i] = TOTP_SECRET[i];
  }
  totp = TOTP(hmacKey, TOTP_SECRET_LENGTH);
  
  Serial.println("[BOOT] TOTP module initialized");
  
  // Connect to WiFi and sync time
  connectWiFi();
  syncTime();
  
  // Disconnect WiFi for security and power saving
  disconnectWiFi();
  
  Serial.println("[BOOT] System ready\n");
  
  // Generate first code
  updateTOTP();
}

// ==================== MAIN LOOP ====================
void loop() {
  // Update TOTP code every second
  updateTOTP();
  
  // Draw UI
  drawUI();
  
  // Small delay to prevent excessive updates
  delay(100);
}

// ==================== WIFI CONNECTION ====================
void connectWiFi() {
  Serial.printf("[WIFI] Connecting to %s", WIFI_SSID);
  
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_5x7_tr);
  u8g2.drawStr(2, 12, "Connecting");
  u8g2.drawStr(2, 24, "to WiFi...");
  u8g2.sendBuffer();
  
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    Serial.println("\n[WIFI] Connected!");
    Serial.printf("[WIFI] IP: %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("\n[WIFI] Connection failed!");
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_5x7_tr);
    u8g2.drawStr(2, 15, "WiFi");
    u8g2.drawStr(2, 27, "Failed!");
    u8g2.sendBuffer();
    delay(3000);
  }
}

// ==================== TIME SYNCHRONIZATION ====================
void syncTime() {
  if (!wifiConnected) {
    Serial.println("[NTP] WiFi not connected, cannot sync time");
    return;
  }
  
  Serial.println("[NTP] Syncing time from NTP server...");
  
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_5x7_tr);
  u8g2.drawStr(2, 15, "Syncing");
  u8g2.drawStr(2, 27, "Time...");
  u8g2.sendBuffer();
  
  timeClient.begin();
  
  int attempts = 0;
  while (!timeClient.update() && attempts < 10) {
    Serial.print(".");
    delay(500);
    attempts++;
  }
  
  if (timeClient.update()) {
    timeSynced = true;
    currentEpochTime = timeClient.getEpochTime();
    Serial.println("\n[NTP] Time synced successfully!");
    Serial.printf("[NTP] Epoch time: %lu\n", currentEpochTime);
    
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_5x7_tr);
    u8g2.drawStr(2, 15, "Time");
    u8g2.drawStr(2, 27, "Synced!");
    u8g2.sendBuffer();
    delay(1000);
  } else {
    Serial.println("\n[NTP] Time sync failed!");
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_5x7_tr);
    u8g2.drawStr(2, 15, "Sync");
    u8g2.drawStr(2, 27, "Failed!");
    u8g2.sendBuffer();
    delay(3000);
  }
}

// ==================== WIFI DISCONNECTION ====================
void disconnectWiFi() {
  if (wifiConnected) {
    Serial.println("[WIFI] Disconnecting for security...");
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    wifiConnected = false;
    Serial.println("[WIFI] WiFi disabled");
  }
}

// ==================== GET CURRENT EPOCH TIME ====================
uint32_t getEpochTime() {
  if (timeSynced) {
    // Calculate time offset from boot
    unsigned long currentMillis = millis();
    return currentEpochTime + (currentMillis / 1000);
  }
  return 0;
}

// ==================== UPDATE TOTP CODE ====================
void updateTOTP() {
  uint32_t now = getEpochTime();
  
  if (now == 0) {
    strcpy(currentCode, "ERROR");
    return;
  }
  
  // Check if we're in a new time window
  uint32_t currentWindow = now / timeStep;
  uint32_t lastWindow = lastCodeUpdate / timeStep;
  
  if (currentWindow != lastWindow || lastCodeUpdate == 0) {
    // Generate new TOTP code
    char* newCode = totp.getCode(now);
    
    if (newCode != NULL && strlen(newCode) == 6) {
      strcpy(currentCode, newCode);
      lastCodeUpdate = now;
      
      Serial.printf("[TOTP] New code: %s (valid for %d seconds)\n", 
                    currentCode, timeStep - (now % timeStep));
    } else {
      strcpy(currentCode, "ERROR");
      Serial.println("[TOTP] Code generation failed");
    }
  }
}

// ==================== GET TIME PROGRESS (0-100%) ====================
uint8_t getTimeProgress() {
  uint32_t now = getEpochTime();
  if (now == 0) return 0;
  
  uint32_t secondsInWindow = now % timeStep;
  return (secondsInWindow * 100) / timeStep;
}

// ==================== DRAW USER INTERFACE ====================
void drawUI() {
  u8g2.clearBuffer();
  
  // Check if time is synced
  if (!timeSynced) {
    u8g2.setFont(u8g2_font_5x7_tr);
    u8g2.drawStr(6, 15, "NO TIME");
    u8g2.drawStr(6, 27, "SYNC!");
    u8g2.sendBuffer();
    return;
  }
  
  // --- TOP: "CODE" label ---
  u8g2.setFont(u8g2_font_5x7_tr);
  u8g2.drawStr(20, 8, "CODE");
  
  // --- CENTER: 6-digit TOTP code ---
  u8g2.setFont(u8g2_font_logisoso16_tn); // Large digit font
  
  // Calculate text width for centering
  uint8_t textWidth = u8g2.getStrWidth(currentCode);
  uint8_t xPos = (OLED_WIDTH - textWidth) / 2;
  
  u8g2.drawStr(xPos, 26, currentCode);
  
  // --- BOTTOM: Progress bar ---
  uint8_t progress = getTimeProgress();
  uint8_t barWidth = OLED_WIDTH - 8; // 4px margin on each side
  uint8_t barHeight = 4;
  uint8_t barX = 4;
  uint8_t barY = OLED_HEIGHT - 8;
  
  // Draw progress bar outline
  u8g2.drawFrame(barX, barY, barWidth, barHeight);
  
  // Draw filled portion (depleting from right to left)
  uint8_t fillWidth = barWidth - 4; // Account for frame thickness
  uint8_t remainingWidth = (fillWidth * (100 - progress)) / 100;
  
  if (remainingWidth > 0) {
    u8g2.drawBox(barX + 2, barY + 1, remainingWidth, barHeight - 2);
  }
  
  u8g2.sendBuffer();
}
