#include <Arduino.h>
#include "ST7789.h"
#include "lvgl.h"
#include "draw/lv_port_disp.h"
#include "drivers/IIC/CST816s_Touch.h"
#include "comms/ble/ble.h"

#include "UI.h"

void setup()
{
  Serial.begin(115200);

  ble_init();

  ST7789_Init();
  Touch_Init();
  lvgl_init();
  lv_touch_init();

  UI_init();

  /* 初始化 RTOS */
  delay(100);
  rtos_init();
}

void loop()
{

}