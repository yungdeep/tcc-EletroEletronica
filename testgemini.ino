#include <Wire.h>
#include <math.h>
#include <string.h>

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

#include "MAX30105.h"
#include "heartRate.h"
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// =====================================
// BLUETOOTH BLE - AMPARO FAMILIA
// =====================================

#define BLE_NOME "AmparoESP32"

#define BLE_SERVICE_UUID \
  "7a230001-5475-4d5a-9d3f-9a6f6c2b0001"

#define BLE_DATA_UUID \
  "7a230002-5475-4d5a-9d3f-9a6f6c2b0001"

BLEServer *bleServidor = nullptr;
BLECharacteristic *bleCaracteristica = nullptr;

bool bleConectado = false;

unsigned long tempoUltimoBLE = 0;
unsigned long tempoConexaoBLE = 0;
const unsigned long INTERVALO_BLE = 20000;
bool impactoPendenteBLE = false;

// =====================================
// BUZZER
// =====================================

#define PINO_BUZZER 23

// =====================================
// DISPLAY OLED
// =====================================

#define LARGURA_TELA 128
#define ALTURA_TELA 64

Adafruit_SSD1306 display(
  LARGURA_TELA,
  ALTURA_TELA,
  &Wire,
  -1
);

bool oledOK = false;

// =====================================
// SENSOR MAX30102
// =====================================

MAX30105 maxSensor;
bool sensorCardiacoOK = false;
const long LIMIAR_IR_DEDO = 50000;

const byte TAMANHO_MEDIA = 4;

float taxas[TAMANHO_MEDIA] = {0};

byte indiceTaxa = 0;
byte numeroTaxas = 0;

unsigned long ultimoBatimento = 0;

float bpmInstantaneo = 0;
int bpmMedio = 0;

// =====================================
// SENSOR MPU6050
// =====================================

#define MPU_ADDR 0x68

const float LIMITE_IMPACTO = 2.5;

float aceleracaoG = 1.0;
bool aceleracaoValida = false;

bool quedaDetectada = false;

unsigned long tempoUltimaQueda = 0;

// =====================================
// TEMPORIZADORES
// =====================================

unsigned long tempoUltimoOLED = 0;
unsigned long tempoUltimoBuzzer = 0;
unsigned long tempoUltimoDebug = 0;
unsigned long proximaAnimacaoGoku = 0;
unsigned long fimAnimacaoGoku = 0;
unsigned long inicioAnimacaoGoku = 0;

byte animacaoGoku = 0;
bool dedoNoFrameAnterior = false;

// Sprites simetricos do coracao, em tres tamanhos para a animacao de magia.
const uint8_t CORACAO_PEQUENO[] PROGMEM = {
  0x66, 0xFF, 0xFF, 0x7E, 0x3C, 0x18
};

const uint8_t CORACAO_MEDIO[] PROGMEM = {
  0x30, 0xC0, 0x79, 0xE0, 0xFF, 0xF0,
  0xFF, 0xF0, 0x7F, 0xE0, 0x3F, 0xC0,
  0x1F, 0x80, 0x0F, 0x00, 0x06, 0x00
};

const uint8_t CORACAO_GRANDE[] PROGMEM = {
  0x0C, 0x30, 0x1E, 0x78, 0x3F, 0xFC, 0x3F, 0xFC,
  0x1F, 0xF8, 0x0F, 0xF0, 0x07, 0xE0, 0x03, 0xC0,
  0x01, 0x80, 0x01, 0x00
};

const unsigned long INTERVALO_OLED = 150;
const unsigned long INTERVALO_BUZZER = 300;
const unsigned long INTERVALO_DEBUG = 250;

// =====================================
// CONEXAO BLUETOOTH
// =====================================

class CallbacksServidorBLE : public BLEServerCallbacks {

  void onConnect(BLEServer *servidor) override {
    bleConectado = true;
    tempoConexaoBLE = millis();
    tempoUltimoBLE = millis() - (INTERVALO_BLE - 1000);
    Serial.println("Site conectado por BLE!");
  }

  void onDisconnect(BLEServer *servidor) override {
    bleConectado = false;

    Serial.println("Bluetooth desconectado.");

    BLEDevice::startAdvertising();
  }
};

