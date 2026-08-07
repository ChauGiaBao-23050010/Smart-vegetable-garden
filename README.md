# 🌱 Smart Vegetable Garden - Hệ Thống Vườn Rau Thông Minh (ESP32 & ERa IoT)

Hệ thống giám sát môi trường và tự động hóa chăm sóc vườn rau tích hợp cảnh báo an toàn cháy nổ, sử dụng vi điều khiển **ESP32**, giao tiếp màn hình **LCD 16x2 (I2C)** và nền tảng đám mây **ERa IoT**.

---

## 🚀 Tính Năng Chính

* 🛡️ **Báo Cháy Khẩn Cấp (Ưu tiên số 1):** Phát hiện ngọn lửa qua cảm biến hồng ngoại, lập tức kích hoạt còi báo động, nháy LED đỏ và **ngắt toàn bộ điện** (Bơm, Quạt, Đèn) để đảm bảo an toàn tuyệt đối.
* 💧 **Tưới Tiêu Tự Động:** Đo độ ẩm đất liên tục, tự động bật máy bơm khi đất bị khô cạn.
* ❄️ **Điều Hòa Nhiệt Độ:** Theo dõi nhiệt độ không khí qua cảm biến DHT11, tự động bật quạt tản nhiệt khi trời quá nóng.
* 💡 **Bù Sáng Tự Động:** Cảm biến quang trở LDR phát hiện trời tối để tự động bật đèn bù quang hợp cho cây.
* 📊 **Giám Sát Đa Kênh:** Hiển thị trạng thái trực quan tại chỗ qua màn hình LCD 16x2 và đồng bộ dữ liệu thời gian thực lên bảng điều khiển **ERa IoT Dashboard**.

---

## 🛠️ Sơ Đồ Phần Cứng & Phân Bổ Chân (Pinout)

### 1. Cảm biến (Inputs)
| Linh kiện | Chân ESP32 | Loại tín hiệu | Mô tả |
| :--- | :--- | :--- | :--- |
| Cảm biến Lửa | `GPIO 32` | Analog (AO) | Phát hiện ngọn lửa (`fireValue < 1500`) |
| Cảm biến Độ ẩm đất | `GPIO 33` | Analog (AO) | Đo độ ẩm đất (`soilValue > 2500` là khô) |
| Cảm biến Ánh sáng (LDR) | `GPIO 34` | Analog (AO) | Đo độ sáng môi trường (`lightValue > 3000` là tối) |
| Cảm biến DHT11 | `GPIO 4` | Digital (1-wire) | Đo Nhiệt độ (`temp`) & Độ ẩm không khí (`hum`) |

### 2. Thiết bị điều khiển (Outputs)
| Thiết bị | Chân ESP32 | Logic kích | Mô tả |
| :--- | :--- | :--- | :--- |
| LED Đỏ | `GPIO 25` | HIGH | Cảnh báo sự cố cháy |
| LED Xanh | `GPIO 27` | HIGH | Báo trạng thái an toàn |
| Relay 1 - Kênh 1 | `GPIO 19` | Active HIGH | Điều khiển Đèn bù sáng |
| Relay 1 - Kênh 2 | `GPIO 18` | Active HIGH | Điều khiển Còi báo cháy |
| Relay 2 - Kênh 1 | `GPIO 26` | Active LOW | Điều khiển Máy bơm nước |
| Relay 2 - Kênh 2 | `GPIO 13` | Active LOW | Điều khiển Quạt làm mát |
| Màn hình LCD 16x2 | `GPIO 21 (SDA)` / `GPIO 22 (SCL)` | I2C (`0x27`) | Hiển thị thông số & trạng thái |

---

## 📚 Thư Viện Sử Dụng (Arduino IDE)

Để biên dịch và nạp code cho dự án, cần cài đặt các thư viện sau:
* `Wire.h` (Thư viện chuẩn giao tiếp I2C)
* `LiquidCrystal_I2C` (Điều khiển màn hình LCD qua I2C)
* `DHT sensor library` by Adafruit (Đọc dữ liệu từ DHT11)
* `ERa` (Kết nối và truyền dữ liệu lên ERa IoT Platform)

---

## 📄 Hướng Dẫn Nạp Code

1. Mở file `Smart_vegetable_garden.ino` bằng **Arduino IDE**.
2. Chọn Board: **ESP32 Dev Module**.
3. Cài đặt các thư viện phụ thuộc ở mục trên.
4. Cấu hình thông số Wi-Fi và ERa Auth Token (nếu có).
5. Biên dịch (Verify) và tiến hành nạp code (Upload) vào bo mạch ESP32.
