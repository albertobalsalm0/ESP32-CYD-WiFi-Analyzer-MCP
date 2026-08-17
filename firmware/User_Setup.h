// =========================================================================
// TFT_eSPI Setup Configuration for ESP32 Cheap Yellow Display (CYD)
// Model: ESP32-2432S028R (Standard & 2USB Variants)
//
// HOW TO USE:
// Copy this file to your Arduino libraries folder:
// "Documents/Arduino/libraries/TFT_eSPI/User_Setup.h" (replace existing)
// =========================================================================

#define USER_SETUP_INFO "ESP32-CYD-2USB"

// 1. Ekran Sürücüsü (Driver)
#define ILI9341_DRIVER      // Ekran düzgün çalışmazsa ILI9342_DRIVER veya ST7789_DRIVER deneyin

// 2. Ekran SPI Pinleri
#define TFT_MISO 12
#define TFT_MOSI 13
#define TFT_SCLK 14
#define TFT_CS   15  
#define TFT_DC    2  
#define TFT_RST   4  
#define TFT_BL   21  // Arka ışık pini (Bazı klonlarda 27 olabilir)

#define TFT_BACKLIGHT_ON HIGH

// 3. Dokunmatik Pinleri (CYD 2USB için 33, Standart için 36)
#define TOUCH_CS 33

// 4. Yazı Tipleri (Fonts)
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8
#define LOAD_GFXFF

// 5. SPI Hız Ayarları
#define SPI_FREQUENCY       55000000
#define SPI_READ_FREQUENCY  20000000
#define SPI_TOUCH_FREQUENCY  2500000