void iniciarBLE() {

  BLEDevice::init(BLE_NOME);

  // Permite negociar pacotes BLE maiores
  BLEDevice::setMTU(185);

  bleServidor = BLEDevice::createServer();

  bleServidor->setCallbacks(
    new CallbacksServidorBLE()
  );

  BLEService *servico =
    bleServidor->createService(BLE_SERVICE_UUID);

  bleCaracteristica =
    servico->createCharacteristic(
      BLE_DATA_UUID,
      BLECharacteristic::PROPERTY_READ |
      BLECharacteristic::PROPERTY_NOTIFY
    );

  bleCaracteristica->addDescriptor(
    new BLE2902()
  );

  bleCaracteristica->setValue("{}");

  servico->start();

  BLEAdvertising *anuncio =
    BLEDevice::getAdvertising();

  anuncio->addServiceUUID(BLE_SERVICE_UUID);
  anuncio->setScanResponse(true);

  BLEDevice::startAdvertising();

  Serial.println("-------------------------");
  Serial.println("Bluetooth BLE iniciado!");
  Serial.println("Nome: AmparoESP32");
  Serial.println("-------------------------");
}

// =====================================
// CONFIGURAR MPU6050
// =====================================

void configurarMPU6050() {

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0x00);
  Wire.endTransmission(true);

  // Faixa do acelerometro: +/- 8g
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x1C);
  Wire.write(0x10);
  Wire.endTransmission(true);
}

// =====================================
// LER ACELERACAO
// =====================================

bool lerAceleracao(float &magnitudeG) {

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);

  if (Wire.endTransmission(false) != 0) {
    return false;
  }

  Wire.requestFrom((uint8_t)MPU_ADDR, (size_t)6, true);

  if (Wire.available() < 6) {
    return false;
  }

  int16_t rawX =
    (int16_t)(((uint16_t)Wire.read() << 8) | Wire.read());

  int16_t rawY =
    (int16_t)(((uint16_t)Wire.read() << 8) | Wire.read());

  int16_t rawZ =
    (int16_t)(((uint16_t)Wire.read() << 8) | Wire.read());

  float ax = rawX / 4096.0;
  float ay = rawY / 4096.0;
  float az = rawZ / 4096.0;

  magnitudeG = sqrt(
    ax * ax +
    ay * ay +
    az * az
  );

  return true;
}

// =====================================
// ENVIAR INFORMACOES AO SITE
// =====================================

void enviarDadosBLE(
  bool dedoDetectado,
  const char *status
) {

  if (!bleConectado ||
      bleCaracteristica == nullptr) {
    return;
  }

  // Aguarda o navegador ativar as notificações após conectar ao serviço.
  if (millis() - tempoConexaoBLE < 1000) {
    return;
  }

  const bool envioProgramado =
    millis() - tempoUltimoBLE >= INTERVALO_BLE;

  if (!envioProgramado && !impactoPendenteBLE) {
    return;
  }

  tempoUltimoBLE = millis();

  char pacote[200];
  const bool impactoParaEnviar = quedaDetectada || impactoPendenteBLE;

  // "impact" e "fall" indicam o mesmo impacto recente para compatibilidade.
  snprintf(
    pacote,
    sizeof(pacote),
    "{\"bpm\":%d,\"accel_g\":%.2f,\"accel\":%.2f,"
    "\"accel_valid\":%s,\"impact\":%s,\"fall\":%s,"
    "\"finger\":%s,\"status\":\"%s\"}",
    dedoDetectado ? bpmMedio : 0,
    aceleracaoG,
    aceleracaoG,
    aceleracaoValida ? "true" : "false",
    impactoParaEnviar ? "true" : "false",
    impactoParaEnviar ? "true" : "false",
    dedoDetectado ? "true" : "false",
    status
  );

  bleCaracteristica->setValue(
    (uint8_t *)pacote,
    strlen(pacote)
  );

  bleCaracteristica->notify();
  impactoPendenteBLE = false;

  Serial.print("Enviado ao site: ");
  Serial.println(pacote);
}

// =====================================
// INICIALIZACAO
// =====================================

