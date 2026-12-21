# SMART POWER GUARD

### Hệ thống ổ cắm thông minh giám sát điện năng, quản lý tải và bảo vệ thiết bị sử dụng IoT

---

## 1. Giới thiệu đề tài

SMART POWER GUARD là hệ thống ổ cắm điện thông minh ứng dụng công nghệ IoT, sử dụng vi điều khiển **ESP32-S3** làm bộ điều khiển trung tâm.

Hệ thống hướng đến khả năng giám sát điện năng tiêu thụ, ước tính tiền điện, điều khiển thiết bị điện từ xa lẫn tại chỗ, lập lịch hoạt động qua NTP, và tự động ngắt tải kèm cảnh báo qua Node-RED Dashboard / Telegram khi xảy ra quá tải.

Dữ liệu được trao đổi thông qua giao thức MQTT và hiển thị trên Node-RED Dashboard, cho phép người dùng theo dõi và điều khiển hệ thống từ máy tính hoặc điện thoại thông minh.

Phiên bản đồ án sử dụng bo điều khiển ESP32-S3 kết hợp module Relay 4 kênh 5V, hỗ trợ mở rộng tối đa bốn ổ cắm độc lập.

## 2. Đặt vấn đề

Trong cuộc sống hiện nay, các thiết bị điện như máy tính, laptop, quạt, đèn và các thiết bị gia dụng thường được sử dụng đồng thời.

Tuy nhiên, người dùng còn gặp một số khó khăn:

- Khó theo dõi lượng điện năng tiêu thụ và chi phí điện theo thời gian thực.
- Không thể điều khiển bật/tắt ổ cắm từ xa khi đi vắng.
- Khó phát hiện kịp thời tình trạng quá tải hoặc tiêu thụ điện bất thường để ngắt nguồn an toàn.
- Thiếu chức năng hẹn giờ tự động bật/tắt thiết bị theo lịch sinh hoạt.

Xuất phát từ những nhu cầu thực tế trên, đề tài **SMART POWER GUARD** được đề xuất nhằm phát triển một hệ thống ổ cắm thông minh có khả năng giám sát, quản lý và bảo vệ thiết bị điện thông qua Internet.

## 3. Mục tiêu đề tài

- Thiết kế hệ thống điều khiển trung tâm sử dụng ESP32-S3.
- Đo điện áp, dòng điện, công suất, tần số, hệ số công suất và điện năng tiêu thụ bằng PZEM-004T V3.0.
- Điều khiển đóng/ngắt tối đa 4 kênh ổ cắm thông qua module Relay 4 kênh 5V (hỗ trợ cả điều khiển từ xa và nút nhấn vật lý tại chỗ).
- Tự động ngắt Relay bảo vệ khi quá tải (quá dòng / quá công suất) và gửi cảnh báo tức thời lên Node-RED Dashboard & Telegram.
- Lập lịch bật/tắt tự động bằng thời gian đồng bộ qua NTP, lưu cấu hình vào bộ nhớ NVS.
- Trao đổi dữ liệu qua giao thức MQTT và xây dựng giao diện giám sát, ước tính tiền điện trên Node-RED Dashboard.

## 4. Sơ đồ khối hệ thống

Sơ đồ khối tổng thể hệ thống:

