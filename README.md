# 🔵 AeroLink

<p align="center">
  <b>An open-source Wi-Fi extender for ESP32 boards, with a glassmorphism web dashboard.</b>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/BY-Aarav-000000?style=for-the-badge&logo=github" alt="By Aarav">
  <img src="https://img.shields.io/badge/ESP32-NATIVE-FF6F00?style=for-the-badge&logo=espressif" alt="ESP32">
  <img src="https://img.shields.io/badge/LICENCE-MIT-00C853?style=for-the-badge" alt="MIT">
</p>

---

AeroLink turns an ESP32 board into a wireless range extender with a **modern web interface**. Built from the ground up by **Aarav** ([@agra-aarav15](https://github.com/agra-aarav15)).


---

## 💰 Why AeroLink?

| Commercial Extender | AeroLink (ESP32) |
|---------------------|------------------|
| $50–$150+ | **~$6–$15** (ESP32 board) |
| Locked firmware | **Open source (MIT)** |
| Basic UI | **Glassmorphism dashboard** |
| Cloud-dependent | **Runs fully local** |
| Vendor abandonware | **You can self-host and patch it** |

An inexpensive way to extend Wi-Fi coverage. Built for everyone.

> **📦 [Download Latest Firmware](https://github.com/agra-aarav15/Aerolink/releases/latest)** — Complete flash packages for all boards

---

## ✨ Features

| Feature | Description |
|---------|-------------|
| 🌐 **Wi-Fi Extension** | Extend your existing Wi-Fi network |
| 🎨 **Glassmorphism UI** | Pure black + frosted glass dashboard with smooth animations |
| 📡 **Network Scanner** | Scan and connect to available networks |
| 🛡️ **Firewall (ACL)** | Fine-grained access control rules |
| 🔀 **Port Forwarding** | Map external ports to internal devices |
| 📊 **DHCP Reservations** | Assign static IPs to connected devices |
| 🔧 **OTA Updates** | Update firmware over-the-air from the web dashboard |
| 📱 **Mobile-First** | Beautiful on phones, tablets, and desktops |
| 🏠 **Home Assistant** | MQTT integration with HA auto-discovery |
| 🔌 **Ethernet Uplink** | WT32-ETH01 support for wired uplinks |

## 📱 Supported Hardware

| Board | Status |
|-------|--------|
| ESP32 | ✅ Full Support |
| ESP32-S2 | ✅ Full Support |
| ESP32-S3 | ✅ Full Support |
| ESP32-C5 | ✅ Full Support |
| ESP32-C6 | ✅ Full Support |
| WT32-ETH01 | ✅ Ethernet Uplink |

## 🚀 Quick Start

> **📱 Works on both phone and laptop — no PC required!**

### Step 1: Download Firmware
Go to [**Releases**](https://github.com/agra-aarav15/Aerolink/releases/latest) → download the **`aerolink-<your-board>-flash.zip`** for your ESP32 board.

### Step 2: Extract the Zip
Unzip to get 4 files:
```
bootloader.bin          → flash at 0x0
partition-table.bin     → flash at 0x8000
ota_data_initial.bin    → flash at 0xe000
aerolink.bin            → flash at 0x20000
```

### Step 3: Flash from Phone or Laptop

**📱 On Phone:**
1. Install **ESP Flash Tool** from Play Store / App Store
2. Connect ESP32 via USB (use OTG adapter for Android)
3. Select all 4 files and set their addresses as shown above
4. Tap **Flash** → wait for completion

**💻 On Laptop:**
```bash
git clone https://github.com/agra-aarav15/AeroLink.git
cd AeroLink
pip install esptool
esptool.py --port /dev/ttyUSB0 --baud 460800 write_flash \
  0x0 bootloader.bin \
  0x8000 partition-table.bin \
  0xe000 ota_data_initial.bin \
  0x20000 aerolink.bin
```

### Step 4: Connect
1. Connect to **`AeroLink`** WiFi network
2. Open **`http://192.168.4.1`** in browser
3. Done! 🎉

> **Future Updates:** After first flash, update wirelessly via **⚙️ Config → OTA Update** in the web dashboard. Just upload `aerolink.bin` only.

---

## 🏗️ Build from Source

### ESP-IDF v5.5+
```bash
git clone https://github.com/agra-aarav15/AeroLink.git
cd AeroLink
idf.py set-target esp32
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

### PlatformIO
```bash
pio run -e esp32dev -t upload
```

### UI harness

The `.uitest` harness is not a full test suite. It compiles the page templates with
`gcc -Werror=format` to check format specifiers, renders sample pages to `.uitest/out/`,
and runs small unit tests of firmware logic (ACL rules, DHCP reservations, port-map
routing and OTA manifest validation).

```bash
gcc -Werror=format -Icomponents/http_server -I.uitest/stubs .uitest/test.c -o uitest && ./uitest
gcc -Icomponents/acl/include -I.uitest/stubs .uitest/test_acl.c -o test_acl && ./test_acl
gcc -Iinclude -Icomponents/acl/include -I.uitest/stubs .uitest/test_dhcp.c -o test_dhcp && ./test_dhcp
gcc -Iinclude -I.uitest/stubs .uitest/test_routing.c -o test_routing && ./test_routing
gcc -Icomponents/http_server/include -I.uitest/stubs .uitest/test_ota_manifest.c -o test_ota_manifest && ./test_ota_manifest
```

## 📂 Project Structure

```
AeroLink/
├── components/
│   ├── http_server/         # Web server + dashboard UI
│   │   └── pages/           # All dashboard page templates
│   ├── cmd_router/          # Router command interface
│   ├── cmd_system/          # System command interface
│   ├── acl/                 # Access control lists
│   ├── dhcpserver/          # Custom DHCP server
│   ├── remote_console/      # Remote telnet console
│   ├── oled_display/        # OLED display support
│   ├── pcap_capture/        # Packet capture
│   ├── syslog/              # Syslog client
│   └── mqtt_ha/             # MQTT Home Assistant
├── main/                    # Main application (aerolink.c)
├── include/                 # Header files
├── .github/workflows/       # CI/CD build pipeline
└── README.md
```

## 📜 Licence

MIT Licence — see [LICENCE](LICENCE) for details.

## Credits

| Role | Name |
|------|------|
| Creator & Developer | [Aarav](https://github.com/agra-aarav15) |
| Framework | [Espressif ESP-IDF](https://github.com/espressif/esp-idf) |

---

<p align="center">
  <b>Built with ❤️ by <a href="https://github.com/agra-aarav15">Aarav</a></b><br>
  <sub>AeroLink — The Future of Wi-Fi Extension</sub>
</p>
