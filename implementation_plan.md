# Plano de Implementação - Balança de Mistura de Tintas (Compatível com Inkmaker)

Este plano descreve o design e a implementação do código para uma balança de laboratório de mistura de tintas, utilizando um Arduino, um sensor de peso HX711 (célula de carga de 5kg), um display LCD 20x4 I2C e suporte a comandos Serial padrão de balanças comerciais para integração com o software **Inkmaker**.

## Visão Geral do Sistema

A balança irá funcionar tanto de forma autônoma (usando botões locais) quanto controlada pelo computador via comandos na interface Serial (emulação de protocolo comercial como Sartorius SBI ou Mettler Toledo SICS, comumente usados pelo software **Inkmaker**).

### Funcionalidades Propostas
1. **Comunicação Serial Comercial (Inkmaker)**:
   - Resposta a comandos padrão de balanças comerciais:
     - `SI` ou `S`: Envia o peso atual/estável via Serial.
     - `T` ou `TI`: Executa a Tara.
     - `Z`: Executa o Zero da balança.
   - Envio contínuo ou sob demanda de peso formatado.
2. **Interface LCD 20x4 I2C**:
   - Exibição em tempo real do peso medido (ex: `  123.45 g`).
   - Indicação de estabilidade do peso.
   - Indicação de unidade ativa (g, kg).
   - Exibição de comandos recebidos via Serial (ex: "Tara remota...").
3. **Controle por Botões Físicos**:
   - **TARA**: Zera o peso relativo do recipiente.
   - **UNIDADE**: Altera a unidade de medida (ex: Gramas `g` para Quilogramas `kg`).
   - **OK**: Botão de confirmação de etapa (pode enviar um comando Serial de confirmação).

---

## Hardware e Conexões

### Pinos Definidos
* **HX711 (Célula de Carga de 5Kg)**:
  * `DT` (Data) -> Porta digital **D3**
  * `SCK` (Clock) -> Porta digital **D2**
* **Display LCD 20x4 I2C (LCD2004/2007)**:
  * `SDA` -> Porta analógica **A4**
  * `SCL` -> Porta analógica **A5**
* **Botões Físicos**:
  * `Botão TARA` -> Porta digital **D4** (com pull-up interno)
  * `Botão UNIDADE` -> Porta digital **D5** (com pull-up interno)
  * `Botão OK` -> Porta digital **D6** (com pull-up interno)

---

## Protocolo Serial Emulado (Exemplo: Mettler Toledo SICS / Sartorius SBI)

O software Inkmaker enviará comandos e a balança responderá no formato esperado:
* **Comando `S` ou `SI`**: Envia o peso imediatamente.
  * *Resposta esperada:* `S S      123.4 g\r\n` (onde `S S` indica peso estável, seguido do valor alinhado e da unidade).
* **Comando `T` ou `TI`**: Executa a tara.
  * *Resposta esperada:* `T S      0.0 g\r\n` (tara executada com sucesso).
* **Comando `Z`**: Executa o zero.
  * *Resposta esperada:* `ZH        0.0 g\r\n` (zero executado).

---

## Bibliotecas Necessárias

1. **HX711 Arduino Library** (Bogdan Necula)
2. **LiquidCrystal_I2C** (Frank de Brabander)
3. **Wire** (Nativa do Arduino)

---

## Arquivos Modificados/Criados

### [MODIFY] [BalancaLCD2004.ino](file:///c:/Users/cesar/OneDrive/Documents/Arduino/BalancaLCD2004/BalancaLCD2004/BalancaLCD2004.ino)
* Implementação do firmware contendo:
  - Setup do display LCD e do módulo HX711 (calibrado para célula de 5kg).
  - Lógica de leitura contínua e filtragem de ruído do HX711.
  - Leitura dos botões físicos (Tara, Unidade, OK) com debounce.
  - Parser de comandos Serial para responder às requisições do Inkmaker.
  - Layout limpo e moderno no LCD de 20x4.

---

## Verificação e Calibração

1. **Modo de Calibração**: O código incluirá um comando Serial especial (ex: `CAL=<peso_conhecido>`) para que o usuário possa calibrar o fator de escala do HX711 facilmente sem precisar reprogramar o Arduino. O valor calibrado poderá ser armazenado na EEPROM do Arduino para persistência.