```mermaid
flowchart TB

    %% COT TRUYEN THONG
    subgraph NETWORK[" "]
        direction TB
        USER["Máy tính /<br/>Smartphone"]
        TELEGRAM["Cảnh báo<br/>Telegram"]
        DASH["Node-RED<br/>Dashboard"]
        MQTT["MQTT Broker<br/>Online"]
        WIFI["Wi-Fi"]

        USER <--> DASH
        DASH --> TELEGRAM
        DASH <--> MQTT
        MQTT <--> WIFI
    end

    %% KHOI CAM BIEN
    subgraph SENSOR["KHỐI CẢM BIẾN"]
        direction LR
        PZEM["PZEM-004T V3.0"]
    end

    %% DIEU KHIEN TRUNG TAM
    ESP["ESP32-S3 N16R8"]

    %% KHOI CHAP HANH
    subgraph ACTUATOR["KHỐI CHẤP HÀNH & TẠI CHỖ"]
        direction LR
        RELAY["Relay 4 kênh 5V"]
        BTN["Nút nhấn<br/>tại chỗ"]
    end

    %% KHOI NGUON VA TAI
    subgraph POWER["KHỐI NGUỒN VÀ TẢI"]
        direction TB
        SOCKET["4 ổ cắm đầu ra"]
        AC["Nguồn AC 220V"]
        PROTECT["Cầu chì bảo vệ +<br/>Đo điện năng"]
    end

    %% KET NOI CAM BIEN
    PZEM <--> ESP

    %% KET NOI MANG
    WIFI <--> ESP

    %% KET NOI CHAP HANH
    ESP --> RELAY
    BTN --> ESP

    %% DUONG DIEN LUC
    AC --> PROTECT
    PROTECT --> RELAY
    RELAY --> SOCKET

    %% DINH DANG
    classDef network fill:#ffffff,stroke:#64748b,stroke-width:1.5px,color:#222
    classDef sensor fill:#ffffff,stroke:#d946ef,stroke-width:1.3px,color:#222
    classDef control fill:#ffffff,stroke:#64748b,stroke-width:1.5px,color:#222
    classDef actuator fill:#ffffff,stroke:#2dd4bf,stroke-width:1.3px,color:#222
    classDef power fill:#ffffff,stroke:#f97316,stroke-width:1.3px,color:#222

    class USER,TELEGRAM,DASH,MQTT,WIFI network
    class PZEM sensor
    class ESP control
    class RELAY,BTN actuator
    class SOCKET,AC,PROTECT power

    style SENSOR fill:#fdf4ff,stroke:#e879f9,stroke-width:1px
    style ACTUATOR fill:#f0fdfa,stroke:#2dd4bf,stroke-width:1px
    style POWER fill:#fff7ed,stroke:#f97316,stroke-width:1px
    style NETWORK fill:transparent,stroke:transparent
```

Hệ thống gồm các khối chính:

1. Khối giám sát, hiển thị và cảnh báo (Node-RED Dashboard & Telegram).
2. Khối truyền thông (Wi-Fi & MQTT Broker).
3. Khối điều khiển trung tâm (ESP32-S3 N16R8).
4. Khối cảm biến đo lường (PZEM-004T V3.0).
5. Khối chấp hành & điều khiển tại chỗ (Relay 4 kênh 5V & Nút nhấn vật lý).
6. Khối nguồn và tải (Nguồn AC-DC / DC-DC, cầu chì bảo vệ và 4 ổ cắm đầu ra).

## 5. Phần cứng sử dụng

| Linh kiện | Chức năng |
|---|---|
| ESP32-S3 N16R8 | Điều khiển trung tâm, xử lý logic và kết nối Wi-Fi/MQTT |
| PZEM-004T V3.0 | Đo điện áp, dòng điện, công suất, điện năng (kWh) qua UART |
| Module Relay 4 kênh 5V | Đóng/ngắt độc lập 4 kênh tải (có opto cách ly) |
| Cảm biến nhiệt độ & độ ẩm (`DHT11` / `AHT20`) | Giám sát nhiệt độ và độ ẩm bên trong hộp thiết bị |
| Nút nhấn vật lý | Điều khiển bật/tắt trực tiếp tại chỗ (kể cả khi mất mạng) |
| Mạch hạ áp DC-DC XL4005 + IC ổn áp AMS1117 | Cấp nguồn 5V cho Relay và 3.3V cho ngoại vi/điều khiển (kết hợp nguồn AC-DC cách ly khi đóng hộp 220V) |
| Linh kiện phụ trợ (điện trở 1kΩ, diode, domino, jack JST) | Hạn dòng, bảo vệ tín hiệu và đấu nối nguồn, nút nhấn, PZEM-004T |
| Cầu chì & Vỏ hộp cách điện | Bảo vệ quá dòng phần cứng và cách điện an toàn |

## 6. Chức năng hệ thống

### 6.1. Giám sát điện năng & Ước tính tiền điện
Đo điện áp (V), dòng điện (A), công suất (W), tần số (Hz), hệ số công suất (PF) và điện năng tiêu thụ (kWh) thông qua PZEM-004T V3.0; hiển thị biểu đồ và ước tính chi phí tiền điện trên Node-RED Dashboard.

### 6.2. Điều khiển ổ cắm (Từ xa & Tại chỗ)
Điều khiển đóng/ngắt từng kênh Relay từ xa qua Node-RED Dashboard / MQTT, đồng thời hỗ trợ nút nhấn vật lý trực tiếp trên mạch và đồng bộ trạng thái hai chiều.

### 6.3. Bảo vệ quá tải & Cảnh báo
Cho phép cài đặt ngưỡng công suất / dòng điện tối đa từ Dashboard (lưu vào NVS của ESP32-S3). Khi phát hiện vượt ngưỡng, ESP32-S3 tự động ngắt Relay cục bộ ngay lập tức và gửi cảnh báo lên Node-RED Dashboard lẫn Telegram.

