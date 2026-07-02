# Balança Comercial de Mistura de Tintas - Arduino

Este projeto consiste em uma balança de laboratório de alta precisão para mistura de tintas baseada em Arduino. A balança é equipada com uma célula de carga de 5Kg, módulo amplificador HX711, display LCD 20x4 I2C e três botões de interação física. Ela emula o protocolo de comunicação de balanças comerciais (padrão Mettler Toledo SICS / Sartorius SBI), integrando-se perfeitamente com softwares de medição industriais, como o **Inkmaker**.

---

## 🛠️ Especificações Técnicas

*   **Microcontrolador**: Arduino (Uno, Nano ou compatível)
*   **Sensor de Peso**: Célula de carga de 5Kg com conversor HX711 (ADC 24 bits)
*   **Interface Visual**: Display LCD 20x4 I2C
*   **Botões de Controle**: TARA, UNIDADE e OK (Confirmação)
*   **Protocolo de Comunicação**: Serial RS-232 / TTL (Baud rate: 9600, 8N1)
*   **Armazenamento**: EEPROM interna para salvar fatores de calibração

---

## 🔌 Diagrama de Conexão

| Componente | Pino Arduino | Observações |
| :--- | :--- | :--- |
| **HX711 (DT)** | `D3` | Linha de Dados da Célula de Carga |
| **HX711 (SCK)** | `D2` | Linha de Clock da Célula de Carga |
| **LCD I2C (SDA)** | `A4` | Barramento I2C Dados |
| **LCD I2C (SCL)** | `A5` | Barramento I2C Clock |
| **Botão TARA** | `D4` | Aciona a tara (Zera o recipiente) |
| **Botão UNIDADE** | `D5` | Alterna a unidade (`g` / `kg`) |
| **Botão OK** | `D6` | Envia sinal de confirmação via Serial |

*Nota: Os botões utilizam os resistores de pull-up internos do Arduino, portanto, devem ser conectados diretamente entre o pino digital correspondente e o terra (GND).*

---

## 📚 Bibliotecas Necessárias

Instale estas bibliotecas antes de compilar o código através do gerenciador de bibliotecas do Arduino IDE:
1.  **HX711 Arduino Library** (por Bogdan Necula)
2.  **LiquidCrystal_I2C** (por Frank de Brabander)

---

## 💻 Protocolo de Comunicação Serial

A balança comunica-se a **9600 bps** e processa os comandos abaixo:

| Comando | Descrição | Resposta da Balança |
| :--- | :--- | :--- |
| **`S`** ou **`SI`** | Requisita peso atual | `S S      <peso> g` (Estável)<br>`S D      <peso> g` (Instável) |
| **`T`** ou **`TI`** | Executa a Tara | `T S      0.00 g` |
| **`Z`** | Executa o Zero físico | `ZH        0.00 g` |
| **`CAL=<peso>`** | Calibra com peso de referência | `CALIBRACAO OK! Fator: <fator>` |

---

## 🚀 Como Iniciar

1.  Faça as ligações físicas conforme o [Diagrama de Conexão](#-diagrama-de-conexao).
2.  Abra o arquivo `BalancaLCD2004.ino` na IDE do Arduino.
3.  Carregue o firmware na sua placa Arduino.
4.  Realize a calibração inicial seguindo as instruções do [Manual de Instruções](MANUAL.md).
