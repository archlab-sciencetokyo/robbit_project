/***************************************************************************************************************************/
/* robbit (Two-wheeled Self Balancing Car Project) since 2025                                                             */
/* Copyright (c) 2025 Archlab, Institute of Science Tokyo                                                                  */
/*                                                                                                                         */
/* This source code is released under the MIT License.                                                                      */
/*                                                                                                                         */
/* The Madgwick class below is embedded directly in this sketch so robbit-esp no longer depends on the                     */
/* GPLv3-licensed arduino-libraries/MadgwickAHRS (https://github.com/arduino-libraries/MadgwickAHRS).                      */
/* Its AHRS algorithm is instead adapted from xioTechnologies/Fusion (FusionAhrs.c), matching the wrapper                  */
/* used by robbit in robbit-cmod/setting/new_files/Madgwick and robbit-tang/setting/new_files/Madgwick.                       */
/***************************************************************************************************************************/

#include <Wire.h>
#include "MPU6050.h"
#include <BleSerial.h>
#include <math.h>

/***************************************************************************************************************************/
/* Madgwick: minimal AHRS wrapper, adapted from xioTechnologies/Fusion (FusionAhrs.c), by                                   */
/* Seb Madgwick / x-io Technologies Limited.                                                                                */
/*                                                                                                                          */
/* The MIT License (MIT)                                                                                                    */
/*                                                                                                                          */
/* Copyright (c) 2021 x-io Technologies                                                                                     */
/*                                                                                                                          */
/* Permission is hereby granted, free of charge, to any person obtaining a copy                                            */
/* of this software and associated documentation files (the "Software"), to deal                                          */
/* in the Software without restriction, including without limitation the rights                                          */
/* to use, copy, modify, merge, publish, distribute, sublicense, and/or sell                                               */
/* copies of the Software, and to permit persons to whom the Software is                                                   */
/* furnished to do so, subject to the following conditions:                                                                */
/*                                                                                                                          */
/* The above copyright notice and this permission notice shall be included in all                                         */
/* copies or substantial portions of the Software.                                                                        */
/*                                                                                                                          */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR                                              */
/* IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,                                                 */
/* FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE                                             */
/* AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER                                                  */
/* LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,                                           */
/* OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE                                           */
/* SOFTWARE.                                                                                                                */
/*                                                                                                                          */
/* Only the gyroscope + accelerometer, NWU-convention, roll-only path is ported,                                           */
/* matching robbit's CFU-Proving-Ground/Madgwick wrapper. setGain() is added                                               */
/* here (unlike the robbit copy) because this sketch switches gain manually                                                */
/* during the startup settle loop.                                                                                         */
/***************************************************************************************************************************/
class Madgwick {
private:
    float q0;
    float q1;
    float q2;
    float q3;
    float invSampleFreq;
    float gain;
    float rampedGain;
    float rampedGainStep;
    char startup;

    static void normalizeVec3(float *a, float *b, float *c);
    static void normalizeQuat(float *a, float *b, float *c, float *d);

public:
    Madgwick();
    void begin(float sampleFrequency);
    void setGain(float g);
    void updateIMU(float gx, float gy, float gz, float ax, float ay, float az);

    float getRoll();
};

#define MADGWICK_PI 3.14159265358979f
#define RAD_TO_DEG (180.0f / MADGWICK_PI)
#define DEFAULT_SAMPLE_FREQ 512.0f
#define DEFAULT_GAIN 0.5f
#define STARTUP_GAIN 10.0f
#define STARTUP_PERIOD 3.0f

Madgwick::Madgwick()
{
    q0 = 1.0f;
    q1 = 0.0f;
    q2 = 0.0f;
    q3 = 0.0f;
    invSampleFreq = 1.0f / DEFAULT_SAMPLE_FREQ;
    gain = DEFAULT_GAIN;
    rampedGain = STARTUP_GAIN;
    rampedGainStep = (STARTUP_GAIN - DEFAULT_GAIN) / STARTUP_PERIOD;
    startup = 1;
}

void Madgwick::begin(float sampleFrequency)
{
    if (sampleFrequency > 0.0f) {
        invSampleFreq = 1.0f / sampleFrequency;
    }
}

