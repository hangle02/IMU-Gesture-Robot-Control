#include <Arduino.h>
#include <Wire.h>
#include "PCF8574.h"

/* ================================================================ */
/* CẤU HÌNH PHẦN CỨNG                                              */
/* ================================================================ */

/* ---------- PCF8574 ---------- */
#define I2C_SDA 21
#define I2C_SCL 22
PCF8574 pcf8574(0x20);

/* ---------- MPU6500 RAW CONFIG (Không dùng thư viện) ---------- */
#define MPU_ADDR 0x68
#define SMPLRT_DIV 0x19
#define CONFIG 0x1A      // DLPF Config
#define GYRO_CONFIG 0x1B // Gyro Range Config
#define PWR_MGMT_1 0x6B  // Power Management
#define GYRO_ZOUT_H 0x47 // Thanh ghi dữ liệu trục Z



/* ---------- Global Variables ---------- */
// IMU
float gyroZ_offset = 0.0;

// Time
unsigned long last_odom_time = 0;
// Tần suất vòng lặp điều khiển (50Hz)
const long CONTROL_RATE_HZ = 50; 

// Timer Interrupt
hw_timer_t * timer = NULL;
volatile bool should_run_control = false;

/* ================================================================ */
/* CÁC HÀM XỬ LÝ NGẮT & MOTOR                                       */
/* ================================================================ */



/* ================================================================ */
/* HÀM XỬ LÝ MPU6500 (RAW I2C)                                      */
/* ================================================================ */

void writeMPU(byte reg, byte data) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(data);
  Wire.endTransmission();
}

void initMPU6500() {
  // 1. Reset và Đánh thức
  writeMPU(PWR_MGMT_1, 0x00); 
  delay(100);
  
  // 2. Cài đặt bộ lọc nhiễu (DLPF) ~20Hz
  writeMPU(CONFIG, 0x04); 
  
  // 3. Cài đặt dải đo Gyro +/- 500 deg/s
  writeMPU(GYRO_CONFIG, 0x08); 
}

float readRawGyroZ() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(GYRO_ZOUT_H);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 2, true);
  
  int16_t raw_z = Wire.read() << 8 | Wire.read();
  
  // Chuyển đổi Raw -> Độ/giây (với range 500dps, LSB = 65.5)
  return (float)raw_z / 65.5; 
}

/* ================================================================ */
/* SETUP & LOOP                                                     */
/* ================================================================ */

void setup() {
  Serial.begin(115200);
  Wire.begin(I2C_SDA, I2C_SCL);

  // --- MPU6500 INIT (RAW) ---
  // Kiểm tra kết nối thô
  Wire.beginTransmission(MPU_ADDR);
  if (Wire.endTransmission() != 0) {
    // Nếu không thấy IMU, báo lỗi nhưng không treo máy để robot vẫn chạy được bằng Encoder
    // (Hoặc bạn có thể chọn while(1) để dừng luôn)
  } else {
    initMPU6500();
    
    // --- CALIBRATION ---
    // Đo sai số tĩnh. Cần để yên robot 3 giây.
    //digitalWrite(BUZZER_PIN, HIGH); delay(100); digitalWrite(BUZZER_PIN, LOW);
    float sum = 0;
    for(int i=0; i<2000; i++) {
      sum += readRawGyroZ();
      delay(1);
    }
    gyroZ_offset = sum / 2000.0;
    //digitalWrite(BUZZER_PIN, HIGH); delay(200); digitalWrite(BUZZER_PIN, LOW);
  }

void loop(){
  
}