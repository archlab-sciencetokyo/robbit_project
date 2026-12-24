/***************************************************************************************************************************/
/* robbit(Two-wheeled Self Balancing Car Project) since 2025-10 Copyright(c) 2025 Archlab. Science Tokyo                   */
/* Released under the MIT license https://opensource.org/licenses/mit                                                      */
/*                                                                                                                         */
/* This program links to the MIT-licensed Madgwick filter wrapper contained in the 'Madgwick' directory.                   */
/***************************************************************************************************************************/

#include <cstdint>
#include <cmath>
#include "st7789.h"
#include "MadgwickAHRS.h"

/******************************************************************************************/
int constrain(int value, int min, int max){
    if (value<min) return min;
    if (value>max) return max;
    return value;
}

/******************************************************************************************/
#define COLOR_BLACK   0
#define COLOR_BLUE    1
#define COLOR_GREEN   2
#define COLOR_CYAN    3
#define COLOR_RED     4
#define COLOR_MAGENTA 5
#define COLOR_YELLOW  6
#define COLOR_WHITE   7
/******************************************************************************************/
///// MMIO
volatile int *const MPU_ADDR_ayax = (volatile int *)0x30000000;
volatile int *const MPU_ADDR_gxaz = (volatile int *)0x30000004;
volatile int *const MPU_ADDR_gzgy = (volatile int *)0x30000008;
volatile int *const MPU_ADDR_TIME = (volatile int *)0x30000010;
///// CTRL
volatile int *const MTR_ADDR_ctrl = (volatile int *)0x30000040;
///// button
volatile int *const BUTTON_ADDR   = (volatile int *)0x30000044;
volatile int *const BUTTON_ACK_ADDR = (volatile int *)0x30000048;

// ディスプレイ無し
// /******************************************************************************************/
// #define FREQ         100   // Timer frequency(100KHz)
// #define LOOP_HZ      1200  // Hz of main loop
// #define PWM_BASE      38   // Incremental PWM signal 
// #define V_MIN          0   // PWM Min
// #define V_MAX        130   // PWM Max (V_MAX + PWM_BASE is the real max)
// #define I_MAX        0.4f  // Anti-windup
// #define PWM_GAIN     1.0f  // PWM signal magnitude
// #define STOPTHETA     50   // Motion Stop Angle
// #define LOOP_INIT    500   //  
// /******************************************************************************************/
// #define TARGET       -70   // robbit target angle * 10, horiazon = 0.0
// #define P_GAIN       1200  // Size of proportional element
// #define I_GAIN       3000  // Size of integral element
// #define D_GAIN         50  // Size of differential component
// #define LOOP_TORQ      30  // K_t compensation update interval
// #define T_GAIN         40  // Torque feedback gain
// /******************************************************************************************/

/******************************************************************************************/
#define FREQ         100   // Timer frequency(100KHz)
#define LOOP_HZ      1200  // Hz of main loop
#define PWM_BASE      45   // Incremental PWM signal 
#define V_MIN          0   // PWM Min
#define V_MAX        130   // PWM Max (V_MAX + PWM_BASE is the real max)
#define I_MAX        0.4f  // Anti-windup
#define PWM_GAIN     1.0f  // PWM signal magnitude
#define STOPTHETA     50   // Motion Stop Angle
#define LOOP_INIT    500   //  
/******************************************************************************************/
#define TARGET       -70   // robbit target angle * 10, horiazon = 0.0
#define P_GAIN       1200  // Size of proportional element
#define I_GAIN       3000  // Size of integral element
#define D_GAIN         50  // Size of differential component
#define LOOP_TORQ      30  // K_t compensation update interval
#define T_GAIN         50  // Torque feedback gain
/******************************************************************************************/

