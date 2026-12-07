# NGUYÊN LÝ HOẠT ĐỘNG – SMART POWER GUARD

## 1. Tổng quan nguyên lý

SMART POWER GUARD hoạt động dựa trên vi điều khiển **ESP32-S3** làm bộ điều khiển trung tâm. Hệ thống thu thập thông số điện năng từ cảm biến PZEM-004T V3.0, kiểm tra ngưỡng bảo vệ quá tải, điều khiển đóng/ngắt Relay 4 kênh và trao đổi dữ liệu hai chiều với **Node-RED Dashboard** thông qua giao thức **MQTT**.

Người dùng có thể theo dõi điện áp, dòng điện, công suất, sản lượng điện, ước tính tiền điện, đồng thời điều khiển bật/tắt thiết bị từ xa qua giao diện web/điện thoại hoặc trực tiếp bằng nút nhấn vật lý trên ổ cắm.

Hệ thống được thiết kế để các chức năng điều khiển tại chỗ và bảo vệ ngắt quá tải vẫn hoạt động cục bộ ngay cả khi mất kết nối Internet.

## 2. Quy trình khởi động hệ thống

Khi hệ thống được cấp nguồn:

1. Khối nguồn (AC-DC cách ly / DC-DC 5V) cung cấp điện áp 5V ổn định cho ESP32-S3 và module Relay.
2. ESP32-S3 khởi động, khởi tạo các chân GPIO cho Relay và nút nhấn vật lý, đồng thời đọc cấu hình ngưỡng bảo vệ và lịch hẹn giờ đã lưu trong bộ nhớ NVS.
3. Thiết lập trạng thái an toàn ban đầu cho các kênh Relay.
4. Khởi tạo giao tiếp UART và kiểm tra kết nối với module đo điện năng **PZEM-004T V3.0**.
5. Kết nối mạng Wi-Fi, đồng bộ thời gian thực qua giao thức **NTP** và kết nối tới **MQTT Broker**.
6. Bắt đầu chu kỳ đọc dữ liệu điện năng, kiểm tra bảo vệ và giám sát hệ thống.

Nếu không thể kết nối Wi-Fi/MQTT, ESP32-S3 vẫn tiếp tục thực hiện chức năng đo điện năng, bảo vệ quá tải và nhận lệnh từ nút nhấn vật lý tại chỗ.

## 3. Quy trình thu thập dữ liệu và đồng bộ thời gian

### 3.1. Đo điện năng

**PZEM-004T V3.0** được lắp trên đường dây nguồn tổng đầu vào để đo các thông số điện:

- Điện áp (V).
- Dòng điện (A).
- Công suất tức thời (W).
- Điện năng tiêu thụ tích lũy (kWh).
- Tần số lưới điện (Hz).
- Hệ số công suất (PF).

Dữ liệu được truyền về ESP32-S3 thông qua giao tiếp **UART**. ESP32-S3 kiểm tra tính hợp lệ, chuẩn hóa dữ liệu và gửi lên MQTT Broker theo chu kỳ.

### 3.2. Đồng bộ thời gian NTP & Lập lịch

Sau khi kết nối Wi-Fi, ESP32-S3 đồng bộ giờ chuẩn thông qua máy chủ **NTP**.

Dựa trên thời gian thực từ NTP và bảng lịch bật/tắt lưu trong bộ nhớ Flash (NVS), ESP32-S3 tự động kích hoạt đóng/ngắt các kênh Relay đúng khung giờ đã cài đặt mà không cần gắn thêm mạch RTC rời.

## 4. Quy trình truyền dữ liệu MQTT

Sau khi thu thập và xử lý dữ liệu, ESP32-S3 đóng gói thông tin thành bản tin MQTT (định dạng JSON) và gửi đến MQTT Broker.

Node-RED đăng ký nhận (subscribe) các topic tương ứng để hiển thị trên Dashboard và tính toán ước tính tiền điện.

Các dữ liệu truyền tải chính:

- Trạng thái bật/tắt của từng kênh Relay (1–4).
- Điện áp (V), dòng điện (A), công suất (W), điện năng (kWh), tần số (Hz), hệ số công suất.
- Ngưỡng bảo vệ hiện tại và trạng thái cảnh báo quá tải.
- Trạng thái kết nối thiết bị (LWT / Online-Offline).

