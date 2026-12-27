# SMART POWER GUARD

### Hệ thống ổ cắm thông minh giám sát điện năng, quản lý tải và bảo vệ thiết bị sử dụng IoT

---

## 1. Giới thiệu đề tài

**SMART POWER GUARD** là hệ thống ổ cắm điện thông minh ứng dụng công nghệ IoT, sử dụng vi điều khiển **ESP32** làm bộ điều khiển trung tâm.

Hệ thống giám sát điện áp, dòng điện, công suất, điện năng tiêu thụ (qua **PZEM-004T V3.0**), nhiệt độ/độ ẩm bên trong hộp thiết bị (qua **AHT20**), điều khiển đóng/ngắt ổ cắm từ xa lẫn tại chỗ qua **Relay 1 kênh 5V** và nút nhấn vật lý, đồng thời tự động ngắt tải khi vượt ngưỡng công suất cài đặt trên **Node-RED Dashboard**.

Dữ liệu được trao đổi hai chiều qua giao thức **MQTT** (`broker.hivemq.com:1883`) và hiển thị trực quan trên máy tính hoặc tablet/điện thoại cùng mạng.

## 2. Hình ảnh thực tế & Giao diện Dashboard

### Phần cứng hoàn thiện
| Hộp sản phẩm hoàn thiện | Mạch điều khiển & cảm biến bên trong |
|:---:|:---:|
| ![Hộp sản phẩm](images/hop_san_pham.jpg) | ![Phần cứng thực tế](images/phan_cung_thuc_te.jpg) |

### Giao diện Node-RED Dashboard
| Trạng thái ONLINE (đang chạy tải) | Trạng thái OFFLINE (tự reset về 0) |
|:---:|:---:|
| ![Dashboard Online](images/dashboard_online.png) | ![Dashboard Offline](images/dashboard_offline.png) |

## 3. Sơ đồ khối hệ thống

```mermaid
flowchart TB
    subgraph NETWORK[" "]
        direction TB
        USER["Máy tính /<br/>Tablet / Smartphone"]
        DASH["Node-RED<br/>Dashboard"]
        MQTT["MQTT Broker<br/>(HiveMQ)"]
        WIFI["Wi-Fi 2.4GHz"]
        USER <--> DASH
        DASH <--> MQTT
        MQTT <--> WIFI
    end

    subgraph SENSOR["KHỐI CẢM BIẾN"]
        direction LR
        PZEM["PZEM-004T V3.0<br/>(UART2)"]
        AHT["AHT20<br/>(I2C)"]
    end

    ESP["ESP32 DevKit<br/>(30 chân)"]

    subgraph ACTUATOR["KHỐI CHẤP HÀNH & TẠI CHỖ"]
        direction LR
        RELAY["Relay 1 kênh 5V<br/>(opto cách ly)"]
        BTN["Nút nhấn<br/>vật lý"]
    end

    subgraph POWER["KHỐI NGUỒN & TẢI 220V"]
        direction TB
        SOCKET["Ổ cắm đầu ra<br/>Vinakip 10A/250VAC"]
        AC["Nguồn AC 220V"]
        FUSE["Cầu chì 5A"]
    end

    PZEM <--> ESP
    AHT <--> ESP
    WIFI <--> ESP
    ESP --> RELAY
    BTN --> ESP

    AC --> FUSE
    FUSE --> PZEM
    PZEM --> RELAY
    RELAY --> SOCKET

    classDef network fill:#ffffff,stroke:#64748b,stroke-width:1.5px,color:#222
    classDef sensor fill:#ffffff,stroke:#d946ef,stroke-width:1.3px,color:#222
    classDef control fill:#ffffff,stroke:#64748b,stroke-width:1.5px,color:#222
    classDef actuator fill:#ffffff,stroke:#2dd4bf,stroke-width:1.3px,color:#222
    classDef power fill:#ffffff,stroke:#f97316,stroke-width:1.3px,color:#222

    class USER,DASH,MQTT,WIFI network
    class PZEM,AHT sensor
    class ESP control
    class RELAY,BTN actuator
    class SOCKET,AC,FUSE power

    style SENSOR fill:#fdf4ff,stroke:#e879f9,stroke-width:1px
    style ACTUATOR fill:#f0fdfa,stroke:#2dd4bf,stroke-width:1px
    style POWER fill:#fff7ed,stroke:#f97316,stroke-width:1px
    style NETWORK fill:transparent,stroke:transparent
```

