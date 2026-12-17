#include <Arduino_GFX_Library.h>
#include <Wire.h>
#include <esp_timer.h>

#include "panel_init.h"

constexpr uint8_t Backlight = 5;
constexpr uint8_t TouchAddress = 0x15;
constexpr uint16_t Silver = 0xAD55;
constexpr int Left = 72;
constexpr int Top = 96;
constexpr uint8_t digits[10][7] = {
#include "digits.inc"
};

Arduino_ESP32QSPI bus(3, 4, 9, 8, 7, 6);
Arduino_ST77916 display(&bus, GFX_NOT_DEFINED, 0, true, 360, 360,
                        0, 0, 0, 0, PanelInit, sizeof(PanelInit));
Arduino_Canvas face(216, 176, &display, Left, Top);

// shortcut: time starts at the build host's local time on reboot, replace with RTC or SNTP when available.
constexpr char BuildTime[] = __TIME__;
constexpr int BuildSeconds = ((BuildTime[0] - '0') * 10 + BuildTime[1] - '0') * 3600
                           + ((BuildTime[3] - '0') * 10 + BuildTime[4] - '0') * 60
                           + (BuildTime[6] - '0') * 10 + BuildTime[7] - '0';

bool isTouched() {
    Wire.beginTransmission(TouchAddress);
    Wire.write(0x02); // CST816S finger count
    if (Wire.endTransmission(false) != 0 || Wire.requestFrom(TouchAddress, 1) != 1) {
        return false;
    }
    return (Wire.read() & 0x0F) != 0;
}

void dot(int x, int y, int radius, uint16_t color) {
    for (int dy = 1 - radius; dy < radius; ++dy) {
        for (int dx = 1 - radius; dx < radius; ++dx) {
            if (dx * dx + dy * dy <= radius * radius - radius) {
                face.drawPixel(x - Left + dx, y - Top + dy, color);
            }
        }
    }
}

void digit(int value, int x, int y, int pitch, int radius, uint16_t color) {
    for (int row = 0; row < 7; ++row) {
        for (int col = 0; col < 5; ++col) {
            if (digits[value][row] & (16 >> col)) {
                dot(x + col * pitch, y + row * pitch, radius, color);
            }
        }
    }
}

void drawWeather() {
    const int x = 151 - Left;
    const int y = 113 - Top;
    face.drawCircle(x, y, 5, Silver);
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            if (dx || dy) {
                const int start = dx && dy ? 6 : 8;
                face.drawLine(x + dx * start, y + dy * start,
                              x + dx * (start + 2), y + dy * (start + 2), Silver);
            }
        }
    }
    face.drawFastHLine(171 - Left, y, 8, Silver);
    digit(5, 184, 104, 3, 2, Silver);
    face.drawCircle(203 - Left, 105 - Top, 2, Silver);
}

void drawClock(int hours, int minutes, int seconds) {
    face.fillScreen(RGB565_BLACK);
    drawWeather();
    digit(hours / 10, 84, 156, 8, 4, RGB565_WHITE);
    digit(hours % 10, 133, 156, 8, 4, RGB565_WHITE);
    dot(180, 172, 4, RGB565_WHITE);
    dot(180, 188, 4, RGB565_WHITE);
    digit(minutes / 10, 195, 156, 8, 4, RGB565_WHITE);
    digit(minutes % 10, 244, 156, 8, 4, RGB565_WHITE);
    if (seconds >= 0) {
        digit(seconds / 10, 152, 226, 6, 3, Silver);
        digit(seconds % 10, 184, 226, 6, 3, Silver);
    }
    face.flush();
}

void setup() {
    pinMode(Backlight, OUTPUT);
    digitalWrite(Backlight, LOW);
    Wire.begin(11, 10);
    Wire.setTimeOut(10);
    if (!face.begin()) {
        Serial.begin(115200);
        Serial.println("Clocky: display or canvas initialization failed");
        while (true) delay(1000);
    }
    display.fillScreen(RGB565_BLACK);
    digitalWrite(Backlight, HIGH);
}

void loop() {
    static bool wasTouched = false;
    static int64_t showSecondsUntil = 0;
    static int lastMinute = -1;
    static int lastSecond = -1;

    const int64_t now = esp_timer_get_time() / 1000;
    const bool touched = isTouched();
    if (touched && !wasTouched) {
        showSecondsUntil = now + 5000;
    }
    wasTouched = touched;

    const int time = (BuildSeconds + now / 1000) % 86400;
    const int minute = time / 60;
    const int second = now < showSecondsUntil ? time % 60 : -1;
    if (minute != lastMinute || second != lastSecond) {
        drawClock(minute / 60, minute % 60, second);
        lastMinute = minute;
        lastSecond = second;
    }
    delay(25);
}
