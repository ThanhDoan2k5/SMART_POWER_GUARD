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
3. Mở giao diện điều khiển tại: **`http://localhost:1880/ui`**.

## 3. Danh sách MQTT Topic (`broker.hivemq.com:1883`)
| Topic | Chiều | Nội dung |
|---|---|---|
| `spg/thanhdoan2k5/relay/1/set` .. `4/set` | Node-RED → ESP32 | `"ON"` hoặc `"OFF"` |
| `spg/thanhdoan2k5/relay/all/set` | Node-RED → ESP32 | `"ON"` hoặc `"OFF"` (cả 4 kênh) |
| `spg/thanhdoan2k5/config/max_power` | Node-RED → ESP32 | Số nguyên ngưỡng quá tải (W), ví dụ `"1500"` |
| `spg/thanhdoan2k5/state` | ESP32 → Node-RED | JSON: `{"r1":0,"r2":0,"r3":0,"r4":0,"v":0,"i":0,"p":0,"e":0,"t":0,"h":0,"overload":false}` |
| `spg/thanhdoan2k5/status` | ESP32 → Node-RED | `"online"` / `"offline"` (LWT) |

*(Để gắn cảnh báo Telegram, chỉ cần cài thêm `node-red-contrib-telegrambot` rồi nối vào ngõ ra số 13 của node **Parse State JSON**, chỗ node `Cảnh báo (nối Telegram tại đây)`).*