typedef struct parameters
{
    float Kp = P_GAIN;
    float Ki = I_GAIN;
    float Kd = D_GAIN;
    float target = TARGET * 0.1f;
    float Vmin = V_MIN;
    float Vmax = V_MAX;
    float Kt = T_GAIN;
    float pwm_base = PWM_BASE;
    int loop_torq = LOOP_TORQ;
} Parameters;

static int append_uint_dec(char *buf, unsigned int value)
{
    char tmp[10];
    int len = 0;

    if (value == 0) {
        buf[0] = '0';
        return 1;
    }
    while (value) {
        tmp[len++] = (char)('0' + (value % 10));
        value /= 10;
    }
    for (int i = 0; i < len; i++) buf[i] = tmp[len - 1 - i];
    return len;
}

static int append_int_dec(char *buf, int value)
{
    int len = 0;
    unsigned int magnitude;

    if (value < 0) {
        buf[len++] = '-';
        magnitude = 0u - (unsigned int)value;
    } else {
        magnitude = (unsigned int)value;
    }
    return len + append_uint_dec(buf + len, magnitude);
}

static void format_int_line(char *buf, int value, int width)
{
    char tmp[12];
    int len = append_int_dec(tmp, value);
    int pos = 0;

    while (pos + len < width) buf[pos++] = ' ';
    for (int i = 0; i < len; i++) buf[pos++] = tmp[i];
    buf[pos++] = '\n';
    buf[pos] = '\0';
}

static void format_fixed2_line(char *buf, float value, int width)
{
    char tmp[16];
    int len = 0;

    if (value < 0.0f) {
        tmp[len++] = '-';
        value = -value;
    }
    unsigned int integer_part = (unsigned int)value;
    unsigned int fraction_part =
        (unsigned int)((value - (float)integer_part) * 100.0f + 0.5f);
    if (fraction_part >= 100) {
        integer_part++;
        fraction_part -= 100;
    }
    len += append_uint_dec(tmp + len, integer_part);
    tmp[len++] = '.';
    tmp[len++] = (char)('0' + (fraction_part / 10));
    tmp[len++] = (char)('0' + (fraction_part % 10));

    int pos = 0;
    while (pos + len < width) buf[pos++] = ' ';
    for (int i = 0; i < len; i++) buf[pos++] = tmp[i];
    buf[pos++] = '\n';
    buf[pos] = '\0';
}

