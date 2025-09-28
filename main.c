#include <stdio.h>
#include <string.h>
#include <math.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/pwm.h"
#include "display/ssd1306_i2c.h"

// Área de renderização do display
struct render_area frame_area = {
    start_col: 0,
    end_col : SSD1306_WIDTH - 1,
    start_page : 0,
    end_page : SSD1306_NUM_PAGES - 1
    };

// Buffer para o display
uint8_t display_buf[SSD1306_BUF_LEN];

// MPU6050
#define I2C_PORT i2c0
#define SDA_PIN 0
#define SCL_PIN 1
#define MPU6050_ADDR 0x68
#define MPU6050_REG_PWR_MGMT_1 0x6B
#define MPU6050_REG_ACCEL_XOUT_H 0x3B

// Servo (PWM)
#define SERVO_PIN 2
#define SERVO_NEUTRAL_US 1500.0f   // neutro = parado
#define SERVO_RANGE_US   1000.0f   // ±1000us (500–2500 us)
static volatile int8_t g_speed = 0;  // -100 a +100

// LED
#define LED_PIN 13

// Função para escrever no registrador
void mpu6050_write(uint8_t reg, uint8_t data) {
    uint8_t buf[2] = {reg, data};
    i2c_write_blocking(I2C_PORT, MPU6050_ADDR, buf, 2, false);
}

// Função para ler blocos do MPU6050
void mpu6050_read(uint8_t reg, uint8_t *buf, uint8_t len) {
    i2c_write_blocking(I2C_PORT, MPU6050_ADDR, &reg, 1, true);
    i2c_read_blocking(I2C_PORT, MPU6050_ADDR, buf, len, false);
}

// Inicializa o MPU6050
void mpu6050_init() {
    mpu6050_write(MPU6050_REG_PWR_MGMT_1, 0x00); // Desliga sleep
    sleep_ms(100);
}

// Converte 2 bytes em inteiro de 16 bits
int16_t combine_bytes(uint8_t msb, uint8_t lsb) {
    return (int16_t)((msb << 8) | lsb);
}

// --- Servo ---
void servo_init() {
    gpio_set_function(SERVO_PIN, GPIO_FUNC_PWM);
    uint slice = pwm_gpio_to_slice_num(SERVO_PIN);

    pwm_config cfg = pwm_get_default_config();
    pwm_config_set_clkdiv(&cfg, 125.0f);   // 1 tick = 1 µs
    pwm_config_set_wrap(&cfg, 20000 - 1);  // 20ms período
    pwm_init(slice, &cfg, true);
}

// Ajusta pulso em us
void servo_pulse_us(float us) {
    uint slice = pwm_gpio_to_slice_num(SERVO_PIN);
    uint chan  = pwm_gpio_to_channel(SERVO_PIN);
    pwm_set_chan_level(slice, chan, (uint16_t)(us));
}

// Define velocidade (-100 = máx anti-horário, 0 = parado, +100 = máx horário)
void servo_set_speed(int8_t speed) {
    if (speed < -100) speed = -100;
    if (speed > 100)  speed = 100;
    g_speed = speed;

    float us = SERVO_NEUTRAL_US + (speed / 100.0f) * SERVO_RANGE_US;
    servo_pulse_us(us);
    printf("Velocidade: %d\n", g_speed);
}

int main() {
    stdio_init_all();
    sleep_ms(2000);

    //configuração do display ssd1306
    i2c_init(i2c1, 400 * 1000);
    gpio_set_function(14, GPIO_FUNC_I2C);
    gpio_set_function(15, GPIO_FUNC_I2C);
    gpio_pull_up(14);
    gpio_pull_up(15);
    SSD1306_init();

    calc_render_area_buflen(&frame_area);
    memset(display_buf, 0, SSD1306_BUF_LEN);
    

    render(display_buf, &frame_area);

    // Inicializa I2C
    i2c_init(I2C_PORT, 400 * 1000);
    gpio_set_function(SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(SDA_PIN);
    gpio_pull_up(SCL_PIN);

    mpu6050_init();
    printf("MPU6050 inicializado!\n");

    // Servo
    servo_init();
    servo_set_speed(0); // inicia parado

    // LED
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);
    gpio_put(LED_PIN, 0);

    while (true) {
        uint8_t buf[14];
        mpu6050_read(MPU6050_REG_ACCEL_XOUT_H, buf, 14);

        int16_t accel_x = combine_bytes(buf[0], buf[1]);
        int16_t accel_y = combine_bytes(buf[2], buf[3]);
        int16_t accel_z = combine_bytes(buf[4], buf[5]);

        int16_t gyro_x = combine_bytes(buf[8], buf[9]);
        int16_t gyro_y = combine_bytes(buf[10], buf[11]);
        int16_t gyro_z = combine_bytes(buf[12], buf[13]);

        // Conversão para g (assumindo sensibilidade padrão ±2g -> 16384 LSB/g)
        float ax = accel_x / 16384.0f;
        float ay = accel_y / 16384.0f;
        float az = accel_z / 16384.0f;

        // Conversão para °/s (±250°/s -> 131 LSB/°/s)
        float gx = gyro_x / 131.0f;
        float gy = gyro_y / 131.0f;
        float gz = gyro_z / 131.0f;

        // Cálculo simples de inclinação (em graus)
        float pitch = atan2(ax, sqrt(ay * ay + az * az)) * 180.0 / M_PI;
        float roll  = atan2(ay, sqrt(ax * ax + az * az)) * 180.0 / M_PI;

        printf("Acel[g]: X=%.2f Y=%.2f Z=%.2f | Gyro[°/s]: X=%.2f Y=%.2f Z=%.2f | Pitch=%.2f° Roll=%.2f°\n",
               ax, ay, az, gx, gy, gz, pitch, roll);

        // Mapeamento: -90° → -90%, 0° → 0%, 90° lux → +90%
        float speed = (pitch + roll);

        if ((speed > 80) || (speed < -80)){
            // Converte o valor do sensor para string
            char speed_str[16];
            sprintf(speed_str, "%.1f deg", speed);
            
            // Atualiza o display
            memset(display_buf, 0, SSD1306_BUF_LEN);
            WriteString(display_buf, 5, 8, "PERIGO");
            WriteString(display_buf, 5, 24, "MUITO INGRIME");
            WriteString(display_buf, 5, 40, speed_str);
            render(display_buf, &frame_area);

            gpio_put(LED_PIN, 1); // acende o LED
        }
        else{
            // Converte o valor do sensor para string
            char pitch_str[16];
            sprintf(pitch_str, "Pitch= %.1f deg", pitch);
            char roll_str[16];
            sprintf(roll_str, "Roll= %.1f deg", roll);
            char speed_str[16];
            sprintf(speed_str, "Speed= %.1f%%", speed);
            
            // Atualiza o display
            memset(display_buf, 0, SSD1306_BUF_LEN);
            WriteString(display_buf, 5, 8, pitch_str);
            WriteString(display_buf, 5, 24, roll_str);
            WriteString(display_buf, 5, 40, speed_str);
            render(display_buf, &frame_area);

            gpio_put(LED_PIN, 0); // apaga o LED
        }

        // Saturação
        if (speed < -100) speed = -100;
        if (speed > 100)  speed = 100;

        // Deadzone de ±10% para evitar oscilações
        if (speed > -10 && speed < 10) {
            speed = 0;
        }

        servo_set_speed((int8_t)speed);
        printf("Velocidade servo: %.1f%%\n", speed);

        sleep_ms(500);
    }
}