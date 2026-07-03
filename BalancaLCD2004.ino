#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <HX711.h>
#include <EEPROM.h>

// --- CONFIGURAÇÕES DE HARDWARE ---
// Célula de Carga HX711
const int HX711_DT =3;
const int HX711_SCK =2;

// Botões Físicos (com Pull-up Interno)
const int BTN_TARA = 4;
const int BTN_UNIDADE = 5;
const int BTN_OK = 6;

// Endereço I2C do Display LCD (comum: 0x27 ou 0x3F)
// Configurado para LCD 20x4 (20 colunas, 4 linhas)
LiquidCrystal_I2C lcd(0x23, 20, 4);
HX711 scale;

// --- VARIÁVEIS DO SISTEMA ---
float pesoAtual = 0.0;
float pesoAnterior = 0.0;
bool pesoEstavel = true;
unsigned long ultimoTempoEstabilidade = 0;
const float margemEstabilidade = 0.15; // Margem de variação para considerar instável (em gramas)

// Configurações de Calibração (Salvas na EEPROM)
const int EEPROM_ADDR_CAL_FACTOR = 0;
const int EEPROM_ADDR_TARA_OFFSET = 10;
float fatorCalibracao = 420.0; // Valor padrão aproximado (ajustar na calibração)
long taraOffset = 0;

// Estados dos Botões
bool estadoAnteriorTara = HIGH;
bool estadoAnteriorUnidade = HIGH;
bool estadoAnteriorOk = HIGH;
unsigned long ultimoDebounceTara = 0;
unsigned long ultimoDebounceUnidade = 0;
unsigned long ultimoDebounceOk = 0;
const unsigned long tempoDebounce = 50; // milissegundos

// Unidades de Medida
enum Unidade { GRAMAS, KILOGRAMAS };
Unidade unidadeAtual = GRAMAS;

// Buffer Serial
String inputString = "";
bool stringComplete = false;

// --- DECLARAÇÕES DE FUNÇÕES ---
void carregarConfiguracoes();
void salvarConfiguracoes();
void lerPeso();
void processarBotoes();
void processarSerial();
void atualizarLCD();
void enviarDadosInkmaker(String status, float valor);
void calibrarBalanca(float pesoReferencia);

void setup() {
  // Inicialização da Serial para comunicação comercial (Inkmaker)
  // Geralmente usa-se 9600 ou 4800 bps. Padrão comercial comum: 9600, 8N1.
  Serial.begin(9600);
  inputString.reserve(50);

  // Configuração dos Pinos dos Botões
  pinMode(BTN_TARA, INPUT_PULLUP);
  pinMode(BTN_UNIDADE, INPUT_PULLUP);
  pinMode(BTN_OK, INPUT_PULLUP);

  // Inicialização do LCD
  lcd.init();
  lcd.backlight();
  lcd.noCursor();
  lcd.noBlink();
  lcd.clear();
  
  lcd.setCursor(0, 0);
  lcd.print(F("   BALANCA TINTAS   "));
  lcd.setCursor(0, 1);
  lcd.print(F("   INICIALIZANDO    "));
  
  // Carrega calibração anterior da EEPROM
  carregarConfiguracoes();

  // Inicialização do HX711
  scale.begin(HX711_DT, HX711_SCK);
  scale.set_scale(fatorCalibracao);
  
  lcd.setCursor(0, 2);
  lcd.print(F("Aguarde, zerando... "));
  delay(1000);
  
  scale.tare(); // Executa a tara inicial
  taraOffset = scale.get_offset();
  
  lcd.clear();
}

void loop() {
  lerPeso();
  processarBotoes();
  processarSerial();
  atualizarLCD();
}

// --- LEITURA DO PESO ---
void lerPeso() {
  if (scale.is_ready()) {
    // Obtém leitura bruta rápida (1 amostra) da célula de carga
    float pesoBruto = scale.get_units(1);
    
    // Calcula a diferença para determinar a taxa de variação
    float diferenca = abs(pesoBruto - pesoAtual);
    float alpha;

    // Lógica adaptativa para o fator do filtro (alpha)
    if (diferenca > 15.0) {
      alpha = 0.70; // Grande variação (despejo de tinta rápido): resposta imediata
    } else if (diferenca > 1.0) {
      alpha = 0.25; // Variação média: resposta moderada
    } else {
      alpha = 0.05; // Repouso ou ajuste fino: filtro ultra forte para eliminar oscilações das casas decimais
    }

    // Fórmula do Filtro Exponencial Adaptativo
    pesoAtual = (alpha * pesoBruto) + ((1.0 - alpha) * pesoAtual);
    
    // Lógica de estabilidade baseada no peso suavizado
    if (abs(pesoAtual - pesoAnterior) > margemEstabilidade) {
      pesoEstavel = false;
      ultimoTempoEstabilidade = millis();
    } else if (millis() - ultimoTempoEstabilidade > 1000) { // 1 segundo sem alteração = estável
      pesoEstavel = true;
    }
    pesoAnterior = pesoAtual;
  }
}

