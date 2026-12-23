// main file for the Breath Buddy project
#include "0_types.h"
#include "sensor_pipeline.h"
#include "pet_logic.h"
#include "screen.h"

#include "pins_s3.h"
#include "breathbuddy_test_image.h"

#include "FT6336.h" // touch

#define EPD_WIDTH   480
#define EPD_HEIGHT  800
#define EPD_ARRAY   EPD_WIDTH * EPD_HEIGHT / 8
static bool touchWasDown = false;

void SPI_Delay(unsigned char xrate)
{
  unsigned char i;
  while (xrate)
  {
    for (i = 0; i < 2; i++);
    xrate--;
  }
}

void SPI_Write(unsigned char value)
{
  SPI_Delay(1);
  for (int i = 0; i < 8; i++)
  {
    digitalWrite(PIN_EPD_SCK, LOW);
    SPI_Delay(1);
    if (value & 0x80)
      digitalWrite(PIN_EPD_MOSI, HIGH);
    else
      digitalWrite(PIN_EPD_MOSI, LOW);
    value = (value << 1);
    SPI_Delay(1);
    digitalWrite(PIN_EPD_SCK, HIGH);
    SPI_Delay(1);
  }
}

void EPD_W21_WriteCMD(unsigned char command)
{
  digitalWrite(PIN_EPD_CS, LOW);
  digitalWrite(PIN_EPD_DC, LOW);
  SPI_Write(command);
  digitalWrite(PIN_EPD_CS, HIGH);
}

void EPD_W21_WriteDATA(unsigned char datas)
{
  digitalWrite(PIN_EPD_CS, LOW);
  digitalWrite(PIN_EPD_DC, HIGH);
  SPI_Write(datas);
  digitalWrite(PIN_EPD_CS, HIGH);
}

void Epaper_READBUSY(void)
{
  uint32_t t0 = millis();
  while (digitalRead(PIN_EPD_BUSY) == 1)
  {
    if (millis() - t0 >= 3000) break;
  }
}

void EPD_HW_Init(void)
{
  digitalWrite(PIN_EPD_RES, LOW);
  delay(10);
  digitalWrite(PIN_EPD_RES, HIGH);
  delay(10);

  Epaper_READBUSY();
  EPD_W21_WriteCMD(0x12);
  Epaper_READBUSY();

  EPD_W21_WriteCMD(0x18);
  EPD_W21_WriteDATA(0x80);

  EPD_W21_WriteCMD(0x0C);
  EPD_W21_WriteDATA(0xAE);
  EPD_W21_WriteDATA(0xC7);
  EPD_W21_WriteDATA(0xC3);
  EPD_W21_WriteDATA(0xC0);
  EPD_W21_WriteDATA(0x80);

  EPD_W21_WriteCMD(0x01);
  EPD_W21_WriteDATA((EPD_WIDTH - 1) % 256);
  EPD_W21_WriteDATA((EPD_WIDTH - 1) / 256);
  EPD_W21_WriteDATA(0x02);

  EPD_W21_WriteCMD(0x3C);
  EPD_W21_WriteDATA(0x01);

  EPD_W21_WriteCMD(0x11);
  EPD_W21_WriteDATA(0x03);

  EPD_W21_WriteCMD(0x44);
  EPD_W21_WriteDATA(0x00);
  EPD_W21_WriteDATA(0x00);
  EPD_W21_WriteDATA((EPD_HEIGHT - 1) % 256);
  EPD_W21_WriteDATA((EPD_HEIGHT - 1) / 256);

  EPD_W21_WriteCMD(0x45);
  EPD_W21_WriteDATA(0x00);
  EPD_W21_WriteDATA(0x00);
  EPD_W21_WriteDATA((EPD_HEIGHT - 1) % 256);
  EPD_W21_WriteDATA((EPD_HEIGHT - 1) / 256);

  EPD_W21_WriteCMD(0x4E);
  EPD_W21_WriteDATA(0x00);
  EPD_W21_WriteDATA(0x00);
  EPD_W21_WriteCMD(0x4F);
  EPD_W21_WriteDATA(0x00);
  EPD_W21_WriteDATA(0x00);
  Epaper_READBUSY();
}

