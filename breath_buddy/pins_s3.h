#ifndef PINS_S3_H
#define PINS_S3_H

// ESP32-S3 pins -> ESP32-FTS02 adapter header labels
// Display (bit-banged SPI)
#define PIN_EPD_SCK   12   // adapter "SCK"
#define PIN_EPD_MOSI  11   // adapter "MOSI"
#define PIN_EPD_CS    10   // adapter "T7"
#define PIN_EPD_DC    13   // adapter "T6"
#define PIN_EPD_RES   14   // adapter "T5"
#define PIN_EPD_BUSY  15   // adapter "T4"
// Touch (FT6336U, bit-banged I2C)
#define PIN_TP_SDA     8   // adapter "A4"
#define PIN_TP_SCL     9   // adapter "A5"
#define PIN_TP_INT     4   // adapter "A0"
#define PIN_TP_RST     5   // adapter "A3"

#endif