// --- PROCESSAMENTO DOS BOTÕES ---
void processarBotoes() {
  unsigned long tempoAgora = millis();

  // Botão TARA
  int leituraTara = digitalRead(BTN_TARA);
  if (leituraTara != estadoAnteriorTara) {
    ultimoDebounceTara = tempoAgora;
  }
  if ((tempoAgora - ultimoDebounceTara) > tempoDebounce) {
    if (leituraTara == LOW && estadoAnteriorTara == HIGH) {
      scale.tare();
      taraOffset = scale.get_offset();
      salvarConfiguracoes();
      
      lcd.setCursor(0, 3);
      lcd.print(F("TARA EXECUTADA...   "));
      delay(500);
      lcd.setCursor(0, 3);
      lcd.print(F("                    "));
    }
  }
  estadoAnteriorTara = leituraTara;

  // Botão UNIDADE
  int leituraUnidade = digitalRead(BTN_UNIDADE);
  if (leituraUnidade != estadoAnteriorUnidade) {
    ultimoDebounceUnidade = tempoAgora;
  }
  if ((tempoAgora - ultimoDebounceUnidade) > tempoDebounce) {
    if (leituraUnidade == LOW && estadoAnteriorUnidade == HIGH) {
      if (unidadeAtual == GRAMAS) {
        unidadeAtual = KILOGRAMAS;
      } else {
        unidadeAtual = GRAMAS;
      }
    }
  }
  estadoAnteriorUnidade = leituraUnidade;

  // Botão OK (Confirmação manual)
  int leituraOk = digitalRead(BTN_OK);
  if (leituraOk != estadoAnteriorOk) {
    ultimoDebounceOk = tempoAgora;
  }
  if ((tempoAgora - ultimoDebounceOk) > tempoDebounce) {
    if (leituraOk == LOW && estadoAnteriorOk == HIGH) {
      // Envia uma string de status para o computador
      Serial.print(F("OK\r\n"));
      
      lcd.setCursor(0, 3);
      lcd.print(F("OK CONFIRMADO!      "));
      delay(600);
      lcd.setCursor(0, 3);
      lcd.print(F("                    "));
    }
  }
  estadoAnteriorOk = leituraOk;
}

// --- COMUNICAÇÃO SERIAL (PROTOCOLO INKMAKER/COMERCIAL) ---
void processarSerial() {
  while (Serial.available()) {
    char inChar = (char)Serial.read();
    if (inChar == '\n' || inChar == '\r') {
      if (inputString.length() > 0) {
        stringComplete = true;
      }
    } else {
      inputString += inChar;
    }
  }

  if (stringComplete) {
    inputString.trim();
    
    // Comando SI / S - Enviar Peso
    if (inputString.equalsIgnoreCase("SI") || inputString.equalsIgnoreCase("S")) {
      // Formato Mettler SICS: "S S      12.34 g" (para estável) ou "S D      12.34 g" (para dinâmico)
      String status = pesoEstavel ? "S" : "D";
      enviarDadosInkmaker(status, pesoAtual);
    }
    // Comando T / TI - Realizar Tara
    else if (inputString.equalsIgnoreCase("T") || inputString.equalsIgnoreCase("TI")) {
      scale.tare();
      taraOffset = scale.get_offset();
      salvarConfiguracoes();
      enviarDadosInkmaker("S", 0.0);
    }
    // Comando Z - Zerar
    else if (inputString.equalsIgnoreCase("Z")) {
      scale.tare(); // Na prática, zera a escala
      taraOffset = scale.get_offset();
      salvarConfiguracoes();
      Serial.print(F("ZH        0.0 g\r\n"));
    }
    // Comando especial de calibração via serial (Ex: CAL=1000)
    else if (inputString.startsWith("CAL=")) {
      String valorStr = inputString.substring(4);
      float pesoRef = valorStr.toFloat();
      if (pesoRef > 0.0) {
        calibrarBalanca(pesoRef);
      } else {
        Serial.print(F("ERRO: Peso invalido\r\n"));
      }
    }
    // Comando desconhecido
    else {
      Serial.print(F("ES\r\n")); // Comando inválido / erro (padrão SICS)
    }
    
    inputString = "";
    stringComplete = false;
  }
}