Người dùng có thể gửi lệnh điều khiển, cài đặt ngưỡng quá tải hoặc cài đặt lịch hẹn giờ từ Dashboard; Node-RED phát bản tin qua MQTT Broker để ESP32-S3 tiếp nhận và lưu vào NVS.

## 5. Quy trình điều khiển Relay

Hệ thống hỗ trợ điều khiển linh hoạt từ hai nguồn:

### 5.1. Điều khiển từ xa qua Node-RED Dashboard / MQTT
1. Người dùng nhấn nút bật/tắt kênh ổ cắm trên Node-RED Dashboard.
2. Node-RED gửi bản tin lệnh đến MQTT Broker.
3. ESP32-S3 nhận lệnh qua MQTT, kiểm tra điều kiện an toàn (không bị khóa do quá tải).
4. Nếu hợp lệ, ESP32-S3 xuất tín hiệu GPIO đóng/ngắt kênh Relay tương ứng và gửi bản tin xác nhận trạng thái mới về lại Dashboard.

### 5.2. Điều khiển tại chỗ qua nút nhấn vật lý
1. Người dùng nhấn nút vật lý gắn trên hộp ổ cắm (đã xử lý chống dội phím).
2. ESP32-S3 đảo trạng thái kênh Relay tương ứng ngay lập tức.
3. Nếu đang có kết nối MQTT, ESP32-S3 gửi trạng thái mới lên để đồng bộ giao diện Node-RED Dashboard.

## 6. Quy trình bảo vệ quá tải và cảnh báo

ESP32-S3 liên tục so sánh giá trị dòng điện và công suất đo được từ PZEM-004T V3.0 với ngưỡng an toàn đã cấu hình:

1. Khi dòng điện hoặc công suất vượt ngưỡng cho phép, ESP32-S3 phát hiện trạng thái quá tải.
2. Hệ thống **tự động ngắt Relay** ngay lập tức tại chỗ để bảo vệ thiết bị và đường dây.
3. ESP32-S3 gửi bản tin trạng thái cảnh báo quá tải kèm thông số tại thời điểm ngắt lên MQTT Broker.
4. **Node-RED Dashboard** hiển thị thông báo cảnh báo và đồng thời gọi **Telegram Bot** gửi tin nhắn cảnh báo tức thời đến điện thoại người dùng.

> **Lưu ý:** Chức năng bảo vệ bằng phần mềm chỉ mang tính hỗ trợ giám sát và ngắt tải thông minh, không thay thế cầu chì hoặc aptomat bảo vệ quá dòng/ngắn mạch độc lập.

## 7. Quy trình hoạt động khi mất Internet

Khi hệ thống bị mất kết nối Wi-Fi hoặc gián đoạn kết nối tới MQTT Broker:

1. ESP32-S3 phát hiện mất kết nối và chuyển sang chế độ tự động kết nối lại ở nền (non-blocking).
2. Việc đọc cảm biến PZEM-004T V3.0 và **tự động ngắt Relay khi quá tải** vẫn hoạt động liên tục.
3. **Nút nhấn vật lý tại chỗ** vẫn điều khiển bật/tắt ổ cắm bình thường.
4. Khi kết nối Wi-Fi/MQTT được khôi phục, ESP32-S3 tự động đồng bộ lại thời gian NTP và cập nhật trạng thái hiện tại lên Node-RED Dashboard.

## 8. Hướng phát triển

Sau khi hoàn thiện phiên bản đồ án môn học, hệ thống có thể mở rộng thêm:

- Đo công suất độc lập cho từng ổ cắm thay vì đo tổng đầu vào.
- Tích hợp thêm cảm biến nhiệt độ/độ ẩm (như AHT20) bên trong hộp ổ cắm để giám sát quá nhiệt.
- Bổ sung mạch đồng hồ thời gian thực (DS3231 RTC) để duy trì lịch hẹn giờ khi mất mạng dài ngày.
- Nghiên cứu kết nối dự phòng bằng module SIM 4G LTE khi mất Wi-Fi.
