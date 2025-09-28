<img width=100% src="https://capsule-render.vercel.app/api?type=waving&color=bb3AD6&height=120&section=header"/>

# 🚀 Sistema de Controle com MPU6050, Servo Motor e Display OLED

Este projeto utiliza o **Raspberry Pi Pico** para leitura de um sensor **MPU6050 (acelerômetro + giroscópio)**, exibição dos dados em um **display OLED SSD1306 (I2C)** e controle de um **servo motor via PWM**, além de indicar condições de inclinação perigosa através de um **LED de alerta**.

#
<p align="center">
    <img src="files\exemplo.gif" alt="exemplo em vídeo">
</p>

> _Projeto em funcionamento._

## 🛠️ Funcionalidades

* 📡 **Leitura do MPU6050**: coleta de aceleração e giroscópio em tempo real.
* 📊 **Cálculo de Pitch e Roll**: inclinação do dispositivo em graus.
* 🖥️ **Display OLED SSD1306**: mostra Pitch, Roll e velocidade do servo.
* ⚠️ **Detecção de Perigo**: exibe alerta “PERIGO – MUITO ÍNGREME” no display e acende o LED quando a inclinação ultrapassa limites seguros.
* ⚙️ **Controle de Servo Motor**: ajusta a posição/velocidade com base na inclinação.
* 💡 **LED de Alerta**: acende quando a inclinação for perigosa.

## 🔧 Hardware Utilizado

* [Raspberry Pi Pico (BitDogLab)](https://github.com/BitDogLab/BitDogLab)
* MPU6050 (acelerômetro + giroscópio)
* Display OLED SSD1306 (I2C)
* Servo motor padrão (controle por PWM)
* LED indicador

## ⚙️ Conexões

### 📌 MPU6050 (I2C0)

* **SDA → GPIO0**
* **SCL → GPIO1**

### 📌 Display OLED (I2C1)

* **SDA → GPIO14**
* **SCL → GPIO15**

### 📌 Servo Motor

* **Sinal → GPIO2** (PWM)

### 📌 LED

* **LED → GPIO13**

## 📸 Funcionamento

* Inclinação dentro dos limites:

  * Display mostra Pitch, Roll e velocidade.
  * LED **apagado**.

* Inclinação muito alta:

  * Display mostra alerta “PERIGO – MUITO ÍNGREME”.
  * LED **aceso**.
  * Servo ajustado para correção.