### 6.4. Lập lịch hoạt động qua NTP
Đồng bộ thời gian thực qua Internet bằng giao thức NTP để thực hiện lịch hẹn giờ bật/tắt ổ cắm tự động; cấu hình lịch được lưu bền vững trong bộ nhớ Flash (NVS).

## 7. Công nghệ sử dụng

- ESP32-S3 (Wi-Fi tích hợp, bộ nhớ NVS).
- Arduino Framework.
- VS Code và PlatformIO.
- Giao thức MQTT & MQTT Broker Online.
- Node-RED Dashboard.
- Telegram Bot (gửi cảnh báo quá tải).
- Giao thức NTP (Network Time Protocol).
- Giao tiếp UART (ESP32-S3 ↔ PZEM-004T V3.0).
- GitHub.

## 8. Nguyên lý hoạt động

PZEM-004T V3.0 thu thập các thông số điện năng trên đường dây tải và gửi về ESP32-S3 qua giao tiếp UART.

ESP32-S3 liên tục kiểm tra ngưỡng bảo vệ quá tải, kiểm tra lịch hẹn giờ (theo thời gian NTP) và đọc trạng thái nút nhấn vật lý để điều khiển module Relay 4 kênh. Dữ liệu đo lường và trạng thái ổ cắm được đóng gói gửi qua MQTT Broker lên Node-RED Dashboard để hiển thị và tính tiền điện.

Khi người dùng thao tác trên Node-RED Dashboard, lệnh được gửi qua MQTT về ESP32-S3 để đóng/ngắt Relay. Khi xảy ra quá tải hoặc mất kết nối Internet, cơ chế tự ngắt bảo vệ và điều khiển bằng nút nhấn vật lý vẫn hoạt động bình thường tại chỗ.

## 9. Phạm vi thực hiện (Đồ án môn học)

| Giai đoạn | Nội dung |
|---|---|
| Giai đoạn 1 | Thiết kế phần cứng, nguồn 5V, kết nối ESP32-S3 với Relay 4 kênh và nút nhấn vật lý |
| Giai đoạn 2 | Tích hợp PZEM-004T V3.0 qua UART để đo điện năng và xử lý ngưỡng bảo vệ quá tải |
| Giai đoạn 3 | Kết nối MQTT, xây dựng Node-RED Dashboard, ước tính tiền điện và cảnh báo Telegram |
| Giai đoạn 4 | Lập lịch hẹn giờ qua NTP, lưu cấu hình NVS, đóng hộp hoàn chỉnh và đo kiểm thực tế |

## 10. Yêu cầu an toàn

Do hệ thống sử dụng điện lưới 220VAC, thiết kế cần có cầu chì, thiết bị bảo vệ quá dòng phù hợp, cách điện giữa vùng điện áp thấp và vùng điện lưới, nguồn AC-DC cách ly và vỏ bảo vệ chống tiếp xúc trực tiếp.

Các chức năng bảo vệ bằng phần mềm không thay thế thiết bị bảo vệ điện độc lập.

## 11. Cấu trúc mã nguồn hiện tại

- `firmware/`: Mã nguồn ESP32-S3 (PlatformIO + Arduino Framework) điều khiển 4 kênh Relay (`GPIO 18, 3, 9, 10` trên bo đục lỗ test; `GPIO 4, 5, 6, 7` trên PCB đặt in), đọc cảm biến `DHT11` (`GPIO 5`), hỗ trợ 4 nút nhấn vật lý (`GPIO 1, 2, 42, 41`) và đồng bộ MQTT hai chiều. Cấu hình Wi-Fi đặt trong `firmware/include/secrets.h` (sao chép từ `secrets.example.h`, không đẩy lên GitHub).
- `node-red/`: File `flows.json` giao diện Node-RED Dashboard (điều khiển 4 ổ cắm, nút Bật/Tắt tất cả, đồng hồ điện năng/nhiệt ẩm, ngưỡng bảo vệ quá tải) và hướng dẫn sử dụng `node-red/README.md`.

## 12. Tài liệu tham khảo

1. ESP32-S3: https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/
2. PlatformIO: https://docs.platformio.org/
3. Node-RED: https://nodered.org/docs/
4. MQTT: https://mqtt.org/
5. https://www.studocu.vn/vn/document/truong-dai-hoc-cong-nghiep-ha-noi/trang-bi-dien/thiet-ke-o-cam-dien-thong-minh-dieu-khien-qua-wifi/53039093
6. https://mattervn.com/o-cam-thong-minh-wifi/
