# Voice AI (Xiaozhi) + OpenCat trên một ESP32-S3

Firmware gộp hai phần chạy chung trên ESP32-S3 N16R8 của board DIY (`docs/DIY_S3_PCA9685.md`):

- **Xiaozhi** ([78/xiaozhi-esp32](https://github.com/78/xiaozhi-esp32)) lo Wi-Fi, mic INMP441, loa MAX98357A, wake word và hội thoại với server AI.
- **OpenCat** chạy nguyên bản trong một task riêng (core 1), điều khiển servo và IMU.
- AI ra lệnh cho robot qua các **MCP tool** (`board/opencat-s3/opencat_board.cc`). Tool đẩy lệnh serial của OpenCat (`ksit`, `kwkF`…) vào một hàng đợi an toàn giữa các task (`src/aiBridge.h`).

```
 mic ─► Xiaozhi (core 0) ─► server AI (LLM) ─► gọi tool self.robot.* ─┐
 loa ◄─┘                                                              ▼
                                         aiBridge (StreamBuffer) ─► OpenCat (core 1) ─► PCA9685 ─► servo
```

## Cấu trúc thư mục

| Đường dẫn | Nội dung |
|---|---|
| `xiaozhi-esp32/` | Submodule, chốt ở commit `71add18` |
| `patches/xiaozhi-opencat-board.patch` | Đăng ký board `opencat-s3` trong Kconfig/CMake của Xiaozhi |
| `board/opencat-s3/` | Code board: chân audio, nút BOOT, LED, pin, các MCP tool |
| `components/opencat/` | Đóng gói sketch OpenCat thành component ESP-IDF (Arduino-ESP32 3.3 làm component) |
| `partitions/opencat_16m.csv` | Bảng phân vùng 16 MB, NVS 64 KB |
| `sdkconfig.opencat` | Cấu hình thêm: chọn board, `FREERTOS_HZ=1000`, tắt autostart Arduino |
| `build.sh` | Áp patch, tạo symlink board, gọi `idf.py` |

## Đi dây thêm cho âm thanh

| INMP441 | ESP32-S3 | | MAX98357A | ESP32-S3 |
|---|---|---|---|---|
| WS | GPIO 4 | | DIN | GPIO 7 |
| SCK | GPIO 5 | | BCLK | GPIO 15 |
| SD | GPIO 6 | | LRC | GPIO 16 |
| L/R | GND | | GAIN | để trống (9 dB) |
| VDD | 3V3 | | VIN | 5V (từ Mini-360) |
| GND | GND | | GND | GND |

Loa nối vào cặp `+`/`−` của MAX98357A. Nút BOOT (GPIO 0) trên DevKit dùng để bắt đầu/ngắt hội thoại, và để vào chế độ cài Wi-Fi.

## Build và nạp

Cần **ESP-IDF 6.1** (Xiaozhi không còn hỗ trợ IDF 5.x):

```bash
mkdir -p ~/esp && cd ~/esp
git clone -b release/v6.1 --recursive --shallow-submodules --depth 1 \
    https://github.com/espressif/esp-idf.git esp-idf-v6.1
cd esp-idf-v6.1 && ./install.sh esp32s3
# install.sh không cài cmake/ninja (IDF coi là "optional"); cài bản IDF quản lý:
. ./export.sh && python3 tools/idf_tools.py install cmake ninja

# mỗi lần mở terminal mới
. ~/esp/esp-idf-v6.1/export.sh

cd <repo>
./ai/build.sh                          # build
./ai/build.sh -p /dev/cu.usbserial-XXXX flash monitor
```

Lần build đầu tiên tải thêm các component (Arduino-ESP32 3.3, ESP-SR…) nên sẽ lâu. Firmware này **không** build bằng Arduino IDE được. Bản chỉ có OpenCat (không voice) vẫn build bằng Arduino IDE như trước.

## Lần chạy đầu

1. **Cân chỉnh OpenCat** như bản Arduino (`docs/DIY_S3_PCA9685.md`): Serial Monitor 115200, gửi `c`, chỉnh khớp, gửi `s`. Log của Xiaozhi và OpenCat cùng in ra cổng này.
2. **Cài Wi-Fi**: lần đầu (hoặc nhấn BOOT khi đang khởi động), robot phát hotspot `Xiaozhi-XXXX`. Kết nối vào đó, mở trang cấu hình, chọn Wi-Fi nhà bạn.
3. **Kích hoạt**: robot đọc một mã 6 số. Vào https://xiaozhi.me, tạo agent, thêm thiết bị bằng mã đó.
4. Trên xiaozhi.me, chọn **ngôn ngữ / giọng tiếng Việt** và đặt vai trò cho agent, ví dụ:

   > Bạn là một chú chó robot tên Bít, nói tiếng Việt, vui vẻ. Bạn có thân thể thật: khi người dùng bảo đi, ngồi, nằm, chào… hãy gọi tool `self.robot.*` tương ứng. Nếu pin yếu (`self.robot.get_status`), hãy nói với người dùng là cần sạc.

5. Gọi wake word (mặc định "你好小智", đổi trong `idf.py menuconfig`), hoặc bấm BOOT rồi nói.

## Các tool AI dùng được

| Tool | Tác dụng |
|---|---|
| `self.robot.do_action(action)` | 33 động tác: `stand`, `sit`, `rest`, `hello`, `handshake`, `high_five`, `push_up`, `play_dead`, `pee`, `sniff`, `moonwalk`, `sleep`… (bỏ các động tác nhào lộn vì servo 180°) |
| `self.robot.move(direction, gait, seconds)` | Đi `forward`/`backward`/`left`/`right`/`turn_left`/`turn_right` bằng `walk`/`trot`/`crawl` trong 1–15 giây, rồi đứng lại |
| `self.robot.stop()` | Dừng ngay và đứng yên, kể cả khi đang đi theo lệnh hẹn giờ |
| `self.robot.turn_head(angle)` | Quay đầu −90…90° |
| `self.robot.get_status()` | Điện áp pin, pin yếu không, góc nghiêng, lệnh cuối |
| `self.robot.send_command(command)` | Lệnh serial OpenCat thô (bắt đầu bằng `k`/`m`/`i`/`d`/`q`) cho các trường hợp khác |

Ngoài ra Xiaozhi có sẵn các tool chung (âm lượng, trạng thái thiết bị…). Mức pin cũng được báo lên server qua `GetBatteryLevel`.

Ví dụ câu nói: "Bít ơi, ngồi xuống", "đi tới 5 giây", "quay trái", "chào mọi người đi", "dừng lại", "còn bao nhiêu pin?"

## Giới hạn và lưu ý

- **Chưa chạy thử trên phần cứng.** Đã kiểm tra bằng cách build.
- Khi chạy cùng Xiaozhi, OpenCat **tắt BLE và web server** (Wi-Fi thuộc về Xiaozhi; BLE tốn RAM). App Petoi trên điện thoại không kết nối được, nhưng lệnh qua cáp USB serial vẫn dùng bình thường.
- LED GPIO 48 do Xiaozhi điều khiển (báo trạng thái nghe/nói).
- `turn_left`/`turn_right` dùng skill `vtL`/`vtR` của Bittle (bước tại chỗ). Nếu robot của bạn quay chưa đẹp thì đổi trong `opencat_board.cc`.
- Mic và loa đặt gần servo sẽ thu tiếng động cơ. Nên đặt mic xa servo và hướng ra ngoài.