void EPD_HW_Init_Fast(void)
{
  digitalWrite(PIN_EPD_RES, LOW);
  delay(10);
  digitalWrite(PIN_EPD_RES, HIGH);
  delay(10);

  Epaper_READBUSY();
  EPD_W21_WriteCMD(0x12);
  Epaper_READBUSY();

  EPD_W21_WriteCMD(0x18);
  EPD_W21_WriteDATA(0x80);

  EPD_W21_WriteCMD(0x0C);
  EPD_W21_WriteDATA(0xAE);
  EPD_W21_WriteDATA(0xC7);
  EPD_W21_WriteDATA(0xC3);
  EPD_W21_WriteDATA(0xC0);
  EPD_W21_WriteDATA(0x80);

  EPD_W21_WriteCMD(0x01);
  EPD_W21_WriteDATA((EPD_WIDTH - 1) % 256);
  EPD_W21_WriteDATA((EPD_WIDTH - 1) / 256);
  EPD_W21_WriteDATA(0x02);

  EPD_W21_WriteCMD(0x3C);
  EPD_W21_WriteDATA(0x01);

  EPD_W21_WriteCMD(0x11);
  EPD_W21_WriteDATA(0x03);

  EPD_W21_WriteCMD(0x44);
  EPD_W21_WriteDATA(0x00);
  EPD_W21_WriteDATA(0x00);
  EPD_W21_WriteDATA((EPD_HEIGHT - 1) % 256);
  EPD_W21_WriteDATA((EPD_HEIGHT - 1) / 256);

  EPD_W21_WriteCMD(0x45);
  EPD_W21_WriteDATA(0x00);
  EPD_W21_WriteDATA(0x00);
  EPD_W21_WriteDATA((EPD_HEIGHT - 1) % 256);
  EPD_W21_WriteDATA((EPD_HEIGHT - 1) / 256);

  EPD_W21_WriteCMD(0x4E);
  EPD_W21_WriteDATA(0x00);
  EPD_W21_WriteDATA(0x00);
  EPD_W21_WriteCMD(0x4F);
  EPD_W21_WriteDATA(0x00);
  EPD_W21_WriteDATA(0x00);
  Epaper_READBUSY();

  EPD_W21_WriteCMD(0x1A);
  EPD_W21_WriteDATA(0x5A);

  EPD_W21_WriteCMD(0x22);
  EPD_W21_WriteDATA(0x91);
  EPD_W21_WriteCMD(0x20);
  Epaper_READBUSY();
}

const unsigned char WS_80_127[112] =
{
0xA8, 0x00, 0x55, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x54, 0x00, 0xAA, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0xA8, 0x00, 0x55, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x54, 0x00, 0xAA, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x0C, 0x0D, 0x0B, 0x01, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00,
0x0A, 0x0A, 0x05, 0x0B, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x01, 0x01,
0x22, 0x22, 0x22, 0x22, 0x22,
0x17, 0x41, 0xA8, 0x32, 0x30,
0x00, 0x00,
};

void Write_LUT(const unsigned char *wavefrom)
{
  EPD_W21_WriteCMD(0x32);
  for (int i = 0; i < 105; i++)
    EPD_W21_WriteDATA(*wavefrom++);
  Epaper_READBUSY();

  EPD_W21_WriteCMD(0x03);
  EPD_W21_WriteDATA(*wavefrom++);
  EPD_W21_WriteCMD(0x04);
  EPD_W21_WriteDATA(*wavefrom++);
  EPD_W21_WriteCMD(0x2C);
  EPD_W21_WriteDATA(*wavefrom++);
}

void Write_LUT_Fast(void)
{
  Write_LUT(WS_80_127);
}

void EPD_Update_Fast(void)
{
  Write_LUT_Fast();
  Epaper_READBUSY();

  EPD_W21_WriteCMD(0x22);
  EPD_W21_WriteDATA(0xC7);
  EPD_W21_WriteCMD(0x20);
  Epaper_READBUSY();
}

void EPD_SetRAMValue_BaseMap_Fast(const unsigned char *datas)
{
  unsigned int i;

  EPD_W21_WriteCMD(0x24);
  for (i = 0; i < EPD_ARRAY; i++)
    EPD_W21_WriteDATA(datas[i]);

  EPD_W21_WriteCMD(0x26);
  for (i = 0; i < EPD_ARRAY; i++)
    EPD_W21_WriteDATA(datas[i]);

  EPD_Update_Fast();
}

// ---------- partial refresh: only pixels that differ from the previous image change ----------
// RAM 0x24 = new image, RAM 0x26 = previous image. Display mode 2 (0x22 0xFF) drives only
// the pixels that differ, so static parts don't flash.

static void EPD_ResetRamAddress(void)
{
  EPD_W21_WriteCMD(0x4E);
  EPD_W21_WriteDATA(0x00);
  EPD_W21_WriteDATA(0x00);
  EPD_W21_WriteCMD(0x4F);
  EPD_W21_WriteDATA(0x00);
  EPD_W21_WriteDATA(0x00);
}