// Envia os dados no padrão aceito por programas industriais de mistura de tinta
void enviarDadosInkmaker(String status, float valor) {
  // S S      123.4 g\r\n
  // S D      123.4 g\r\n
  Serial.print(F("S "));
  Serial.print(status);
  Serial.print(F("      "));
  
  if (unidadeAtual == KILOGRAMAS) {
    Serial.print(valor / 1000.0, 4); // 4 casas decimais para kg
    Serial.print(F(" kg\r\n"));
  } else {
    Serial.print(valor, 2); // 2 casas decimais para gramas
    Serial.print(F(" g\r\n"));
  }
}

// --- ATUALIZAÇÃO DO DISPLAY LCD ---
void atualizarLCD() {
  static unsigned long ultimoUpdateLCD = 0;
  if (millis() - ultimoUpdateLCD < 250) return; // Atualização a cada 250ms
  ultimoUpdateLCD = millis();

float valorExibir = pesoAtual;
  String unitStr = "g ";
  if (unidadeAtual == KILOGRAMAS) {
    valorExibir = pesoAtual / 1000.0;
    unitStr = "kg";
  }

  // Formatação do peso para ficar alinhado
  char bufferPeso[12];
  dtostrf(valorExibir, 8, 2, bufferPeso);

  
  // Linha 1: Status Geral
  lcd.setCursor(0, 0);
  lcd.print(F(" MISTURA DE TINTAS"));

  // Linha 2: Peso Atual formatado
  lcd.setCursor(0, 1);
  lcd.print(F(" PESO:"));
  
  
  lcd.print(bufferPeso);
  lcd.print(F(" "));
  lcd.print(unitStr);
  lcd.print(F("   "));

  // Linha 3: Estabilidade & Informações adicionais
  lcd.setCursor(0, 2);
  if (pesoEstavel) {
    lcd.print(F(" [ESTAVEL]"));
  } else {
    lcd.print(F(" [PESANDO...]"));
  }

  // Linha 4: Instrução ou Capacidade
  lcd.setCursor(0, 3);
  lcd.print(F(" Capacidade Max: 5kg"));
}

// --- PERSISTÊNCIA NA EEPROM ---
void carregarConfiguracoes() {
  EEPROM.get(EEPROM_ADDR_CAL_FACTOR, fatorCalibracao);
  EEPROM.get(EEPROM_ADDR_TARA_OFFSET, taraOffset);
  
  // Se o fator for inválido (como após gravação virgem da EEPROM), usa um padrão
  if (isnan(fatorCalibracao) || fatorCalibracao == 0.0) {
    fatorCalibracao = 420.0;
  }
}

void salvarConfiguracoes() {
  EEPROM.put(EEPROM_ADDR_CAL_FACTOR, fatorCalibracao);
  EEPROM.put(EEPROM_ADDR_TARA_OFFSET, taraOffset);
}

// --- FUNÇÃO DE CALIBRAÇÃO ---
// Para calibrar:
// 1. Zere a balança (pressione Tara)
// 2. Coloque um peso padrão de valor conhecido (ex: 1000g)
// 3. Envie o comando pela serial: CAL=1000
// 4. A balança calcula o novo fator, salva e envia uma confirmação.
void calibrarBalanca(float pesoReferencia) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("   CALIBRANDO...    "));
  lcd.setCursor(0, 1);
  lcd.print(F("Peso Ref: "));
  lcd.print(pesoReferencia);
  lcd.print(F("g"));
  
  // Executa uma leitura crua (raw) descontando a tara
  long leituraCrua = scale.get_value(10);
  fatorCalibracao = (float)leituraCrua / pesoReferencia;
  
  if (fatorCalibracao == 0) {
    fatorCalibracao = 1.0;
  }
  
  scale.set_scale(fatorCalibracao);
  salvarConfiguracoes();
  
  Serial.print(F("CALIBRACAO OK! Fator: "));
  Serial.println(fatorCalibracao);
  
  lcd.setCursor(0, 2);
  lcd.print(F("Fator: "));
  lcd.print(fatorCalibracao, 1);
  delay(2000);
  lcd.clear();
}
