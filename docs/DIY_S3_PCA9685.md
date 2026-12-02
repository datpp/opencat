# OpenCatEsp32 trên board tự build: ESP32-S3 + PCA9685 + GY-521

Board `DIY_S3_PCA9685`. Khi compile cho ESP32-S3, firmware tự chọn board này.
Đã compile thử (Arduino-ESP32 core 3.3.11). **Chưa chạy thử trên phần cứng thật.**

## Linh kiện

| Linh kiện | Vai trò |
|---|---|
| ESP32-S3-DevKitC-1 N16R8 | MCU |
| PCA9685 | Điều khiển 9 servo qua I2C (0x40) |
| GY-521 (MPU6050) | IMU, I2C (0x68) |
| 9 × MG90S **loại 180° (định vị)** | Khớp. **Không dùng loại 360° quay liên tục**: loại này không giữ được góc |
| RCWL-1601 | Cảm biến siêu âm (Trig/Echo) |
| Pin 2S Li-ion + mạch bảo vệ 2S, sạc IP2326 | Nguồn |
| Mini560 5V (nên dùng 2 con) | Nguồn servo |
| Mini-360 | Nguồn 5V cho ESP32-S3 (và MAX98357A về sau) |
| KCD1-101 | Công tắc nguồn chính |
| Điện trở 20k + 10k | Chia áp đo pin (**bắt buộc**, xem bên dưới) |
| Buzzer thụ động (tuỳ chọn) | Tiếng bíp |

## Đi dây

| Chân ESP32-S3 | Nối tới |
|---|---|
| GPIO 8 (SDA) | PCA9685 SDA, GY-521 SDA |
| GPIO 9 (SCL) | PCA9685 SCL, GY-521 SCL |
| 3V3 | PCA9685 VCC, GY-521 VCC |
| GND | GND chung của mọi module (**bắt buộc nối chung GND với nguồn servo**) |
| GPIO 10 | GY-521 INT (tuỳ chọn, code hiện tại chưa dùng) |
| GPIO 11 | RCWL-1601 Trig |
| GPIO 12 | RCWL-1601 Echo (RCWL-1601 chạy được 3,3V; cấp 3V3 cho nó) |
| GPIO 1 | Điểm giữa cầu chia áp: Pin+ → 20k → **GPIO 1** → 10k → GND |
| GPIO 2 | Đầu vào analog dự phòng (`XQ` quick demo dùng làm nút chạm) |
| GPIO 14 | Buzzer thụ động (tuỳ chọn) |
| GPIO 17 / 18 | Serial2 RX / TX (để Raspberry Pi hoặc máy khác điều khiển qua `XS`) |
| GPIO 48 | LED RGB trên board (DevKitC-1 v1.0; bản v1.1 là GPIO 38) |

Giữ trống cho phần âm thanh sau này (đi dây kiểu Xiaozhi):

| INMP441 | | MAX98357A | |
|---|---|---|---|
| WS | GPIO 4 | DIN | GPIO 7 |
| SCK | GPIO 5 | BCLK | GPIO 15 |
| SD | GPIO 6 | LRC | GPIO 16 |
| L/R | GND | SD | để trống / 3V3 |

Không dùng các chân: 0, 3, 45, 46 (strapping), 19, 20 (USB), 26–37 (flash + PSRAM octal), 43, 44 (UART0, cổng USB "COM").

### Servo: khớp N cắm vào kênh N của PCA9685

| Kênh | Khớp |
|---|---|
| 0 | Đầu (quay ngang) |
| 8 / 9 / 10 / 11 | Vai: trước trái / trước phải / sau phải / sau trái |
| 12 / 13 / 14 / 15 | Gối: trước trái / trước phải / sau phải / sau trái |

## Nguồn

```
Pin 2S (7,4–8,4V) ── KCD1-101 ──┬── Mini560 #1 (5V) ── PCA9685 V+ (servo)
                                ├── Mini560 #2 (5V) ── (chia bớt servo nếu dùng 2 con)
                                ├── Mini-360 (5V) ──── ESP32-S3 chân 5V
                                └── cầu chia 20k/10k ── GPIO 1
```

- Servo **không** lấy nguồn từ ESP32 hoặc từ 3V3.
- Nên thêm tụ 470–1000 µF ở cổng V+ của PCA9685 để chống sụt áp khi servo khởi động.
- **Đo pin là bắt buộc.** Firmware đọc GPIO 1. Nếu áp dưới 4,8V (chưa nối cầu chia, hoặc chỉ cắm USB) thì báo `Low power ... The robot won't move.` và **khoá servo**. Đây là tính năng bảo vệ của OpenCat.

## Nạp firmware

Arduino IDE, board **ESP32S3 Dev Module**, core **esp32 by Espressif 3.x**:

| Mục | Giá trị |
|---|---|
| Flash Size | 16MB (128Mb) |
| PSRAM | OPI PSRAM |
| Partition Scheme | 16M Flash (3MB APP/9.9MB FATFS) |
| USB CDC On Boot | Disabled |

Thư viện cần cài (Library Manager): **WebSockets** (Markus Sattler), **ArduinoJson** (Benoit Blanchon).

Cắm cáp vào cổng **COM/UART** của DevKitC (không phải cổng "USB"). Mở Serial Monitor ở 115200.

## Lần chạy đầu và cân chỉnh

1. Lần đầu nạp, firmware hỏi qua Serial Monitor có reset cân chỉnh khớp và IMU không. Trả lời `Y`, để robot nằm yên khi cân chỉnh IMU.
2. **Chưa lắp chân.** Gửi `c`: mọi servo về tư thế cân chỉnh. Lúc này mới gắn càng servo và chân, theo tư thế cân chỉnh của Bittle (vai thẳng đứng, gối vuông góc).
3. Chỉnh tinh từng khớp: `c8 5` (khớp 8 thêm 5°), `c12 -3`... Xong gửi `s` để lưu.
4. Thử: `kup` (đứng), `ksit`, `kwkF` (đi tới), `d` (nghỉ, nhả servo).
5. Nếu robot nghiêng ngược khi giữ thăng bằng (GY-521 gắn ngược 180°), bỏ comment `#define IMU_ROTATE_180` trong `OpenCatEsp32.ino`.

## Giới hạn so với Bittle chính hãng

- **Servo 180° thay cho 270°.** Điểm giữa đã được chỉnh lại cho servo 180° (`middleShift` trong `src/OpenCat.h`). Còn 14/93 skill bị cắt góc, chủ yếu nhào lộn: `flip`, `bf`, `ff`, `rc` (tự lật dậy), `hi`, `pu1`... Các dáng đi, ngồi, đứng, nằm không bị ảnh hưởng.
- **Không có Bluetooth Classic** trên S3, chỉ BLE. App Petoi trên điện thoại vẫn kết nối qua BLE.
- Tắt các module Petoi không có trên board: voice Grove, PIR, cảm biến chạm, ánh sáng, IR đôi, camera Mu.
- Ultrasonic: bật bằng lệnh `XU`.