int main() {
    pg_lcd_reset();
    Madgwick MadgwickFilter; 

    Parameters parameter;
    float roll = 0.0f, dt, P = 0.0f, I = 0.0f, D = 0.0f, preP = 0.0f;
    float power = 0.0f, pwm = 0.0f;
    int16_t ax, ay, az, gx, gy, gz;

    MadgwickFilter.begin((float)LOOP_HZ);
    dt = 1.0f / (float)LOOP_HZ;

    unsigned int loops = 0;
    int init = 1;
    volatile int pre_timer = 0;
    volatile int timer = 0;
    unsigned int t1 = 1;
    unsigned int t2 = 1;
    volatile unsigned int button = 0;
    unsigned int pwm_int = 0;
    int param_select = 1;
    int pwm_sum = 0;
    int loop_cnt_lim = 0;
    float target_add = 0.0f;
    float target_ref = parameter.target;
    
    while (1) {
        loops++;

        {
            //get acceralation and angular velocity 
            int16_t ax, ay, az, gx, gy, gz;
            unsigned int data;
            data = *(MPU_ADDR_ayax);
            ax = data & 0xffff;
            ay = data >> 16;

            data = *(MPU_ADDR_gxaz);
            az = data & 0xffff;
            gx = data >> 16;

            data = *(MPU_ADDR_gzgy);
            gy = data & 0xffff;
            gz = data >> 16;

            // Use rotation about sensor X for the fore/aft balancing roll.
            // Map sensor axes to filter axes (X, Z, -Y), preserving handedness.
            MadgwickFilter.updateIMU(gx / 131.0f, gz / 131.0f, -gy / 131.0f,
                                     ax / 16384.0f, az / 16384.0f, -ay / 16384.0f);
            roll = MadgwickFilter.getRoll();
        }

        if (loop_cnt_lim >= parameter.loop_torq) {
            float target_add_tmp =
                target_add + parameter.Kt * pwm_sum * 0.000001f;
            if (fabsf(target_add_tmp) < 8.0f) target_add = target_add_tmp;
            pwm_sum = 0;
            loop_cnt_lim = 0;
        }

        target_ref = parameter.target + target_add;
        pwm_sum = (power < 0.0f) ?
            pwm_sum - (int)pwm_int : pwm_sum + (int)pwm_int;
        loop_cnt_lim++;
        
        // PID control
        P = (target_ref - roll) / 90.0f;
        if(fabsf(I + P * dt) < I_MAX)  I += P * dt;  // cap
        D = (P - preP) / dt;
        preP = P;

        power = parameter.Kp * P + parameter.Ki * I + parameter.Kd * D;

        //PWM control
        pwm = (fabsf(power)>parameter.Vmax) ? parameter.Vmax : fabsf(power);
        pwm_int = (pwm + parameter.pwm_base) * PWM_GAIN;         
        if (pwm_int > 255) pwm_int = 255;

        //motor control signal
        int motor_ctrl = 0;
        if (loops <  LOOP_INIT ||
            roll < (target_ref - STOPTHETA) || (target_ref + STOPTHETA) < roll) {
            power = pwm = pwm_int = P = I = D = 0;
            motor_ctrl = 0;
            target_add = 0.0f;
            target_ref = parameter.target;
            pwm_sum = 0;
            loop_cnt_lim = 0;
        }
        else {
            motor_ctrl = (power < 0) ? 2 : 1;
        }
        
        *(MTR_ADDR_ctrl) = (pwm_int & 0xff) | (motor_ctrl << 16); // control motor

        //Recording of elapsed time
        timer = *(MPU_ADDR_TIME);
        if(loops%100==0) {
            t2 = t1;
            t1 = timer;
        }

        /***** change parameter by bush button *****/
        /****************************************************************************/
        if (loops%100==0){
            
            button = *(BUTTON_ADDR);  // check button pushing
            // Acknowledge the latched press event; a held button acts once.
            *(BUTTON_ACK_ADDR) = button;

            if (button == 3) {
                param_select = (param_select==6) ? 1 : param_select+1;
            }

            if (param_select==1) { ///// target
                if     (button == 1) parameter.target -= 0.1f; // 0.001;
                else if(button == 2) parameter.target += 0.1f; // 0.001;
            }
            if (param_select==2) { ///// P
                if     (button == 1) parameter.Kp = parameter.Kp * 0.98f;
                else if(button == 2) parameter.Kp = parameter.Kp * 1.02f;
            }
            if (param_select==3) { ///// I
                if     (button == 1) parameter.Ki = parameter.Ki * 0.98f;
                else if(button == 2) parameter.Ki = parameter.Ki * 1.02f;
            }
            if (param_select==4) { ///// D
                if     (button == 1) parameter.Kd = parameter.Kd * 0.98f;
                else if(button == 2) parameter.Kd = parameter.Kd * 1.02f;
            }
            if (param_select==5) { ///// PWM_BASE
                if     (button == 1) parameter.pwm_base -= 1.0f;
                else if(button == 2) parameter.pwm_base += 1.0f;
            }
            if (param_select==6) { ///// Vmax
                if     (button == 1) parameter.Vmax -= 1.0f;
                else if(button == 2) parameter.Vmax += 1.0f;
            }
        }

        /***** prints info to st7789 display  *****/
        /****************************************************************************/
        if (init) {
            init = 0;
            pg_lcd_set_pos(0, 0);
            pg_lcd_prints_color("robbit v1\n", COLOR_MAGENTA);
            pg_lcd_prints("roll\n");
            pg_lcd_prints("power\n");
            pg_lcd_prints("PWM\n");
            pg_lcd_prints("\n");
            pg_lcd_prints_color("target\n",   COLOR_CYAN);
            pg_lcd_prints_color("P_gain\n",   COLOR_CYAN);
            pg_lcd_prints_color("I_gain\n",   COLOR_CYAN);
            pg_lcd_prints_color("D_gain\n",   COLOR_CYAN);
            pg_lcd_prints_color("PWM_Base\n", COLOR_YELLOW);
            pg_lcd_prints_color("Vmax\n",     COLOR_YELLOW);
            pg_lcd_prints("loops\n");  //pg_lcd_prints("loop\n");
            pg_lcd_prints("timer\n");
            pg_lcd_prints("freq\n");
        }
        char buf[32];

        pg_lcd_set_pos(13,0); format_int_line(buf, param_select, 2);    pg_lcd_prints(buf);
        switch (loops % 13)
        {
        case 0:
            /* code */
            pg_lcd_set_pos(8, 1); format_fixed2_line(buf, roll, 7);    pg_lcd_prints(buf);
            break;
        case 1:
            pg_lcd_set_pos(6, 2); format_fixed2_line(buf, power, 9); pg_lcd_prints(buf);
            break;
        case 2:
            pg_lcd_set_pos(6, 3); format_fixed2_line(buf, pwm, 9);   pg_lcd_prints(buf);
            break;
        case 3:
            pg_lcd_set_pos(8, 5); format_fixed2_line(buf, parameter.target, 7);pg_lcd_prints_color(buf, COLOR_CYAN);
            break;
        case 4:
            pg_lcd_set_pos(8, 6); format_fixed2_line(buf, parameter.Kp, 7);  pg_lcd_prints_color(buf, COLOR_CYAN);
            break;
        case 5:
            pg_lcd_set_pos(8, 7); format_fixed2_line(buf, parameter.Ki, 7);  pg_lcd_prints_color(buf, COLOR_CYAN);
            break;
        case 6:
            pg_lcd_set_pos(8, 8); format_fixed2_line(buf, parameter.Kd, 7);  pg_lcd_prints_color(buf, COLOR_CYAN);
            break;
        case 7:
            pg_lcd_set_pos(8, 9); format_fixed2_line(buf, parameter.pwm_base, 7);pg_lcd_prints_color(buf, COLOR_YELLOW);
            break;
        case 8:
            pg_lcd_set_pos(8,10); format_fixed2_line(buf, parameter.Vmax, 7);  pg_lcd_prints_color(buf, COLOR_YELLOW);
            break;
        case 9:
            pg_lcd_set_pos(5,11); format_int_line(buf, loops, 10);   pg_lcd_prints(buf);
            break;
        case 10:
            pg_lcd_set_pos(5,12); format_int_line(buf, timer, 10);   pg_lcd_prints(buf);
            break;
        case 11:
            // No measurement is available until the timer samples differ.
            pg_lcd_set_pos(5,13);
            format_int_line(buf, (t1 != t2) ? (FREQ * 100000)/(t1 - t2) : 0, 10);
            pg_lcd_prints(buf);
            break;
        case 12:
            pg_lcd_set_pos(2,14);
            if (motor_ctrl==0) pg_lcd_prints_color("*** STOP***\n", COLOR_RED);
            if (motor_ctrl==1) pg_lcd_prints_color("*** FWD ***\n", COLOR_CYAN);
            if (motor_ctrl==2) pg_lcd_prints_color("*** REV ***\n", COLOR_BLACK);
        default:
            break;
        }
        /****************************************************************************/        
        
        while(1){ ///// delay
            timer = *(MPU_ADDR_TIME);
            if (abs(timer - pre_timer + 1) >= ((FREQ * 1000)/LOOP_HZ)) break;
        }
        pre_timer = timer;
        
    }
    return 0;
}
/******************************************************************************************/