static void EPD_WriteRam(unsigned char ramCmd, const unsigned char *datas)
{
  EPD_ResetRamAddress();
  EPD_W21_WriteCMD(ramCmd);
  for (unsigned int i = 0; i < EPD_ARRAY; i++)
    EPD_W21_WriteDATA(datas[i]);
}

void EPD_Update_Part(void)
{
  EPD_W21_WriteCMD(0x3C);   // border waveform: follow VCOM so the border doesn't flash
  EPD_W21_WriteDATA(0x80);

  EPD_W21_WriteCMD(0x22);
  EPD_W21_WriteDATA(0xFF);  // load temp + built-in partial LUT, display mode 2, then power off
  EPD_W21_WriteCMD(0x20);
  Epaper_READBUSY();
}

void EPD_Display_Part(const unsigned char *datas)
{
  EPD_WriteRam(0x24, datas);   // new image
  EPD_Update_Part();
  EPD_WriteRam(0x26, datas);   // becomes the "previous" image for the next partial refresh
}

void setup() {
    Serial.begin(115200); // connect to use c

    pinMode(PIN_TP_INT, INPUT_PULLUP);
    FT6336_Init();
    pinMode(PIN_EPD_BUSY, INPUT);
    pinMode(PIN_EPD_RES, OUTPUT);
    pinMode(PIN_EPD_DC, OUTPUT);
    pinMode(PIN_EPD_CS, OUTPUT);
    pinMode(PIN_EPD_MOSI, OUTPUT);
    pinMode(PIN_EPD_SCK, OUTPUT);

    EPD_HW_Init_Fast();
    screenBegin(); // background image + "Waiting for sensors..."

    delay(500); // wait for serial to initialize

    Serial.println("Breath Buddy initialized.");
    sensorPipelineBegin();
    initPetLogic();
    
}

void loop() {

    FT6336_Scan();

    const bool touchIsDown = (touch_count > 0);
    if (touchIsDown && !touchWasDown) {
        const uint16_t rawX = TPR_Structure.x[0];
        const uint16_t rawY = TPR_Structure.y[0];

        if (rawX < EPD_WIDTH && rawY < EPD_HEIGHT) {
            const uint16_t screenX = rawY;
            const uint16_t screenY = (EPD_WIDTH - 1U) - rawX;
            Serial.printf("Touch: x=%u, y=%u\n",
                          (unsigned)screenX, (unsigned)screenY);
        }

        touchingPet(millis());
    }
    touchWasDown = touchIsDown;

    //read sensor data and update nowAir
    // wait for read sensor function in sensor_pipeline.h to be implemented
    sensorPipelineUpdate();
    AirState nowAir = sensorPipelineGet();
    uint32_t now_ms = millis();
    Pet nowPet = updatePetLogic(nowAir, now_ms);
    screenUpdate(nowAir, nowPet, now_ms);

    // Print pet state for debugging
    printPetState(nowPet);

    // Print air state for debugging
    Serial.print("CO2 (ppm): ");
    Serial.println(nowAir.co2_ppm);
    Serial.print("PM2.5 (ug/m3): ");
    Serial.println(nowAir.pm25_ugm3);
    Serial.print("Temperature (C): ");
    Serial.println(nowAir.temp_c);
    Serial.print("Humidity (%): ");
    Serial.println(nowAir.humidity_pct);
    Serial.print("Lux: ");
    Serial.println(nowAir.lux);
    Serial.print("Valid: ");
    Serial.println(nowAir.is_valid ? "yes" : "no (screen waits for at least 2 of 3 sensors)");

    delay(50); // Delay for 2 seconds before the next loop iteration
}

void printPetState(const Pet& nowPet) {
    Serial.print("Pet Mood: ");

    switch (nowPet.mood) {
        case MOOD_HAPPY:
            Serial.println("Happy");
            Serial.println("Pet is soso happy. Air quality is good.");
            break;

        case MOOD_NORMAL:
            Serial.println("Normal");
            Serial.println("Pet is normal. Air quality is average.");
            break;

        case MOOD_SNEEZE:
            Serial.println("Sneeze");
            Serial.println("Pet is sneezing. Air quality is poor.");
            break;

        case MOOD_COUGH:
            Serial.println("Cough");
            Serial.println("Pet is coughing. Air quality is poor.");
            break;

        case MOOD_DEAD:
            Serial.println("Dead");
            Serial.println("Pet is dead. Please improve air quality.");
            break;

        default:
            Serial.println("Unknown");
            Serial.println("Pet mood is unknown.");
            break;
    }

    if (nowPet.is_sleeping) {
        Serial.println("Pet is sleeping.");
    } else {
        Serial.println("Pet is awake.");
    }
}