## 4. Phần cứng & Sơ đồ chân

| Linh kiện | Giao tiếp / Chân ESP32 | Chức năng |
|---|---|---|
| **ESP32 DevKit (30 chân)** | Wi-Fi, UART, I2C, GPIO | Điều khiển trung tâm, bảo vệ quá tải và kết nối MQTT |
| **PZEM-004T V3.0 (kèm CT)** | `TX→GPIO34`, `RX→GPIO16`, `5V`, `GND` | Đo điện áp (V), dòng điện (A), công suất (W), điện năng (kWh) |
| **AHT20** | `SDA→GPIO22`, `SCL→GPIO21`, `3V3`, `GND` | Giám sát nhiệt độ (°C) và độ ẩm (%) bên trong hộp |
| **Module Relay 1 kênh 5V** | `IN→GPIO25`, `VCC→VIN (5V)`, `GND` | Đóng/ngắt ổ cắm đầu ra (kích mức CAO `H`, opto cách ly) |
| **Nút nhấn vật lý** | `GPIO14`, `GND` (`INPUT_PULLUP`) | Điều khiển bật/tắt trực tiếp tại chỗ |
| **Cầu chì ống 5A + Ổ Vinakip** | Mắc nối tiếp dây AC 220V | Bảo vệ quá dòng/ngắn mạch phần cứng |
| **Nguồn USB 5V** | Cổng USB-C ESP32 | Cấp nguồn tách biệt an toàn với đường 220VAC |

Chi tiết xem tại [hardware/danh_sach_linh_kien.md](hardware/danh_sach_linh_kien.md) và [docs/nguyen_ly_hoat_dong.md](docs/nguyen_ly_hoat_dong.md).

## 5. Chức năng chính

- **Giám sát điện năng & môi trường thời gian thực:** Hiển thị `Điện áp (V)`, `Dòng điện (A)`, `Công suất (W)`, `Điện năng (kWh)`, `Ước tính tiền điện (VNĐ)`, `Nhiệt độ (°C)` và `Độ ẩm (%)`.
- **Điều khiển từ xa & tại chỗ:** Bật/tắt `Ổ cắm 1` trên Node-RED Dashboard (máy tính/tablet) hoặc qua nút nhấn vật lý trên hộp, đồng bộ trạng thái hai chiều.
- **Bảo vệ quá tải tự động:** Cài đặt `Ngưỡng ngắt (W)` (`10 – 2000 W`) ngay trên Dashboard; khi công suất vượt ngưỡng, ESP32 tự động ngắt Relay và hiển thị `⚠️ QUÁ TẢI - ĐÃ NGẮT RELAY`.
- **Tự động reset khi Offline:** Khi thiết bị mất điện/mất mạng (LWT `"offline"`), toàn bộ đồng hồ trên Dashboard tự động đưa về `0` và công tắc về `OFF`.

## 6. Cấu trúc mã nguồn

- `firmware/`: Mã nguồn **ESP32** (`PlatformIO` + `Arduino Framework`) gồm `platformio.ini`, `src/main.cpp` và mẫu cấu hình Wi-Fi `include/secrets.example.h` (sao chép thành `include/secrets.h`, đã được `.gitignore` bỏ qua).
- `node-red/`: File `flows.json` giao diện **Node-RED Dashboard** (1 kênh ổ cắm, đồng hồ điện năng/nhiệt ẩm, ngưỡng quá tải, tự reset về `0` khi Offline) và hướng dẫn cài đặt `node-red/README.md`.
- `hardware/`: Danh sách linh kiện & sơ đồ đấu nối.
- `docs/`: Nguyên lý hoạt động chi tiết.
- `images/`: Ảnh thực tế phần cứng và giao diện Node-RED Dashboard.

## 7. Tài liệu tham khảo

1. ESP32 Documentation: https://docs.espressif.com/projects/esp-idf/en/stable/esp32/
2. PlatformIO: https://docs.platformio.org/
3. Node-RED: https://nodered.org/docs/
4. MQTT: https://mqtt.org/

## 8. Video Demo thực tế

- [Xem video demo SMART POWER GUARD trên Google Drive](https://drive.google.com/file/d/1Z-SC6SEJIL8zY4Y7c2RJ0ayLrjmQs5xj/view?usp=drivesdk)

