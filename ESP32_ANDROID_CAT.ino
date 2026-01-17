//==================== RemoteXY ====================
//#define REMOTEXY__DEBUGLOG
#define REMOTEXY_MODE__ESP32CORE_BLE

#include <BLEDevice.h>
#include <RemoteXY.h>

// Bluetooth name
#define REMOTEXY_BLUETOOTH_NAME "RemoteXY"

//--------------------------------------------------
#pragma pack(push, 1)
uint8_t const PROGMEM RemoteXY_CONF_PROGMEM[] =
{
  255,6,0,0,0,95,0,19,0,0,0,0,24,2,106,200,200,84,1,1,
  5,0,1,247,31,57,57,28,8,24,24,0,94,31,85,80,0,1,6,88,
  57,57,50,30,24,24,0,1,31,82,73,71,84,72,0,1,237,91,57,57,
  6,29,24,24,0,6,31,76,69,70,84,0,1,248,129,57,57,27,54,24,
  24,0,134,31,68,79,87,78,0,5,10,12,143,143,124,13,60,60,0,24,
  26,31
};

struct {
  uint8_t button_01;   // UP
  uint8_t button_02;   // RIGHT
  uint8_t button_03;   // LEFT
  uint8_t button_04;   // DOWN
  int8_t joystick_01_x;
  int8_t joystick_01_y;
  uint8_t connect_flag;
} RemoteXY;
#pragma pack(pop)
//================== END RemoteXY ==================


//================== TB6612FNG =====================
#define PWMA 25
#define AIN1 26
#define AIN2 27

#define PWMB 14
#define BIN1 12
#define BIN2 13

#define STBY 33

#define PWM_FREQ 20000
//=================================================

#include "driver/ledc.h"

// PWM channels
#define CH_A LEDC_CHANNEL_0
#define CH_B LEDC_CHANNEL_1
#define TIMER LEDC_TIMER_0
#define MODE LEDC_LOW_SPEED_MODE

//================== MOTOR FUNCTIONS ==================
void motorA(int speed) {
  speed = constrain(speed, -255, 255);

  digitalWrite(AIN1, speed > 0);
  digitalWrite(AIN2, speed < 0);

  ledc_set_duty(MODE, CH_A, abs(speed));
  ledc_update_duty(MODE, CH_A);
}

void motorB(int speed) {
  speed = constrain(speed, -255, 255);

  digitalWrite(BIN1, speed > 0);
  digitalWrite(BIN2, speed < 0);

  ledc_set_duty(MODE, CH_B, abs(speed));
  ledc_update_duty(MODE, CH_B);
}
//====================================================


//======================== SETUP ======================
void setup() {
  Serial.begin(115200);

  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);
  pinMode(STBY, OUTPUT);

  digitalWrite(STBY, HIGH); // Enable driver

  // PWM TIMER
  ledc_timer_config_t timer_conf = {
    .speed_mode = MODE,
    .duty_resolution = LEDC_TIMER_8_BIT,
    .timer_num = TIMER,
    .freq_hz = PWM_FREQ,
    .clk_cfg = LEDC_AUTO_CLK
  };
  ledc_timer_config(&timer_conf);

  // PWM CHANNEL A
  ledc_channel_config_t chA = {
    .gpio_num = PWMA,
    .speed_mode = MODE,
    .channel = CH_A,
    .intr_type = LEDC_INTR_DISABLE,
    .timer_sel = TIMER,
    .duty = 0,
    .hpoint = 0
  };
  ledc_channel_config(&chA);

  // PWM CHANNEL B
  ledc_channel_config_t chB = {
    .gpio_num = PWMB,
    .speed_mode = MODE,
    .channel = CH_B,
    .intr_type = LEDC_INTR_DISABLE,
    .timer_sel = TIMER,
    .duty = 0,
    .hpoint = 0
  };
  ledc_channel_config(&chB);

  RemoteXY_Init();

  Serial.println("ESP32 + RemoteXY + TB6612FNG LISTO (CORE 3.x)");
}
//====================================================


//========================= LOOP =====================
void loop() {
  RemoteXY_Handler();

  int y = RemoteXY.joystick_01_y;
  int x = RemoteXY.joystick_01_x;

  int speedA = y + x;
  int speedB = y - x;

  // Botones override
  if (RemoteXY.button_01) {        // UP
    speedA = 200; speedB = 200;
  } else if (RemoteXY.button_04) { // DOWN
    speedA = -200; speedB = -200;
  } else if (RemoteXY.button_03) { // LEFT
    speedA = -150; speedB = 150;
  } else if (RemoteXY.button_02) { // RIGHT
    speedA = 150; speedB = -150;
  }

  motorA(speedA);
  motorB(speedB);

  RemoteXY_delay(30);
}
//====================================================
