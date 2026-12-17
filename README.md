# Clocky

Часы для ESP32-S3 и круглого сенсорного дисплея Waveshare 1.85″, 360×360. Время в формате 24 часов. Касание показывает секунды на пять секунд.

## Симулятор

Из корня проекта запустите:

```sh
python3 -m http.server 8080 --bind 127.0.0.1
```

Откройте [Clocky](http://127.0.0.1:8080/sim/). Симулятор берёт локальное время устройства. Касание, клик, Enter и пробел показывают секунды. Иконка солнца и −5° служат примером оформления.

## Прошивка

```sh
pio run
pio run -t upload
```

Целевая плата PlatformIO — ESP32-S3-DevKitC-1. GPIO соответствуют [подключению 15-контактного модуля в примере Waveshare](https://docs.waveshare.com/1.85inch_Touch_LCD_Module/User-Guide-ESP32).

| Сигнал модуля | ESP32-S3 |
| --- | --- |
| VCC, GND | 3,3 В, GND |
| LCD_CS, LCD_SCLK | GPIO 3, 4 |
| LCD_IO0…3 | GPIO 9, 8, 7, 6 |
| LCD_BL | GPIO 5 |
| TP_SDA, TP_SCL | GPIO 11, 10 |

LCD_RST, TP_RST, TP_INT и LCD_TE остаются свободными. Регистры ST77916 взяты из [примера Waveshare 1.85-S3-test](https://github.com/waveshareteam/1.85inch-Touch-LCD-Module/blob/main/example/ESP-IDF/1.85-S3-test/main/LCD_Driver/ST77916.c). После перезагрузки отсчёт начинается с локального времени сборки.
