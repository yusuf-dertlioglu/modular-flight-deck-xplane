#pragma once

#define TAG "XPLANE_UI"

#define LCD_HOST          SPI2_HOST
#define LCD_PIXEL_CLOCK_HZ (20 * 1000 * 1000)
#define LCD_H_RES         320
#define LCD_V_RES         480

#define PIN_NUM_LCD_CS    10
#define PIN_NUM_LCD_PCLK  12
#define PIN_NUM_LCD_DATA0 11  // SIO0
#define PIN_NUM_LCD_DATA1 13  // SIO1
#define PIN_NUM_LCD_DATA2 14  // SIO2
#define PIN_NUM_LCD_DATA3 9   // SIO3
#define PIN_NUM_BK_LIGHT  41

#define PIN_NUM_TOUCH_SDA   38
#define PIN_NUM_TOUCH_SCL   39
#define PIN_NUM_TOUCH_RST   48
#define PIN_NUM_TOUCH_INT   47
#define TOUCH_I2C_ADDR      0x55
#define TOUCH_I2C_FREQ_HZ   (400 * 1000)

#define PIN_ENC_CW   GPIO_NUM_46
#define PIN_ENC_CCW  GPIO_NUM_45

#define UART_LINK_ENABLE 1
//#define AP_BTN_SEND_MODE_UDP 1

#ifdef UART_LINK_ENABLE
#define TX_PIN  43
#define RX_PIN  44
#endif