# DANH SÁCH LINH KIỆN – SMART POWER GUARD

## 1. Bộ điều khiển trung tâm

| STT | Linh kiện | Số lượng | Giao tiếp | Chức năng |
|---|---|---:|---|---|
| 1 | ESP32-S3 N16R8 | 1 | GPIO, UART, Wi-Fi | Điều khiển trung tâm, xử lý logic và kết nối mạng |

## 2. Khối cảm biến

| STT | Linh kiện | Số lượng | Giao tiếp | Chức năng |
|---|---|---:|---|---|
| 1 | PZEM-004T V3.0 | 1 | UART | Đo điện áp, dòng điện, công suất, tần số, hệ số công suất và điện năng (kWh) |

## 3. Khối chấp hành & điều khiển tại chỗ

| STT | Linh kiện | Số lượng | Giao tiếp | Chức năng |
|---|---|---:|---|---|
| 1 | Module Relay 4 kênh 5V (`CW-022`, Songle `SRD-05VDC-SL-C`, opto `PC817`) | 1 | GPIO | Đóng/ngắt độc lập tối đa 4 kênh tải (có opto cách ly) |
| 2 | Nút nhấn vật lý | 1–4 | GPIO | Bật/tắt ổ cắm trực tiếp tại chỗ (hoạt động cả khi mất Wi-Fi) |

## 4. Khối nguồn, bảo vệ và linh kiện phụ trợ

| STT | Linh kiện | Số lượng | Chức năng |
|---|---|---:|---|
| 1 | Mạch hạ áp DC-DC XL4005 (`XL4005E1`) | 1 | Hạ áp xuống 5V ổn định cho khối Relay và hệ thống |
| 2 | IC ổn áp tuyến tính AMS1117 (gắn mặt sau mạch) | 1 | Ổn áp 3.3V cho mạch điều khiển / ngoại vi |
| 3 | Điện trở 1kΩ & Diode bảo vệ | 5 điện trở, 4 diode | Hạn dòng, bảo vệ ngược cực / bảo vệ tín hiệu trên bo |
| 4 | Domino cầu đấu dây (7 chân, 3 chân) & Jack JST 4 chân | 1 bộ | Đấu nối nguồn, nút nhấn và cảm biến rời (PZEM-004T) |
| 5 | Ổ cắm điện đầu ra | 1–4 | Cấp điện cho thiết bị tải |
| 6 | Nguồn AC-DC cách ly (tùy chọn khi đóng hộp 220V) | 1 | Cấp nguồn DC đầu vào từ lưới 220VAC |
| 7 | Cầu chì | 1 bộ | Bảo vệ quá dòng trên đường dây AC 220V |
| 8 | Vỏ hộp cách điện | 1 | Bảo vệ mạch và đảm bảo an toàn cho người sử dụng |
| 9 | Bo mạch nguyên mẫu / PCB | 1 | Kết nối các linh kiện trên mạch |

## 5. Lưu ý kỹ thuật

- **Mức logic UART cho PZEM-004T V3.0:** ESP32-S3 sử dụng mức logic **3.3V** (không chịu được 5V trực tiếp trên chân GPIO). Khi nối UART với PZEM-004T V3.0, cần cấp nguồn 3.3V cho phần giao tiếp opto của PZEM (hoặc dùng mạch chia áp / chuyển mức logic ở chân RX của ESP32-S3).
- **Cách ly và chống nhiễu EMI:** Tách biệt rõ ràng vùng điện áp lưới 220VAC và vùng điện áp thấp 3.3V/5V; đi dây tải AC tránh xa module ESP32-S3 để hạn chế nhiễu đóng/ngắt Relay gây reset vi điều khiển.
- **Định mức tải của Relay:** Kiểm tra định mức tiếp điểm Relay (10A/250VAC) để sử dụng với tải có công suất phù hợp.
- **Lưu trữ cấu hình:** Ngưỡng bảo vệ quá tải và lịch hẹn giờ (đồng bộ NTP) được lưu vào bộ nhớ Flash (NVS) của ESP32-S3 để không bị mất khi cúp điện.
