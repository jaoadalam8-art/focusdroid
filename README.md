# FocusDroid 16.2 · Open Edition

A touchscreen study companion for the classic **ESP32-2432S028 CYD**. Plan revision, start a focus session, graph an equation and check your progress from one pocket-sized device.

**[Download the project ZIP](https://github.com/jaoadalam8-art/focusdroid/archive/refs/heads/main.zip)** · [Arduino sketch](FocusDroid/FocusDroid.ino) · [License](LICENSE)

## Check your board

The default build targets a classic ESP32 with **4 MB flash, ST7789 320 × 240 landscape display, XPT2046 resistive touch** and speaker output on GPIO26. Similar-looking CYDs use different controllers. Check your board before flashing. For ILI9341 change CYD_PANEL to 0 and compile from source. Other touch controllers need a different driver.

Back up existing firmware and personal data before changing partitions. A full erase is unnecessary on matching layouts. Keep an existing working firmware copy for recovery.

## Flash over USB without Arduino IDE

The included binaries are for the ST7789 configuration above. They were built with the versions listed below. The installer checks the file hashes in SHA256SUMS.txt before writing the bootloader, partition table, boot selection and application.

1. Extract the **entire ZIP**. Close Serial Monitor and connect just the target board.
2. On Windows with Python 3.11 or 3.12 installed, run **Flash-Windows.cmd**. It installs esptool 4.8.1 in a local virtual environment using an internet connection.
3. Select the board's COM port and type **FLASH** after checking the board details. Keep USB connected until the write completes. Press RESET if necessary.

On Linux or macOS install esptool 4.8.1 in a Python virtual environment and run `python flash.py` from this directory. To verify the build inputs or change hardware settings use the source route below.

## Install with Arduino IDE 2

1. Extract the ZIP and open **FocusDroid/FocusDroid.ino**. Keep every header beside it.
2. In Boards Manager install **esp32 by Espressif Systems 2.0.17**.
3. In Library Manager install LovyanGFX 1.2.7, ArduinoJson 6.21.5 and ESP8266Audio 1.9.7. SD comes with the board package.
4. Select ESP32 Dev Module, flash size 4 MB, flash mode DIO, flash frequency 40 MHz and **Huge APP (3 MB No OTA)**. Leave full erase disabled.
5. Connect a USB data cable, select the correct port, verify and upload. If connecting stalls, hold BOOT while pressing and releasing RESET. Release BOOT when writing starts.
6. Open Serial Monitor at 115200 baud for diagnostics.

## First session

Swipe to switch clocks. Tap above the name bar for the dashboard. Open Apps to switch between Study and Life & tools. Hold an illustrated face to practice mental math or reaction time.

Use Settings to join a trusted Wi-Fi network. Open the local dashboard address printed in Serial Monitor. The clock defaults to UTC+6. The weekly planner starts empty. Customize its slots on the dashboard. There is no personal exam countdown.

Use a FAT32 microSD for MP3 tracks, books and cached maps. For uploads close the reader and Maps, refresh the dashboard after upgrading, and choose a short file name. Version 16.2 sends 3 KiB blocks, checks offsets and stages files before replacing an older copy. Transfers stop audio playback. Allow 30 seconds after a disconnect before retrying. Tap SYNC in Maps on Wi-Fi.

## Open edition

Character art and the boot illustration are replaced with procedural graphics. No personal schedule, trailer, music tracks or backend credentials are included. Chat requires a compatible external backend and is unconfigured. Keep credentials out of commits. The dashboard uses local HTTP and some outgoing connections skip certificate verification. Use a trusted private network and keep the dashboard off the public internet.

Hardware testing is still needed. For issues please include your board revision, LCD controller, library versions, steps to reproduce and redacted serial logs. Omit PINs, passwords, tokens and personal data.

## License

GPL-3.0-or-later for project code. External libraries retain their own licenses. Please include test results with contributions and only submit assets you can license.