void setup() {

  Serial.begin(115200);
  randomSeed(micros());
  proximaAnimacaoGoku = millis() + random(250, 900);

  Wire.begin();

  pinMode(PINO_BUZZER, OUTPUT);
  tone(PINO_BUZZER, 1500);
  delay(100);
  noTone(PINO_BUZZER);

  // Iniciar Bluetooth
  iniciarBLE();

  // Iniciar acelerometro
  configurarMPU6050();

  // Iniciar MAX30102
  sensorCardiacoOK =
    maxSensor.begin(Wire, I2C_SPEED_FAST);

  if (sensorCardiacoOK) {

    // Media de 4 amostras reduz ruido sem aumentar muito a latencia.
    // O primeiro BPM aparece quando o algoritmo encontra dois picos.
    maxSensor.setup(0x3F, 4, 2, 400, 411, 4096);

    maxSensor.setPulseAmplitudeRed(0x1F);
    maxSensor.setPulseAmplitudeIR(0x3F);
    maxSensor.setPulseAmplitudeGreen(0);

    Serial.println("MAX30102 encontrado!");

  } else {

    Serial.println("ERRO: MAX30102 nao encontrado!");
  }

  // Iniciar OLED
  oledOK = display.begin(
    SSD1306_SWITCHCAPVCC,
    0x3C
  );

  if (oledOK) {
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);

    // Animacao curta de inicializacao: marca, texto e barra progressiva.
    for (byte etapa = 0; etapa <= 5; etapa++) {
      display.clearDisplay();
      display.drawLine(8, 7, 20, 7, SSD1306_WHITE);
      display.drawLine(8, 7, 8, 15, SSD1306_WHITE);
      display.drawLine(108, 7, 120, 7, SSD1306_WHITE);
      display.drawLine(120, 7, 120, 15, SSD1306_WHITE);
      display.setCursor(43, 16);
      display.print("AMPARO");
      display.setCursor(37, 31);
      display.print("INICIANDO");
      display.drawRect(16, 45, 96, 9, SSD1306_WHITE);
      display.fillRect(18, 47, etapa * 18, 5, SSD1306_WHITE);
      display.display();
      delay(90);
    }

    display.clearDisplay();
    display.drawRect(16, 45, 96, 9, SSD1306_WHITE);
    display.fillRect(18, 47, 90, 5, SSD1306_WHITE);
    display.setCursor(43, 23);
    display.print("AMPARO");
    display.setCursor(46, 33);
    display.print("PRONTO");
    display.display();
    delay(180);
  }

  Serial.println("Sistema iniciado.");
}

// =====================================
// LOOP PRINCIPAL
// =====================================