void Madgwick::setGain(float g)
{
    // Direct override, matching the old library's setGain(): takes effect
    // immediately and disables the internal startup ramp.
    gain = g;
    rampedGain = g;
    startup = 0;
}

void Madgwick::normalizeVec3(float *a, float *b, float *c)
{
    float norm = sqrtf(*a * *a + *b * *b + *c * *c);
    if (norm == 0.0f) {
        return;
    }

    *a /= norm;
    *b /= norm;
    *c /= norm;
}

void Madgwick::normalizeQuat(float *a, float *b, float *c, float *d)
{
    float norm = sqrtf(*a * *a + *b * *b + *c * *c + *d * *d);
    if (norm == 0.0f) {
        return;
    }

    *a /= norm;
    *b /= norm;
    *c /= norm;
    *d /= norm;
}

void Madgwick::updateIMU(float gx, float gy, float gz, float ax, float ay, float az)
{
    // Ramp down the feedback gain during startup, as in Fusion's AHRS,
    // for faster initial convergence of the quaternion estimate.
    if (startup) {
        rampedGain -= rampedGainStep * invSampleFreq;
        if (rampedGain < gain) {
            rampedGain = gain;
            startup = 0;
        }
    }

    // Direction of gravity indicated by the current quaternion, scaled by 0.5
    // (third column of the transposed rotation matrix, NWU convention).
    float halfGravX = q1 * q3 - q0 * q2;
    float halfGravY = q2 * q3 + q0 * q1;
    float halfGravZ = q0 * q0 - 0.5f + q3 * q3;

    float halfFbX = 0.0f;
    float halfFbY = 0.0f;
    float halfFbZ = 0.0f;
    if (!((ax == 0.0f) && (ay == 0.0f) && (az == 0.0f))) {
        normalizeVec3(&ax, &ay, &az);

        // Feedback is the cross product of the measured and reference
        // gravity directions; its magnitude already approximates the
        // (small-angle) attitude error.
        halfFbX = ay * halfGravZ - az * halfGravY;
        halfFbY = az * halfGravX - ax * halfGravZ;
        halfFbZ = ax * halfGravY - ay * halfGravX;

        // Normalise the feedback when the error exceeds 90 degrees, so it
        // keeps pointing the right way instead of shrinking towards zero.
        if ((ax * halfGravX + ay * halfGravY + az * halfGravZ) < 0.0f) {
            normalizeVec3(&halfFbX, &halfFbY, &halfFbZ);
        }
    }

    // Convert gyroscope to radians per second, scaled by 0.5, then apply feedback
    float halfGyroX = gx * (MADGWICK_PI / 360.0f) + rampedGain * halfFbX;
    float halfGyroY = gy * (MADGWICK_PI / 360.0f) + rampedGain * halfFbY;
    float halfGyroZ = gz * (MADGWICK_PI / 360.0f) + rampedGain * halfFbZ;

    // Integrate rate of change of quaternion
    float qDot0 = (-q1 * halfGyroX - q2 * halfGyroY - q3 * halfGyroZ) * invSampleFreq;
    float qDot1 = ( q0 * halfGyroX + q2 * halfGyroZ - q3 * halfGyroY) * invSampleFreq;
    float qDot2 = ( q0 * halfGyroY - q1 * halfGyroZ + q3 * halfGyroX) * invSampleFreq;
    float qDot3 = ( q0 * halfGyroZ + q1 * halfGyroY - q2 * halfGyroX) * invSampleFreq;

    q0 += qDot0;
    q1 += qDot1;
    q2 += qDot2;
    q3 += qDot3;

    normalizeQuat(&q0, &q1, &q2, &q3);
}

float Madgwick::getRoll()
{
    return atan2f(q2 * q3 + q0 * q1, q0 * q0 + q3 * q3 - 0.5f) * RAD_TO_DEG;
}
/***************************************************************************************************************************/

