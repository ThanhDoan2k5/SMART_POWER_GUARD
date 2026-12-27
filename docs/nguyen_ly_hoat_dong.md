# NGUYÊN LÝ HOẠT ĐỘNG – SMART POWER GUARD

## 1. Tổng quan nguyên lý

SMART POWER GUARD hoạt động dựa trên vi điều khiển **ESP32** làm bộ điều khiển trung tâm. Hệ thống thu thập thông số điện năng từ cảm biến **PZEM-004T V3.0**, giám sát nhiệt độ và độ ẩm trong hộp thiết bị bằng **AHT20**, điều khiển đóng/ngắt **Relay 1 kênh 5V** và trao đổi dữ liệu hai chiều với **Node-RED Dashboard** thông qua giao thức **MQTT**.

Người dùng có thể theo dõi điện áp (V), dòng điện (A), công suất (W), sản lượng điện (kWh), ước tính tiền điện, nhiệt độ/độ ẩm, đồng thời điều khiển bật/tắt thiết bị từ xa qua giao diện web trên máy tính/tablet hoặc trực tiếp bằng nút nhấn vật lý tại chỗ.

## 2. Quy trình khởi động hệ thống

1. Nguồn USB 5V cấp nguồn cho ESP32, module Relay và giao tiếp UART của PZEM-004T; chân `3V3` nuôi cảm biến AHT20.
2. ESP32 khởi tạo chân GPIO cho Relay (`GPIO25`), nút nhấn vật lý (`GPIO14`, `INPUT_PULLUP`), giao tiếp I2C cho **AHT20** (`SDA=22, SCL=21`) và UART2 cho **PZEM-004T V3.0** (`RX=34, TX=16`).
3. Đặt trạng thái an toàn ban đầu cho Relay (`OFF`).
4. Kết nối Wi-Fi và **MQTT Broker (`broker.hivemq.com:1883`)**, đăng ký bản tin Last Will & Testament (`"offline"`) trên topic `spg/thanhdoan2k5/status`.
5. Khi kết nối MQTT thành công, ESP32 gửi `"online"`, đăng ký nhận lệnh điều khiển/ngưỡng quá tải và bắt đầu chu kỳ đo lường.

## 3. Thu thập dữ liệu cảm biến

- **PZEM-004T V3.0 (UART2):** đo điện áp (V), dòng điện (A), công suất tức thời (W) và điện năng tích lũy (kWh) mỗi `2 giây`.
- **AHT20 (I2C):** đo nhiệt độ (°C) và độ ẩm (%) bên trong hộp ổ cắm mỗi `2.5 giây`.

Dữ liệu được đóng gói JSON và gửi lên topic `spg/thanhdoan2k5/state`.

## 4. Điều khiển Relay (từ xa & tại chỗ)

- **Từ xa qua Node-RED Dashboard / MQTT:** người dùng gạt công tắc `Ổ cắm 1` → Node-RED gửi `"ON"` / `"OFF"` lên `spg/thanhdoan2k5/relay/1/set` → ESP32 đóng/ngắt Relay và gửi lại bản tin trạng thái mới để đồng bộ giao diện (cấu hình `decouple` hai chiều).
- **Tại chỗ qua nút nhấn vật lý (`GPIO14`):** ESP32 đọc nút nhấn có chống dội phím `40ms`, đảo trạng thái Relay ngay lập tức (kể cả khi mất mạng) và đồng bộ trạng thái lên Dashboard nếu có kết nối.

## 5. Bảo vệ quá tải & tự reset khi mất kết nối

- **Bảo vệ quá tải:** Người dùng kéo thanh `Ngưỡng ngắt (W)` (`10 – 2000 W`) trên Dashboard. Khi `P > maxPowerW`, ESP32 lập tức ngắt Relay (`OFF`), bật cờ `overload = true` và gửi cảnh báo `⚠️ QUÁ TẢI - ĐÃ NGẮT RELAY` lên Dashboard.
- **Bảo vệ phần cứng:** Cầu chì ống **5A** mắc nối tiếp trên đường dây AC 220V đầu vào bảo vệ ngắn mạch và quá dòng khi mất nguồn điều khiển.
- **Hiển thị an toàn khi Offline:** Khi ESP32 mất nguồn hoặc mất mạng, MQTT Broker tự động phát bản tin LWT `"offline"`. Node-RED nhận `"offline"` sẽ chuyển trạng thái về `🔴 OFFLINE (Mất kết nối)`, gạt `Ổ cắm 1` về `OFF` và reset toàn bộ thông số (`V`, `A`, `W`, `kWh`, `°C`, `%`) về `0`.

## 6. Hướng phát triển

- Mở rộng lên 4 kênh ổ cắm độc lập trên phiên bản PCB KiCad (ESP32-S3).
- Gắn cảnh báo Telegram Bot tự động khi quá tải / quá nhiệt.
- Bổ sung lập lịch hẹn giờ bật/tắt qua NTP và lưu cấu hình bền vững trong NVS.
