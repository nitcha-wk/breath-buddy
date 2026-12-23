#ifndef I2C_H
#define I2C_H   
#include <Arduino.h>
#include "pins_s3.h"

//I2C���ߺ���

//I2C���  
#define FT_CMD_WR     0X70    //����
#define FT_CMD_RD     0X71    //����

//#define FT6336_Power_VCC()  digitalWrite(11,HIGH)�
//#define FT6336_Power_GND()  digitalWrite(8,LOW)

#define FT6336_SCL_L() digitalWrite(PIN_TP_SCL,LOW)
#define FT6336_SCL_H() digitalWrite(PIN_TP_SCL,HIGH)
#define FT6336_SDA_L()  digitalWrite(PIN_TP_SDA,LOW)
#define FT6336_SDA_H()  digitalWrite(PIN_TP_SDA,HIGH) 
#define FT6336_RST_L() digitalWrite(PIN_TP_RST,LOW)
#define FT6336_RST_H() digitalWrite(PIN_TP_RST,HIGH)
#define Is_SDA_IN  digitalRead(PIN_TP_SDA)
//mode  setting
#define SDA_IN()    pinMode(PIN_TP_SDA, INPUT)    //
#define SDA_OUT()   pinMode(PIN_TP_SDA, OUTPUT)   //

//#define GND_OUT_Mode()   pinMode(PIN_TP_SDA, OUTPUT)  
//#define VCC_OUT_Mode()   pinMode(T3, OUTPUT)  
#define RST_OUT_Mode()   pinMode(PIN_TP_RST, OUTPUT)  
#define SCL_OUT_Mode()   pinMode(PIN_TP_SCL, OUTPUT) 

//#define FT6336_PWR() digitalWrite(T3,HIGH)  
//#define FT6336_GND() digitalWrite(T0,LOW)

void I2C_Start(void);
void I2C_End(void);
void i2c_write_byte(unsigned char temp);
unsigned char i2c_read_byte(void);
unsigned char i2c_read_keep_byte(void);


unsigned char FT6336_WR_Reg(unsigned char reg,unsigned char *buf,unsigned char len);
void FT6336_RD_Reg(unsigned char reg,unsigned char *buf,unsigned char len);
void FT6336_Init(void);

unsigned char i2c_read_addr_byte(unsigned char device_addr,unsigned char read_addr);
void i2c_read_addr_str(unsigned char device_addr,unsigned char read_addr,unsigned char read_amount,unsigned char *read_buf);
void i2c_write_addr_byte(unsigned char device_addr,unsigned char write_addr,unsigned char write_dat);
unsigned int i2c_read_addr_int(unsigned char device_addr,unsigned char read_addr);
void i2c_write_addr_str(unsigned char device_addr,unsigned char write_addr,unsigned char write_amount,unsigned char *write_buf);

#endif