//BLE setting
BleSerial ble;
/******************************************************************************************/
#define MOTOR_STBY    D0  // pin assignment of XIAO ESP32C3
#define MOTOR_AIN1    D1  // pin assignment of XIAO ESP32C3
#define MOTOR_AIN2    D2  // pin assignment of XIAO ESP32C3
#define MOTOR_PWM     D3  // pin assignment of XIAO ESP32C3
/******************************************************************************************/
#define D_V_MAX      120  // 120, PWM Max (V_MAX + PWM_BASE is the real max)
#define D_I_MAX      0.2  // 0.2, 
#define D_PWM_GAIN   1.0  // 1.0, 
#define D_PWM_BASE    40  //  40, 
#define D_LOOP_HZ    500  // 500, Hz of main loop
#define D_STOPTHETA   40  // 40, stop theta angle
#define D_LOOP_INIT  500  // 500, startup loops with motor off
#define D_TARGET   -12.2  // target roll
#define D_LOOP_TORQ   20  // K_t compensation update interval
#define D_T_GAIN      30  // torque feedback gain
/******************************************************************************************/
float target    =  D_TARGET; // target angle
float Kp        =    900; // P Gain
float Ki        =   3000; // I Gain
float Kd        =     20; // D Gain, 38
float stoptheta =     D_STOPTHETA; // stop theta angle
float Kt        =     D_T_GAIN; // torque feedback gain
int loop_torq   =     D_LOOP_TORQ; // K_t compensation update interval
/******************************************************************************************/
MPU6050 mpu;
Madgwick MadgwickF;
float roll, dt, target_ref, target_add;
float P, I, D, U, preP;
float power, Freq, pwm_base, pwm, vmax;

int16_t ax, ay, az, gx, gy, gz;
unsigned int loops = 0;
unsigned int pwm_int;
int pwm_sum = 0;
int loop_cnt_lim = 0;
volatile unsigned int pre_timer = 0;
volatile unsigned int timer = 0;
unsigned int time_loop;
unsigned int usec_loop;

char r_buf[256];
char ble_rx_buf[64];
unsigned int ble_rx_len = 0;
unsigned long last_ble_rx_ms = 0;
bool ble_rx_pending = false;
/******************************************************************************************/

String activeParameterForRead = "target"; 

void sendBleLine(const char *text)
{
  if (!ble.connected()) return;
  ble.println(text);
}

void applyParameterCommand(String status)
{
  status.trim();
  if (status.length() == 0) return;

  if (status == "r") {
    sendBleLine(r_buf);
    return;
  }

  int spaceindex = status.indexOf(' '); //index of space
  if (spaceindex < 0) return;

  String parameter = status.substring(0, spaceindex); //parameter name
  float value = status.substring(spaceindex, status.length()).toFloat();

  if (parameter == "1") {
    target = value;
  } else if(parameter == "2"){
    Kp = value;
  } else if(parameter == "3"){
    Ki = value;
  } else if(parameter == "4"){
    Kd = value;
  } else if(parameter == "5"){
    pwm_base = value;
  } else if(parameter == "6"){
    vmax = value;
  }
}

void processBleInput()
{
  while (ble.available() > 0) {
    int c = ble.read();
    if (c < 0) break;

    if (c == '\r' || c == '\n') {
      ble_rx_buf[ble_rx_len] = '\0';
      applyParameterCommand(String(ble_rx_buf));
      ble_rx_len = 0;
      ble_rx_pending = false;
    } else if (ble_rx_len < sizeof(ble_rx_buf) - 1) {
      ble_rx_buf[ble_rx_len++] = (char)c;
      last_ble_rx_ms = millis();
      ble_rx_pending = true;
    } else {
      ble_rx_len = 0;
      ble_rx_pending = false;
    }
  }

  if (ble_rx_pending && (millis() - last_ble_rx_ms) > 20) {
    ble_rx_buf[ble_rx_len] = '\0';
    applyParameterCommand(String(ble_rx_buf));
    ble_rx_len = 0;
    ble_rx_pending = false;
  }
}

