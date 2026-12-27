# DANH SÁCH LINH KIỆN – SMART POWER GUARD

## 1. Bộ điều khiển trung tâm

| STT | Linh kiện | Số lượng | Giao tiếp | Chức năng |
|---|---|---:|---|---|
| 1 | ESP32 DevKit (30 chân) | 1 | GPIO, I2C, UART, Wi-Fi | Điều khiển trung tâm, xử lý bảo vệ và kết nối Wi-Fi/MQTT |

## 2. Khối cảm biến

| STT | Linh kiện | Số lượng | Giao tiếp | Chức năng |
|---|---|---:|---|---|
| 1 | PZEM-004T V3.0 (kèm biến dòng CT) | 1 | UART (`RX2/TX2`) | Đo điện áp (V), dòng điện (A), công suất (W) và điện năng tiêu thụ (kWh) |
| 2 | AHT20 | 1 | I2C (`SDA/SCL`) | Giám sát nhiệt độ (°C) và độ ẩm (%) bên trong hộp thiết bị |

## 3. Khối chấp hành & điều khiển tại chỗ

| STT | Linh kiện | Số lượng | Giao tiếp | Chức năng |
|---|---|---:|---|---|
| 1 | Module Relay 1 kênh 5V (Songle `SRD-05VDC-SL-C`, có opto cách ly) | 1 | GPIO | Đóng/ngắt tải đầu ra 220VAC (`10A/250VAC`) |
| 2 | Nút nhấn vật lý (4 chân) | 1 | GPIO (`INPUT_PULLUP`) | Bật/tắt ổ cắm trực tiếp tại chỗ (hoạt động cả khi mất Wi-Fi) |

## 4. Khối nguồn, bảo vệ và linh kiện phụ trợ

| STT | Linh kiện | Số lượng | Chức năng |
|---|---|---:|---|
| 1 | Nguồn USB 5V (cấp qua cổng USB-C của ESP32) | 1 | Cấp nguồn 5V ổn định cho ESP32, Relay và phía UART của PZEM-004T |
| 2 | Cầu chì ống 5A kèm đế nhựa vặn nắp | 1 bộ | Bảo vệ quá dòng / ngắn mạch phần cứng trên đường dây AC 220V |
| 3 | Ổ cắm điện đầu ra Vinakip (`10A / 250VAC`) & phích cắm | 1 bộ | Đấu nối nguồn lưới 220VAC và cấp điện cho thiết bị tải |
| 4 | Domino cầu đấu dây, dây jumper & dây điện mềm | 1 bộ | Đấu nối gọn gàng, cách ly rõ giữa vùng 5V/3.3V và vùng 220VAC |
| 5 | Bo đục lỗ & hộp nhựa cách điện kèm tấm lót ngăn tầng | 1 bộ | Bảo vệ mạch, cách điện hoàn toàn hai tầng điều khiển và công suất |

## 5. Sơ đồ kết nối chân (ESP32 DevKit)

| Thiết bị | Chân thiết bị | Chân ESP32 | Ghi chú |
|---|---|---|---|
| **AHT20** | `VCC` / `GND` / `SDA` / `SCL` | `3V3` / `GND` / `GPIO22` / `GPIO21` | Giao tiếp I2C |
| **PZEM-004T V3.0** | `5V` / `GND` / `TX` / `RX` | `VIN (5V)` / `GND` / `GPIO34` / `GPIO16` | UART2 (đấu chéo `TX↔RX`) |
| **Relay 1 kênh 5V** | `VCC` / `GND` / `IN` | `VIN (5V)` / `GND` / `GPIO25` | Kích mức CAO (`H`) |
| **Nút nhấn vật lý** | 2 chân chéo nhau | `GPIO14` / `GND` | Dùng `INPUT_PULLUP` nội bộ |
