# Node-RED Dashboard – SMART POWER GUARD

## 1. Cài đặt Dashboard (chỉ làm 1 lần)
Mở PowerShell và chạy:
```powershell
cd $HOME\.node-red
npm install node-red-dashboard
```

## 2. Chạy Node-RED & Import Flow
```powershell
node-red
```
1. Mở trình duyệt vào `http://localhost:1880`.
2. Bấm biểu tượng **Menu (`≡`)** góc trên phải → **Import** → chọn file `d:\IOT_APPS_DEV\SMART_POWER_GUARD\node-red\flows.json` → **Import** → bấm **Deploy**.
3. Mở giao diện điều khiển tại: **`http://localhost:1880/ui`** (hoặc `http://<IP-LAN-may-tinh>:1880/ui` trên điện thoại / tablet cùng Wi-Fi).

## 3. Danh sách MQTT Topic (`broker.hivemq.com:1883`)
| Topic | Chiều | Nội dung |
|---|---|---|
| `spg/thanhdoan2k5/relay/1/set` | Node-RED → ESP32 | `"ON"` hoặc `"OFF"` |
| `spg/thanhdoan2k5/config/max_power` | Node-RED → ESP32 | Ngưỡng ngắt quá tải (W), dải `10 – 2000 W` |
| `spg/thanhdoan2k5/state` | ESP32 → Node-RED | JSON: `{"r1":0,"r2":0,"r3":0,"r4":0,"v":0,"i":0,"p":0,"e":0,"t":0,"h":0,"overload":false}` |
| `spg/thanhdoan2k5/status` | ESP32 → Node-RED | `"online"` / `"offline"` (LWT) |

- **Tự động reset khi mất kết nối (`offline`):** Khi nhận bản tin LWT `"offline"` trên topic `status`, Node-RED tự động đưa công tắc `Ổ cắm 1` về `OFF` và reset toàn bộ thông số (`Điện áp`, `Dòng điện`, `Công suất`, `Tiêu thụ`, `Nhiệt độ`, `Độ ẩm`) về `0` để tránh hiển thị dữ liệu cũ.
- *(Để gắn cảnh báo Telegram, cài thêm `node-red-contrib-telegrambot` rồi nối vào ngõ ra số 10 của node **Parse State JSON**, chỗ node `Cảnh báo (nối Telegram tại đây)`).*