void setup() 
{
  Wire.begin();
  Wire.setClock(400000);

  Serial.begin(115200);
  mpu.initialize();
  delay(300);

  ble.begin("Bcar-ESP32");

  pinMode(MOTOR_AIN1,  OUTPUT);
  pinMode(MOTOR_AIN2,  OUTPUT);
  pinMode(MOTOR_STBY,  OUTPUT);
  digitalWrite(MOTOR_AIN1,  LOW);
  digitalWrite(MOTOR_AIN2,  LOW); 
  digitalWrite(MOTOR_STBY, HIGH);

  target   = D_TARGET;
  target_ref = target;
  target_add = 0.0f;
  Freq     = D_LOOP_HZ;
  pwm_base = D_PWM_BASE;
  vmax = D_V_MAX;

  MadgwickF.begin(D_LOOP_HZ);
  MadgwickF.setGain(0.9); // Note

  for (int i=0; i<D_LOOP_HZ; i++){
    mpu.getMotion6(&ay, &ax, &az, &gy, &gx, &gz);
    MadgwickF.updateIMU(gz/131.0, gy/131.0, gx/131.0, az/16384.0, ay/16384.0, ax/16384.0);
    delayMicroseconds(1000000/D_LOOP_HZ);
  }
  MadgwickF.setGain(0.1); // Note

  dt = 1.0 / Freq;
  usec_loop = 1000000 / Freq;
}

/******************************************************************************************/
void loop()
{
  loops++;
  processBleInput();
 
  mpu.getMotion6(&ay, &ax, &az, &gy, &gx, &gz);
  MadgwickF.updateIMU(gz/131.0, gy/131.0, gx/131.0, az/16384.0, ay/16384.0, ax/16384.0);
  roll = MadgwickF.getRoll() - 90.0; // Note

  if (loop_cnt_lim >= loop_torq) {
    float target_add_tmp = target_add + Kt * pwm_sum * 0.000001f;
    if (fabsf(target_add_tmp) < 8.0f) target_add = target_add_tmp;
    pwm_sum = 0;
    loop_cnt_lim = 0;
  }

  target_ref = target + target_add;
  pwm_sum = (power < 0.0f) ? pwm_sum - (int)pwm_int : pwm_sum + (int)pwm_int;
  loop_cnt_lim++;
  
  ///// PID control
  P  = (target_ref - roll) / 90.0; 
  if(fabsf(I + P * dt) < D_I_MAX)  I += P * dt;  // cap
  D  = (P - preP) / dt;
  preP = P;

  power = Kp * P + Ki * I + Kd * D;
  pwm = (fabsf(power)>vmax) ? vmax : fabsf(power);
  pwm_int = (pwm + pwm_base) * D_PWM_GAIN;         // Note
  if (pwm_int > 255) pwm_int = 255;

  int motor_ctrl = 0;
  if (loops < D_LOOP_INIT ||
      roll < (target_ref - stoptheta) || (target_ref + stoptheta) < roll) {
    power = pwm = pwm_int = P = I = D = 0;
    motor_ctrl = 0;
    target_add = 0.0f;
    target_ref = target;
    pwm_sum = 0;
    loop_cnt_lim = 0;
  }else{
     motor_ctrl = (power < 0) ? 2 : 1;
  }

  analogWrite(MOTOR_PWM, pwm_int);  // pwm ranges from 0 to 255
  if     (motor_ctrl==1) { digitalWrite(MOTOR_AIN2,  LOW); digitalWrite(MOTOR_AIN1, HIGH); }
  else if(motor_ctrl==2) { digitalWrite(MOTOR_AIN2, HIGH); digitalWrite(MOTOR_AIN1,  LOW); }
  else                   { digitalWrite(MOTOR_AIN2,  LOW); digitalWrite(MOTOR_AIN1,  LOW); }

  if (loops%63 == 0){
    char buf[256];
    sprintf(buf, "%5d: %7.2f %7.2f %6d %7.2f\n", loops, target, target_add, time_loop, roll);
    Serial.print(buf);
  }

  sprintf(r_buf, "%.2f, %.2f, %.2f, %.2f, %.2f, %.2f", target, Kp, Ki, Kd, pwm_base, vmax);
  if (ble.connected() && loops%D_LOOP_HZ == 0) {
    sendBleLine(r_buf);
  }
  
  while ((timer - pre_timer) < usec_loop) {
    timer = micros(); // time in usec
  }
  time_loop = timer - pre_timer; // for debug
  pre_timer = timer;
}
/******************************************************************************************/
