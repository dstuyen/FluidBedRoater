# dst Fluid Bed Roaster – DIY hot-air coffee roaster (ESP32 + Artisan)

> Bilingual document: **English first**, **Tiếng Việt** below.
> Updated 2026-12-06

---

# PART A – ENGLISH

## ⚠️ A0. Safety warning – read first

This is a **DIY project that uses 220 V mains power and air temperatures above 250 °C.**

- Build it **only if you are competent with mains electrical work**. Wrong wiring can cause electric shock or fire.
- Roasting produces **dry chaff, which is highly flammable**, and **smoke**. Roast in a ventilated place, keep a fire extinguisher nearby.
- **Never leave the roaster unattended** while it is powered, even when roasting automatically (Playback).
- The firmware has many safety interlocks, but **firmware cannot protect against hardware failures** (for example an SSR that fails short and keeps the heater on). See section A3.
- Everything here is provided **"as is", without any warranty**. **You build and use it at your own risk.** The author is not responsible for any damage, injury or loss.

## A1. What is this?

A home **fluid bed (hot-air) coffee roaster** built from stainless steel tri-clamp parts, a ceramic honeycomb heater and an HP server fan, controlled by an **ESP32** and the free roasting software **[Artisan](https://artisan-scope.org)**.

Main features:

- **ET / BT** measurement with two **MAX31856** thermocouple amplifiers (type K).
- **PI control of air temperature (ET)** in the firmware; Artisan sets the target (SV) and fan speed.
- **Artisan over USB or WiFi** (Modbus TCP) – same firmware, USB has priority.
- **Playback** of a previous roast: tested roasts repeat the reference with **BT within ±1 °C** and **first crack at the same second**.
- **WiFi set from a phone** (`ESP32-WIFI` setup page) – no passwords in the code.
- **Web Dashboard** for monitoring and diagnosis.
- **Layered safety**: sensor faults, over-temperature latches, fan interlock, Artisan connection timeout, watchdog.
- Full **bilingual documentation** (English / Vietnamese).

## A2. Documentation

| File | Content |
|---|---|
| `00.Readme.md` | this file – overview, safety, quick start, license |
| [`01.Readme.Firmware.md`](01.Readme.Firmware.md) | firmware: structure, states, PID, communication (USB / Modbus), WiFi, Dashboard, safety interlocks, build, tests |
| [`02.Readme.ArtisanSetting.md`](02.Readme.ArtisanSetting.md) | Artisan settings (USB and WiFi files), buttons, sliders, playback, alarms, roasting procedure, troubleshooting |
| [`03.Readme.Mechanical.md`](03.Readme.Mechanical.md) | mechanical design: air path, parts list, dimensions, sensor positions, maintenance |
| [`04.Readme.Hardwares.md`](04.Readme.Hardwares.md) | electrical / electronics: block diagram, components, pin map, heater and fan circuits, grounding |

## A3. Project status and known gaps

The roaster is in **regular use** (Kenya and Brazil Cerrado, 200–250 g batches).

**Not finished yet – please read before building:**

| Item | Status | Why it matters |
|---|---|---|
| **Mechanical high-limit thermostat** in series with the heater | ❌ **not installed yet – MUST be added** | the only protection if the SSR fails short-circuit (heater stuck ON) |
| Real airflow sensing (fan tach / pressure switch) | ❌ | firmware only knows the **commanded** fan speed |
| Insulated (ungrounded) thermocouple probes | ⚠️ | probes touching the earthed frame cause sensor faults |


## A4. Repository structure

*(Example – adjust to the actual folders.)*

```
├── 00.Readme.md
├── 01.Readme.Firmware.md
├── 02.Readme.ArtisanSetting.md
├── 03.Readme.Mechanical.md
├── 04.Readme.Hardwares.md
├── LICENSE                     (MIT – code)
├── Roaster/
│   └── Roaster.ino             firmware (ESP32)
├── Artisan Setting/
│   ├── Roaster-USB.aset        Artisan settings – USB
│   └── Roaster-WiFi-Modbus.aset Artisan settings – WiFi Modbus
├── Drawings/
│   ├── Mechanical.drawio
│   └── Hardwares.drawio
└── RoastProfiles/              example roast logs (.alog)
```

## A5. Quick start

1. **Build the hardware** – see `03` (mechanical) and `04` (electrical). Install the high-limit thermostat.
2. **Arduino IDE 2.x**, board *ESP32 Dev Module*, ESP32 core 3.x. Install libraries: **Adafruit MAX31856**, **modbus-esp8266** (Alexander Emelianov), **WiFiManager** (tzapu).
3. **Upload** `Roaster/Roaster.ino` (close Artisan first).
4. **WiFi:** on first boot the ESP32 opens WiFi **`ESP32-WIFI`**. Connect with a phone → *Configure WiFi* → choose your network, password and static IP (default `192.168.1.250`) → *Save*.
5. **Artisan:** *Help → Load Settings* → `Roaster-WiFi-Modbus.aset` (WiFi) or `Roaster-USB.aset` (USB, COM port).
6. **Dry run without beans:** fan 30 %, SV 100 °C → heater runs, ET follows SV. Run the test list in `01`, section A12.
7. Roast following `02`, section A11.

Dashboard: `http://192.168.1.250` (or the IP you set).

## A6. Results

- Playback of a reference roast (Kenya, 200 g): BT difference **< 1 °C** at every minute, first crack **at the same second** (6:48), weight loss 12.5 % vs 13.0 % (drop 12 s earlier).
- Artisan over WiFi: RSSI −58 dBm, no missed readings; WiFi loss → heater off in ~6 s, automatic recovery.

## A7. Roadmap

- Mechanical high-limit thermostat (priority).
- Firmware W5: independent ET/BT update, sensor faults shown in red on the Dashboard.
- Fan tach / airflow sensing.
- ESP32 access-point mode to roast where no WiFi exists.
- Dedicated 5 V supply for the ESP32.

## A8. License

- **Firmware / source code:** [MIT License](https://opensource.org/licenses/MIT) – see `LICENSE`.
- **Documentation and drawings** (`*.md`, `*.drawio`, photos): [Creative Commons Attribution-ShareAlike 4.0 (CC BY-SA 4.0)](https://creativecommons.org/licenses/by-sa/4.0/) – you may share and adapt with credit, under the same license.
- Provided **without warranty**. See A0.

## A9. Credits

- [Artisan](https://artisan-scope.org) – open-source roasting software.
- Libraries: Adafruit MAX31856 & BusIO, modbus-esp8266 (Alexander Emelianov), WiFiManager (tzapu), Arduino-ESP32 (Espressif).
- Author: **dstuyen - Tuyen Dao Son**.

Feedback and suggestions are welcome via GitHub *Issues*.

---

# PHẦN B – TIẾNG VIỆT

## ⚠️ B0. Cảnh báo an toàn – đọc trước tiên

Đây là **dự án tự chế dùng điện lưới 220 V và nhiệt độ khí trên 250 °C.**

- **Chỉ tự làm nếu bạn có kiến thức về điện lưới.** Đấu nối sai có thể gây điện giật hoặc cháy.
- Khi rang có **vỏ lụa khô, rất dễ cháy**, và **khói**. Rang ở nơi thông thoáng, để sẵn bình chữa cháy.
- **Không bao giờ để máy hoạt động khi không có người trông**, kể cả khi rang tự động (Playback).
- Firmware có nhiều khóa an toàn, nhưng **firmware không bảo vệ được khi phần cứng hỏng** (ví dụ SSR hỏng chập làm heater chạy liên tục). Xem mục B3.
- Mọi nội dung được cung cấp **"nguyên trạng", không bảo hành**. **Người làm theo tự chịu mọi rủi ro.** Tác giả không chịu trách nhiệm về hư hỏng, thương tích hay thiệt hại.

## B1. Dự án này là gì?

**Máy rang cà phê tầng sôi (khí nóng)** dùng tại nhà, làm từ ống inox nối tri-clamp, điện trở sứ tổ ong và quạt server HP, điều khiển bằng **ESP32** và phần mềm rang miễn phí **[Artisan](https://artisan-scope.org)**.

Tính năng chính:

- Đo **ET / BT** bằng hai module **MAX31856** (cặp nhiệt loại K).
- **Bộ PI điều khiển nhiệt độ khí (ET)** chạy trong firmware; Artisan đặt nhiệt độ mục tiêu (SV) và tốc độ quạt.
- **Artisan kết nối qua USB hoặc WiFi** (Modbus TCP) – cùng một firmware, USB được ưu tiên.
- **Playback** lặp lại mẻ cũ: các mẻ đã thử lặp lại mẻ gốc với **BT lệch ±1 °C** và **First Crack trùng đúng giây**.
- **Cài WiFi bằng điện thoại** (trang cài đặt `ESP32-WIFI`) – không có mật khẩu trong code.
- **Dashboard web** để giám sát và chẩn đoán.
- **An toàn nhiều lớp**: lỗi cảm biến, khóa chốt quá nhiệt, khóa quạt, mất kết nối Artisan, watchdog.
- **Tài liệu song ngữ** đầy đủ (Anh / Việt).

## B2. Tài liệu

| File | Nội dung |
|---|---|
| `00.Readme.md` | file này – tổng quan, an toàn, hướng dẫn nhanh, giấy phép |
| [`01.Readme.Firmware.md`](01.Readme.Firmware.md) | firmware: cấu trúc, trạng thái, PID, giao tiếp (USB / Modbus), WiFi, Dashboard, khóa an toàn, biên dịch, kiểm tra |
| [`02.Readme.ArtisanSetting.md`](02.Readme.ArtisanSetting.md) | cài đặt Artisan (file USB và WiFi), nút bấm, thanh trượt, playback, alarm, quy trình rang, xử lý sự cố |
| [`03.Readme.Mechanical.md`](03.Readme.Mechanical.md) | cơ khí: đường gió, danh mục chi tiết, kích thước, vị trí cảm biến, bảo dưỡng |
| [`04.Readme.Hardwares.md`](04.Readme.Hardwares.md) | điện / điện tử: sơ đồ khối, linh kiện, bảng chân, mạch heater và quạt, nối đất |

## B3. Tình trạng dự án và những phần chưa hoàn thiện

Máy đang được **dùng thường xuyên** (Kenya và Brazil Cerrado, mẻ 200–250 g).

**Chưa hoàn thiện – đọc kỹ trước khi làm theo:**

| Hạng mục | Tình trạng | Vì sao quan trọng |
|---|---|---|
| **Thermostat cơ (high-limit)** nối tiếp heater | ❌ **chưa lắp – BẮT BUỘC phải bổ sung** | là lớp bảo vệ duy nhất khi SSR hỏng chập (heater chạy liên tục) |
| Cảm biến gió thật (tach quạt / công tắc áp suất) | ❌ | firmware chỉ biết tốc độ quạt **theo lệnh** |
| Đầu dò cặp nhiệt loại cách ly (ungrounded) | ⚠️ | đầu dò chạm khung đã tiếp địa gây lỗi cảm biến |


## B4. Cấu trúc thư mục

*(Ví dụ – chỉnh theo thư mục thực tế.)*

```
├── 00.Readme.md
├── 01.Readme.Firmware.md
├── 02.Readme.ArtisanSetting.md
├── 03.Readme.Mechanical.md
├── 04.Readme.Hardwares.md
├── LICENSE                     (MIT – code)
├── Roaster/
│   └── Roaster.ino             firmware (ESP32)
├── Artisan Setting/
│   ├── Roaster-USB.aset        cài đặt Artisan – USB
│   └── Roaster-WiFi-Modbus.aset cài đặt Artisan – WiFi Modbus
├── Drawings/
│   ├── Mechanical.drawio
│   └── Hardwares.drawio
└── RoastProfiles/              log rang mẫu (.alog)
```

## B5. Hướng dẫn nhanh

1. **Làm phần cứng** – xem `03` (cơ khí) và `04` (điện). Lắp thermostat cơ (high-limit).
2. **Arduino IDE 2.x**, board *ESP32 Dev Module*, core ESP32 3.x. Cài thư viện: **Adafruit MAX31856**, **modbus-esp8266** (Alexander Emelianov), **WiFiManager** (tzapu).
3. **Nạp** `Roaster/Roaster.ino` (đóng Artisan trước).
4. **WiFi:** lần khởi động đầu, ESP32 phát WiFi **`ESP32-WIFI`**. Dùng điện thoại kết nối → *Configure WiFi* → chọn mạng, nhập mật khẩu và IP tĩnh (mặc định `192.168.1.250`) → *Save*.
5. **Artisan:** *Help → Load Settings* → `Roaster-WiFi-Modbus.aset` (WiFi) hoặc `Roaster-USB.aset` (USB, cổng COM).
6. **Chạy thử không hạt:** quạt 30 %, SV 100 °C → heater chạy, ET bám SV. Làm theo danh sách kiểm tra trong `01`, mục B12.
7. Rang theo `02`, mục B11.

Dashboard: `http://192.168.1.250` (hoặc IP bạn đã đặt).

## B6. Kết quả

- Playback mẻ tham chiếu (Kenya, 200 g): BT lệch **dưới 1 °C** ở mọi mốc phút, First Crack **trùng đúng giây** (6:48), hao hụt 12,5 % so với 13,0 % (xả sớm hơn 12 giây).
- Artisan qua WiFi: RSSI −58 dBm, không mất lần đọc nào; mất WiFi → heater tắt sau khoảng 6 giây, tự phục hồi.

## B7. Hướng phát triển

- Thermostat cơ (high-limit) (ưu tiên).
- Firmware W5: cập nhật ET/BT độc lập, hiện lỗi cảm biến màu đỏ trên Dashboard.
- Đọc tach quạt / cảm biến gió.
- ESP32 tự phát WiFi để rang ở nơi không có WiFi.
- Nguồn 5 V riêng cho ESP32.

## B8. Giấy phép

- **Firmware / mã nguồn:** [Giấy phép MIT](https://opensource.org/licenses/MIT) – xem file `LICENSE`.
- **Tài liệu và bản vẽ** (`*.md`, `*.drawio`, hình ảnh): [Creative Commons Ghi công – Chia sẻ tương tự 4.0 (CC BY-SA 4.0)](https://creativecommons.org/licenses/by-sa/4.0/) – được chia sẻ và chỉnh sửa, phải ghi nguồn và giữ cùng giấy phép.
- **Không bảo hành.** Xem mục B0.

## B9. Ghi nhận

- [Artisan](https://artisan-scope.org) – phần mềm rang mã nguồn mở.
- Thư viện: Adafruit MAX31856 & BusIO, modbus-esp8266 (Alexander Emelianov), WiFiManager (tzapu), Arduino-ESP32 (Espressif).
- Tác giả: **dstuyen - Đào Sơn Tuyên**.

Góp ý và đề xuất xin gửi qua mục *Issues* trên GitHub.
