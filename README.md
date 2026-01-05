# GHOSTKEY 👻🔑

**A minimal, secure, offline TOTP authenticator for ESP32-C3**

Small enough to be invisible on your desk, but provides skeleton key access to your digital life.

## Features

✨ **One-Time WiFi Sync** - Connects once to sync time via NTP, then disconnects for security  
🔒 **Offline Operation** - Runs completely disconnected after initial sync  
📱 **Clean UI** - Large, readable 6-digit codes with visual countdown  
⚡ **Low Power** - WiFi disabled after sync to maximize battery life  
🎯 **Purpose-Built** - Designed specifically for ESP32-C3 Super Mini with 0.42" OLED

## Hardware Requirements

- **MCU**: ESP32-C3 Super Mini (RISC-V architecture)
- **Display**: 0.42" OLED (SSD1306, 72x40 resolution)
  - I2C: SDA on GPIO 5, SCL on GPIO 6

## Software Setup

### 1. Install PlatformIO

This project uses PlatformIO for easy dependency management and building.

- [VS Code Extension](https://platformio.org/install/ide?install=vscode)
- Or [PlatformIO CLI](https://platformio.org/install/cli)

### 2. Configure Your Credentials

Edit `config.h` and replace:

```cpp
#define WIFI_SSID     "YourWiFiSSID"
#define WIFI_PASSWORD "YourWiFiPassword"
```

### 3. Set Up Your TOTP Secret

Get your Base32 secret from your authenticator service, then convert to HEX:

**Option A: Online Tool**
1. Go to [cryptii.com/pipes/base32-to-hex](https://cryptii.com/pipes/base32-to-hex)
2. Paste your Base32 secret
3. Copy the hex output

**Option B: Python**
```python
import base64
secret = "JBSWY3DPEHPK3PXP"  # Your Base32 secret
hex_bytes = base64.b32decode(secret)
print(", ".join([f"0x{b:02X}" for b in hex_bytes]))
```

Update in `config.h`:
```cpp
#define TOTP_SECRET_LENGTH 20  // Byte count
const uint8_t TOTP_SECRET[TOTP_SECRET_LENGTH] = {
    0x48, 0x65, 0x6C, 0x6C, 0x6F, // Your hex bytes here
    // ...
};
```

### 4. Build and Upload

```bash
# Build the project
pio run

# Upload to device
pio run --target upload

# Monitor serial output
pio device monitor
```

Or use the PlatformIO IDE buttons in VS Code.

## Usage

1. **Power On** - Device shows "Syncing..." on OLED
2. **WiFi Connection** - Connects to your network (one time)
3. **Time Sync** - Fetches accurate time from NTP server
4. **WiFi Disconnect** - Automatically disconnects for security
5. **TOTP Display** - Shows 6-digit code with countdown bar

### Display Layout

```
┌──────────────┐
│     CODE     │  ← Label
│   123456     │  ← Large 6-digit code
│              │
│ ████████░░░  │  ← Progress bar (depletes)
└──────────────┘
```

## Security Notes

⚠️ **Important**: Add `config.h` to `.gitignore` to avoid committing secrets!

```bash
echo "config.h" >> .gitignore
```

The device:
- Only connects to WiFi during boot for time sync
- Disconnects immediately after synchronization
- Operates completely offline for TOTP generation
- Stores TOTP secret in device memory (never transmitted)

## Libraries Used

- **U8g2** - OLED display driver by olikraus
- **TOTP** - Time-based OTP by Luca Dentella
- **NTPClient** - Network time sync

## Troubleshooting

### Display Not Working
- Verify I2C pins: SDA=GPIO5, SCL=GPIO6
- Check I2C address (default 0x3C for SSD1306)
- Ensure display is 72x40 resolution

### WiFi Connection Fails
- Double-check SSID and password in `config.h`
- Verify 2.4GHz network (ESP32 doesn't support 5GHz)
- Check serial monitor for error messages

### Wrong TOTP Codes
- Ensure secret key is correctly converted from Base32 to HEX
- Verify `TOTP_SECRET_LENGTH` matches your key length
- Check NTP sync was successful (serial monitor)

### Time Drift
- Reset device periodically to resync time
- For production use, consider adding RTC module

## License

MIT License - Feel free to modify and use for your projects!

## Credits

Created for fast-paced, associative thinkers who need reliable 2FA without the bulk.

---

**Stay secure. Stay minimal. Stay ghost.** 👻
