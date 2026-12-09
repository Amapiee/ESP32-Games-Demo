# ESP-8BIT — Máy chơi game cầm tay trên ESP32

    Dự án máy chơi game retro 8-bit chạy trên vi điều khiển **ESP32** (`esp32dev`), sử dụng màn hình OLED **SSD1306
    128×64** (I2C) và hệ điều hành thời gian thực **FreeRTOS** đa nhân.

    ---

    ## Tính năng hiện tại

    ### 1. Hệ thống & Kiến trúc (Core)
    - **Đa nhiệm FreeRTOS phân tách 2 nhân (Dual-core):**
      - **Core 0:**
        - `inputTask` (Priority 4, 200 Hz / 5 ms): Quét 8 nút bấm (chống dội 4 mẫu = 20 ms) và đọc Joystick analog
        qua ADC1 12-bit.
        - `renderTask` (Priority 2, ~30 FPS / 33 ms): Vẽ khung hình lên màn hình OLED SSD1306 qua I2C.
        - `feedbackTask` (Priority 1): Xử lý phản hồi phần cứng (LED, dự phòng cho buzzer) thông qua EventGroup
        (`EVT_HIT`, `EVT_SCORE`, `EVT_WIN`, `EVT_NAV`, `EVT_SELECT`).
      - **Core 1:**
        - `gameTask` (Priority 3, ~60 Hz / 16 ms): Cập nhật logic game và hệ điều hành console, đồng bộ với
        `renderTask` bằng Mutex.
    - **Console OS (`Console`):**
      - Quản lý các màn hình: **Menu chọn game**, **Playing**, **Pause**, và **Settings (Options)**.
      - Hỗ trợ combo giữ `START + SELECT` để thao tác nhanh trong hệ thống.
      - Không phụ thuộc phần cứng/FreeRTOS, có thể biên dịch và test độc lập trên PC (`host_test`).
    - **Lưu trữ bền vững (NVS Storage):**
      - Tự động lưu và khôi phục cài đặt riêng của từng game vào bộ nhớ flash (NVS).
      - Ghi nhớ game chơi gần nhất (`storageLoadLastGame` / `storageSaveLastGame`).
    - **Kiến trúc "Băng game" (Cartridge `Game`):**
      - Dễ dàng thêm game mới bằng cách kế thừa lớp `Game` (tham khảo `src/games/stub_game.h`) và đăng ký trong
      `src/core/registry.cpp`.
    - **Mạng (Đang phát triển):**
      - Có sẵn khung `network.h` / `network.cpp` để mở rộng chế độ 2 người chơi qua ESP-NOW (hiện đang tắt trong
      `main.cpp`).

    ### 2. Danh sách Game tích hợp (`src/games/`)
    1. **PONG (`pong`):**
       - Người chơi (trái) đấu với AI (phải).
       - Có màn hình **Options** lưu NVS với 4 tùy chỉnh: Chế độ điều khiển (`SET_CONTROL`), Độ khó AI
       (`SET_AI_LEVEL`), Tốc độ bóng (`SET_BALL_SPEED`), Điểm thắng (`SET_WIN_SCORE`).
    2. **TETRIS (`tetris`):**
       - Bàn chơi chuẩn 10×20 ô, 7 loại mảnh (tetromino), 4 góc xoay.
       - Hỗ trợ **Ghost piece** (bóng xem trước vị trí rơi) và **Hard-drop**.
       - Điều khiển: `LEFT`/`RIGHT` di chuyển, `UP`/`A` xoay, `DOWN` soft-drop, `B` hard-drop.
    3. **PAC-MAN (`pacman`):**
       - Bản đồ 21×14 ô, 3 hồn ma với AI tham lam, viên năng lượng làm hồn ma sợ hãi, hệ thống 3 mạng và tính điểm.
       - Điều khiển: D-pad hoặc Joystick để di chuyển.

    ---

    ## Phần cứng & Sơ đồ nối dây (`src/config.h`)

    ### Màn hình OLED SSD1306 (I2C, 128×64, địa chỉ `0x3C`)
    | Chân OLED | Chân ESP32 |
    | :--- | :--- |
    | VCC / VDD | `3V3` |
    | GND | `GND` |
    | SDA | `GPIO 21` |
    | SCL | `GPIO 22` |

    ### Nút bấm (nối xuống `GND`, dùng `INPUT_PULLUP`)
    | Nút | Chân ESP32 |
    | :--- | :--- |
    | UP | `GPIO 16` |
    | DOWN | `GPIO 17` |
    | LEFT | `GPIO 18` |
    | RIGHT | `GPIO 19` |
    | A | `GPIO 23` |
    | B | `GPIO 25` |
    | START | `GPIO 26` |
    | SELECT | `GPIO 27` |

    ### Joystick Analog & LED
    - **Joystick X:** `GPIO 35` (ADC1)
    - **Joystick Y:** `GPIO 34` (ADC1)
    - **LED phản hồi:** `GPIO 2`
    *(Mặc định `JOY_AS_DPAD = false` để tránh nhiễu khi chưa gắn joystick; có thể bật trong `src/config.h`.)*

    ---

    ## Cài đặt & Build (PlatformIO)

    1. Mở thư mục dự án bằng **VS Code** có cài extension **PlatformIO IDE**.
    2. Thư viện phụ thuộc (tự động cài qua `platformio.ini`):
       - `adafruit/Adafruit GFX Library`
       - `adafruit/Adafruit SSD1306`
    3. Nhấn **Build** và **Upload** lên board `esp32dev`.
    4. Mở **Serial Monitor** ở tốc độ `115200` baud để xem log khởi động (`ESP-8BIT console started.`).

    ---

    ## Cấu trúc thư mục chính

    ```text
    ESP32-game/
    ├── platformio.ini          # Cấu hình PlatformIO, thư viện, filter bỏ legacy/
    ├── src/
    │   ├── config.h            # Cấu hình chân GPIO, thông số FreeRTOS & thời gian
    │   ├── main.cpp            # Khởi tạo phần cứng, NVS và 4 FreeRTOS tasks
    │   ├── core/
    │   │   ├── console.*       # Quản lý Menu, Pause, Settings, vòng đời game
    │   │   ├── display.*       # Khởi tạo & render OLED SSD1306
    │   │   ├── events.h        # Định nghĩa bitmask sự kiện (EVT_*)
    │   │   ├── feedback.*      # Task điều khiển LED/phản hồi theo sự kiện
    │   │   ├── game.h          # Lớp cơ sở Game & struct Setting
    │   │   ├── input.*         # Đọc nút bấm (debounce) & Joystick ADC
    │   │   ├── network.*       # Khung kết nối multiplayer (chờ phát triển)
    │   │   ├── registry.*      # Danh sách các game được nạp vào máy
    │   │   ├── runner.cpp      # Triển khai gameTask
    │   │   └── storage.*       # Lưu/đọc cài đặt và game gần nhất qua NVS
    │   └── games/
    │       ├── pong.*          # Game Pong
    │       ├── tetris.*        # Game Tetris
    │       ├── pacman.*        # Game Pac-Man
    │       └── stub_game.h     # Mẫu chuẩn để tạo game mới