void loop() {

  // 1. LEITURA DO MAX30102

  long irValue = 0;

  if (sensorCardiacoOK) {
    irValue = maxSensor.getIR();
  }

  bool dedoDetectado =
    sensorCardiacoOK && irValue >= LIMIAR_IR_DEDO;

  if (dedoDetectado) {

    if (checkForBeat(irValue)) {

      unsigned long agora = millis();

      if (ultimoBatimento > 0) {

        unsigned long delta =
          agora - ultimoBatimento;

        if (delta > 0) {

          bpmInstantaneo =
            60000.0 / delta;

          if (bpmInstantaneo > 30 &&
              bpmInstantaneo < 220) {

            taxas[indiceTaxa] =
              bpmInstantaneo;

            indiceTaxa =
              (indiceTaxa + 1) % TAMANHO_MEDIA;

            if (numeroTaxas < TAMANHO_MEDIA) {
              numeroTaxas++;
            }

            float soma = 0;

            for (byte i = 0; i < numeroTaxas; i++) {
              soma += taxas[i];
            }

            if (numeroTaxas > 0) {
              bpmMedio = round(
                soma / numeroTaxas
              );
            }
          }
        }
      }

      ultimoBatimento = agora;
    }

  } else {

    bpmMedio = 0;
    numeroTaxas = 0;
    indiceTaxa = 0;
    ultimoBatimento = 0;

    for (byte i = 0; i < TAMANHO_MEDIA; i++) {
      taxas[i] = 0;
    }
  }

  // 2. LEITURA DO MPU6050

  aceleracaoValida = lerAceleracao(aceleracaoG);

  if (aceleracaoValida && aceleracaoG > LIMITE_IMPACTO) {
    if (!quedaDetectada) {
      impactoPendenteBLE = true;
    }
    quedaDetectada = true;
    tempoUltimaQueda = millis();
  }

  if (quedaDetectada &&
      millis() - tempoUltimaQueda > 3000) {

    quedaDetectada = false;
  }

  // 3. DEFINIR STATUS

  const char *status = "NORMAL";

  if (!dedoDetectado) {

    status = "COLOQUE O DEDO";

  } else if (quedaDetectada) {

    status = "ALERTA IMPACTO"; // Alerta de impacto, nao confirma uma queda.

  } else if (bpmMedio > 120) {

    status = "BPM ELEVADO";

  } else if (bpmMedio > 0 &&
             bpmMedio < 50) {

    status = "BPM BAIXO";

  } else if (bpmMedio == 0) {

    status = "AGUARDANDO BATIMENTO";
  }

  // Preserva a cadencia original de atualizacao do buzzer (aprox. 300 ms).
  if (millis() - tempoUltimoBuzzer >= INTERVALO_BUZZER) {

    tempoUltimoBuzzer = millis();

    if (!dedoDetectado) {
      noTone(PINO_BUZZER);
    } else if (quedaDetectada) {
      tone(PINO_BUZZER, 2000);
    } else if (bpmMedio > 120) {
      tone(PINO_BUZZER, 1000);
    } else if (bpmMedio > 0 &&
               bpmMedio < 50) {
      tone(PINO_BUZZER, 800);
    } else {
      noTone(PINO_BUZZER);
    }
  }

  // 4. ATUALIZAR DISPLAY

   if (oledOK &&
      millis() - tempoUltimoOLED >= INTERVALO_OLED) {

    tempoUltimoOLED = millis();

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);

    // TESTE 8: Gorpo flutua e faz surgir um coracao magico na espera.
    display.setCursor(7, 4);
    display.print("AMPARO");
    display.setCursor(96, 4);
    display.print("BLE");
    if (bleConectado) {
      display.fillCircle(120, 7, 2, SSD1306_WHITE);
    } else {
      display.drawCircle(120, 7, 2, SSD1306_WHITE);
    }
    display.drawLine(7, 13, 53, 13, SSD1306_WHITE);
    display.drawLine(75, 13, 121, 13, SSD1306_WHITE);
    display.drawLine(61, 11, 64, 13, SSD1306_WHITE);
    display.drawLine(64, 13, 67, 11, SSD1306_WHITE);

    // Numero em painel invertido para destacar a leitura principal.
    display.setCursor(6, 28);
    display.print(dedoDetectado ? "BPM" : "GOR");
    display.drawLine(27, 18, 27, 45, SSD1306_WHITE);
    display.fillRoundRect(34, 17, 79, 30, 3, SSD1306_WHITE);

    if (!dedoDetectado) {
      // TESTE 8: Gorpo flutua; ergue a mao e materializa um coracao magico.
      const unsigned long agoraGorpo = millis();
      if (dedoNoFrameAnterior) {
        animacaoGorpo = 0;
        proximaAnimacaoGorpo = agoraGorpo + random(400, 900);
      }
      dedoNoFrameAnterior = false;

      // Estado 1 levanta a mao; estado 2 faz o coracao aparecer e sumir.
      if (animacaoGorpo == 0 && agoraGorpo >= proximaAnimacaoGorpo) {
        animacaoGorpo = 1;
        inicioAnimacaoGorpo = agoraGorpo;
        fimAnimacaoGorpo = agoraGorpo + 450;
      } else if (animacaoGorpo == 1 && agoraGorpo >= fimAnimacaoGorpo) {
        animacaoGorpo = 2;
        inicioAnimacaoGorpo = agoraGorpo;
        fimAnimacaoGorpo = agoraGorpo + 1350;
      } else if (animacaoGorpo == 2 && agoraGorpo >= fimAnimacaoGorpo) {
        animacaoGorpo = 0;
        proximaAnimacaoGorpo = agoraGorpo + random(1700, 3000);
      }

      const int flutuar = (agoraGorpo % 1200UL < 300UL) ? 0 :
                          (agoraGorpo % 1200UL < 600UL) ? 1 :
                          (agoraGorpo % 1200UL < 900UL) ? 2 : 1;
      const bool piscar = (agoraGorpo % 3600UL < 150UL);
      int maoY = 38 - flutuar;

      if (animacaoGorpo == 1) {
        const unsigned long passou = agoraGorpo - inicioAnimacaoGorpo;
        maoY -= (passou >= 450UL) ? 11 : (int)(passou / 40UL);
      } else if (animacaoGorpo == 2) {
        maoY = 27 - flutuar;
      }

      display.setTextColor(SSD1306_BLACK);

      // Chapeu pontudo, capuz e olhos claros no painel invertido.
      display.fillTriangle(61, 23 - flutuar, 85, 23 - flutuar,
                           74, 15 - flutuar, SSD1306_BLACK);
      display.fillRect(59, 22 - flutuar, 28, 2, SSD1306_BLACK);
      display.fillRoundRect(66, 23 - flutuar, 17, 10, 3, SSD1306_BLACK);
      if (piscar) {
        display.drawLine(69, 27 - flutuar, 72, 27 - flutuar, SSD1306_WHITE);
        display.drawLine(77, 27 - flutuar, 80, 27 - flutuar, SSD1306_WHITE);
      } else {
        display.fillCircle(71, 27 - flutuar, 1, SSD1306_WHITE);
        display.fillCircle(78, 27 - flutuar, 1, SSD1306_WHITE);
      }

      // Tunica flutuante e bracos; a mao direita sobe antes da magia.
      display.fillTriangle(67, 32 - flutuar, 80, 32 - flutuar,
                           86, 44 - flutuar, SSD1306_BLACK);
      display.fillTriangle(67, 32 - flutuar, 86, 44 - flutuar,
                           62, 44 - flutuar, SSD1306_BLACK);
      display.drawLine(68, 34 - flutuar, 63, 38 - flutuar, SSD1306_BLACK);
      display.fillCircle(62, 39 - flutuar, 2, SSD1306_BLACK);
      display.drawLine(79, 34 - flutuar, 85, maoY + 2, SSD1306_BLACK);
      display.drawLine(81, 36 - flutuar, 87, maoY + 3, SSD1306_BLACK);
      display.fillCircle(87, maoY + 2, 2, SSD1306_BLACK);
      display.drawLine(69, 35 - flutuar, 74, 38 - flutuar, SSD1306_WHITE);
      display.drawLine(74, 38 - flutuar, 80, 35 - flutuar, SSD1306_WHITE);

      if (animacaoGorpo == 2) {
        const unsigned long passou = agoraGorpo - inicioAnimacaoGorpo;
        const unsigned long restante = fimAnimacaoGorpo - agoraGorpo;
        int raioCoracao = 1 + (int)(passou / 180UL);
        if (raioCoracao > 3) raioCoracao = 3;
        if (restante < 300UL && raioCoracao > 1) raioCoracao--;

        // O coracao cresce ao lado da mao, com pequenos brilhos magicos.
        display.fillCircle(96, 25, raioCoracao, SSD1306_BLACK);
        display.fillCircle(101, 25, raioCoracao, SSD1306_BLACK);
        display.fillTriangle(92, 27, 105, 27, 98, 36, SSD1306_BLACK);
        display.drawPixel(98, 27, SSD1306_WHITE);
        if ((agoraGorpo / 140UL) % 2UL == 0) {
          display.drawPixel(91, 21, SSD1306_BLACK);
          display.drawLine(108, 21, 110, 19, SSD1306_BLACK);
          display.drawPixel(105, 37, SSD1306_BLACK);
        } else {
          display.drawLine(91, 19, 91, 22, SSD1306_BLACK);
          display.drawLine(89, 21, 93, 21, SSD1306_BLACK);
          display.drawLine(108, 34, 110, 34, SSD1306_BLACK);
        }
      }

    } else {
      dedoNoFrameAnterior = true;
      animacaoGorpo = 0;
      display.setTextColor(SSD1306_BLACK, SSD1306_WHITE);
      display.setTextSize(3);
      if (bpmMedio > 0) {
        display.setCursor(bpmMedio >= 100 ? 47 : 56, 20);
        display.print(bpmMedio);
      } else {
        display.setCursor(47, 20);
        display.print("...");
      }
      display.setTextSize(1);
    }
    display.setTextColor(SSD1306_WHITE);

    // Telemetria em duas celulas compactas.
    display.setCursor(7, 49);
    display.print("ACC");
    display.setCursor(29, 49);
    if (aceleracaoValida) {
      display.print(aceleracaoG, 1);
      display.print("g");
    } else {
      display.print("--.-g");
    }
    display.drawLine(65, 49, 65, 54, SSD1306_WHITE);
    display.setCursor(74, 49);
    display.print("DEDO");
    display.setCursor(105, 49);
    display.print(dedoDetectado ? "OK" : "--");

    // Barra inferior do sistema.
    display.drawLine(7, 56, 121, 56, SSD1306_WHITE);
    display.setCursor(8, 57);
    display.print("SYS");
    display.setCursor(34, 57);
    if (!dedoDetectado) {
      display.print("DEDO AUSENTE");
    } else if (quedaDetectada) {
      display.print("IMPACTO");
    } else if (bpmMedio > 120) {
      display.print("BPM ALTO");
    } else if (bpmMedio > 0 && bpmMedio < 50) {
      display.print("BPM BAIXO");
    } else if (bpmMedio == 0) {
      display.print("AGUARDANDO");
    } else {
      display.print("NORMAL");
    }

    display.display();
  }

  // 5. ENVIAR DADOS PELO BLUETOOTH

  enviarDadosBLE(
    dedoDetectado,
    status
  );

  if (millis() - tempoUltimoDebug >= INTERVALO_DEBUG) {
    tempoUltimoDebug = millis();
    Serial.print("dedo=");
    Serial.print(dedoDetectado ? "SIM" : "NAO");
    Serial.print(" BPM=");
    Serial.print(bpmMedio);
    Serial.print(" status=");
    Serial.println(status);
  }

  delay(2);
}
