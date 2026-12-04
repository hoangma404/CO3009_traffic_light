# Hệ thống đèn giao thông hai tuyến

Dự án môn **CO3009 – Vi xử lý – Vi điều khiển** xây dựng bộ điều khiển đèn giao thông cho hai tuyến đường trên board **NUCLEO-F103RB** (STM32F103RB, ARM Cortex-M3). Hệ thống có ba chế độ vận hành, đọc nhiệt độ và độ ẩm từ cảm biến DHT20, đồng thời hiển thị trạng thái trên LCD 16×2.

## Chức năng

- **Tự động (AUTO):** Hai tuyến luân phiên qua các pha R1/G2 → R1/Y2 → G1/R2 → Y1/R2. Cấu hình mặc định: Xanh 3 giây, Vàng 2 giây, Đỏ 5 giây.
- **Bằng tay (MANUAL):** Người dùng nhấn nút để chuyển lần lượt qua bốn cặp pha.
- **Chỉnh thời gian (TUNING):** Chọn và tăng/giảm thời gian Đỏ, Xanh, Vàng. Cấu hình hợp lệ khi Xanh ≥ 2 giây, Vàng ≥ 1 giây, Đỏ ≤ 99 giây và Đỏ = Xanh + Vàng.
- **Đo môi trường:** DHT20 được đọc theo chu kỳ 2 giây; LCD hiển thị nhiệt độ và độ ẩm khi có dữ liệu hợp lệ.
- **Lọc nút nhấn:** Các nút ngoài được cấu hình active-low và chống dội 30 ms.

Thời gian chỉnh trong TUNING chỉ được lưu trong RAM; sau khi reset, hệ thống trở về giá trị mặc định.

## Phần cứng và kết nối

| Thiết bị/tín hiệu | Chân trên board | Ghi chú |
|---|---|---|
| Đèn tuyến 1 | PB3 (TL1_A), PB5 (TL1_B) | Hai tín hiệu điều khiển |
| Đèn tuyến 2 | PB4 (TL2_A), PB10 (TL2_B) | Hai tín hiệu điều khiển |
| BTN_1, BTN_2 | PA8 (D7), PA9 (D8) | Nút ngoài, active-low |
| BTN_3, BTN_4 | PC7 (D9), PB6 (D10) | Nút ngoài, active-low |
| Nút USER | PC13 | Trên board |
| LED LD2 | PA5 | Sáng khi BTN_1 được nhấn |
| DHT20 và LCD | I2C1: PB8 (SCL), PB9 (SDA) | 100 kHz; địa chỉ 7-bit: DHT20 `0x38`, LCD `0x21` |

LCD 16×2 dùng bộ điều khiển tương thích HD44780, giao tiếp qua bộ mở rộng I²C PCF8574.

## Thiết kế phần mềm

TIM2 tạo tick 10 ms. Scheduler chạy các tác vụ tuần tự, không tiền nhiệm, dùng mảng tĩnh sắp theo thời điểm chạy với delay tương đối. Hàm `SCH_Update` xử lý mỗi tick với độ phức tạp O(1); các thao tác thêm/xóa tác vụ cần tìm và sắp xếp lại danh sách.

Các module chính:

- `scheduler`: lập lịch tác vụ.
- `software_timer`: bộ định thời phần mềm cho các pha đèn.
- `button`: đọc, lọc dội và ghi nhận thao tác nút.
- `traffic_light`: điều khiển trạng thái hai cụm đèn.
- `fsm_automatic`, `fsm_manual`, `fsm_tuning`: máy trạng thái cho ba chế độ.
- `dht20`, `env_display`: đọc cảm biến và cập nhật dữ liệu môi trường lên LCD.
- `lcd`: điều khiển LCD qua I²C.

## Build và nạp chương trình

### Build và nạp chương trình trên board NUCLEO-F103RB bằng STM32CubeIDE:

1. Clone repository:

   ```bash
   git clone https://github.com/hoangma404/CO3009_traffic_light.git
   ```

2. Trong STM32CubeIDE, chọn **File → Open Projects from File System** và mở thư mục dự án.
3. Kiểm tra cấu hình board NUCLEO-F103RB và **SYS → Debug: Serial Wire**.
4. Kết nối board qua USB, chọn **Project → Build Project** (hoặc `Ctrl+B`).
5. Chọn **Run** để nạp và chạy chương trình.

## Cách vận hành

Sau khi cấp nguồn hoặc reset, hệ thống khởi động ở AUTO: tuyến 1 Đỏ, tuyến 2 Xanh. LCD dòng đầu hiển thị chế độ/trạng thái và thời gian còn lại; dòng thứ hai hiển thị dữ liệu DHT20 nếu hợp lệ.

| Chế độ | Thao tác |
|---|---|
| AUTO | Nhấn **BTN_1 (D7)** để chuyển sang MANUAL. |
| MANUAL | Nhấn **BTN_2 (D8)** để chuyển pha; nhấn **BTN_1 (D7)** để vào TUNING. |
| TUNING | **BTN_2 (D8)** chọn Đỏ/Xanh/Vàng; **BTN_3 (D9)** tăng; **BTN_4 (D10)** giảm. Nhấn **BTN_1 (D7)** hoặc **USER (PC13)** để kiểm tra và lưu cấu hình hợp lệ, sau đó trở về AUTO. |

Nếu cấu hình thời gian không hợp lệ, LCD báo lỗi và hệ thống tiếp tục ở TUNING để chỉnh lại.

## Cấu trúc thư mục

```text
CO3009_traffic_light/
├── .settings/
├── Core/
│   ├── Inc/       # Các tệp header (.h)
│   ├── Src/       # main.c, scheduler, driver và ba FSM
│   └── Startup/   # Mã khởi động STM32
├── Drivers/       # Thư viện HAL và CMSIS
├── docs/          # Bốn sơ đồ FSM
├── .cproject
├── .gitignore
├── .mxproject
├── .project
├── STM32F103RBTX_FLASH.ld
└── traffic_light.ioc
```

## Nhóm thực hiện

- **Ma Đức Hoàng:** Cấu hình ngoại vi, scheduler, button, LCD, DHT20 và tích hợp tác vụ.
- **Vũ Đại Dương:** Software timer, điều khiển đèn, các FSM và sơ đồ trạng thái.

## Demo

[Video demo hệ thống](https://drive.google.com/file/d/1ixkWgspHyvYz0mzU5Sla6-xMtZGa6DoS/view?usp=sharing)
