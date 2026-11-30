// RocketWolf Static Test - RECEPTOR LoRa (RA-01 / SX1278, 433 MHz)
// Recebe o pacote CSV enviado pelo transmissor e imprime no monitor serial
// no mesmo formato do monitor serial do transmissor (mais RSSI e SNR).
// Tudo o que aparece no monitor serial tambem e gravado no cartao SD.
//
// CSV recebido: ms,s,load_cell,ax,ay,az,gx,gy,gz,temp,press

#include <SPI.h>
#include <SD.h>
#include <LoRa.h>

// SPI compartilhado entre LoRa e SD (mesmos pinos do transmissor)
// Se o seu fio de SCK estiver em outro pino, e so mudar aqui.
const int SPI_SCK = 18;
const int SPI_MISO = 19;
const int SPI_MOSI = 23;

// LoRa RA-01 (SX1278, 433 MHz)
const int LORA_SS = 5;     // NSS/CS do RA-01
const int LORA_RST = 14;   // RESET
const int LORA_DIO0 = 2;   // DIO0
const long LORA_FREQ = 433000000L;  // 433 MHz (tem que ser igual ao transmissor)

// Cartao SD (mesmo barramento SPI do LoRa)
const int SD_CS = 15;
const char *ARQUIVO_LOG = "/receptor.txt";

const int NUM_CAMPOS = 11;

// ---------------------------------------------------------------------------
// MonitorSD: tudo que for impresso aqui sai no monitor serial E e gravado
// no cartao SD. Use monitor.print / monitor.println no lugar de Serial.print.
// O arquivo e aberto em modo "append" (nao apaga o log de execucoes antigas)
// e recebe flush a cada linha, para nao perder dados se a energia cair.
// ---------------------------------------------------------------------------
class MonitorSD : public Print {
 public:
  using Print::write;
  bool sdOk = false;

  bool begin(int csPin, const char *caminho) {
    if (!SD.begin(csPin, SPI)) return false;
    arquivo = SD.open(caminho, FILE_APPEND);
    sdOk = (bool)arquivo;
    return sdOk;
  }

  size_t write(uint8_t c) override {
    Serial.write(c);
    if (sdOk) {
      arquivo.write(c);
      if (c == '\n') arquivo.flush();
    }
    return 1;
  }

  size_t write(const uint8_t *buf, size_t size) override {
    Serial.write(buf, size);
    if (sdOk) {
      arquivo.write(buf, size);
      if (size > 0 && buf[size - 1] == '\n') arquivo.flush();
    }
    return size;
  }

 private:
  File arquivo;
};

MonitorSD monitor;

int separaCampos(char *buf, char *campos[], int maxCampos);
uint8_t leRegistroLoRa(uint8_t reg);
void diagnosticoLoRa();

void setup() {
  Serial.begin(57600);

  // Mantem os dois chip selects desligados (HIGH) antes de iniciar SD e LoRa
  pinMode(SD_CS, OUTPUT);
  digitalWrite(SD_CS, HIGH);
  pinMode(LORA_SS, OUTPUT);
  digitalWrite(LORA_SS, HIGH);

  SPI.begin(SPI_SCK, SPI_MISO, SPI_MOSI);

  Serial.println();
  Serial.println("Receptor LoRa - Starting...");

  // SD primeiro: a partir daqui tudo que sai em monitor.* vai para o cartao
  if (monitor.begin(SD_CS, ARQUIVO_LOG)) {
    monitor.println();
    monitor.println("=== Receptor iniciado (log no SD) ===");
  } else {
    Serial.println("SD initialization failed! Seguindo SEM gravar no cartao.");
  }

  monitor.println("Initializing LoRa...");
  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
  LoRa.setSPIFrequency(1000000);  // 1 MHz: mais tolerante a fios longos/protoboard

  while (!LoRa.begin(LORA_FREQ)) {
    monitor.println("LoRa initialization failed! Verifique a ligacao do RA-01.");
    diagnosticoLoRa();
    delay(3000);  // tenta de novo a cada 3 s
  }
  monitor.println("LoRa initialization done (433 MHz). Aguardando pacotes...");
}

void loop() {
  int packetSize = LoRa.parsePacket();
  if (packetSize == 0) return;

  // Le o pacote inteiro para um buffer
  char buf[200];
  char raw[200];
  int n = 0;
  while (LoRa.available()) {
    int c = LoRa.read();
    if (n < (int)sizeof(buf) - 1) buf[n++] = (char)c;
  }
  buf[n] = '\0';
  strcpy(raw, buf);  // copia crua, para mostrar se o formato vier errado

  int rssi = LoRa.packetRssi();
  float snr = LoRa.packetSnr();

  // Separa o CSV nos 11 campos
  char *campos[NUM_CAMPOS];
  int total = separaCampos(buf, campos, NUM_CAMPOS);

  if (total != NUM_CAMPOS) {
    monitor.print("Pacote fora do formato esperado (");
    monitor.print(total);
    monitor.print(" campos): ");
    monitor.print(raw);
    monitor.print(" | RSSI: ");
    monitor.print(rssi);
    monitor.println(" dBm");
    return;
  }

  // Mesmo formato do monitor serial do transmissor
  monitor.print("Tempo: ");
  monitor.print(campos[0]);
  monitor.print(" ms (");
  monitor.print(campos[1]);
  monitor.print(" s) | Load_cell: ");
  monitor.print(campos[2]);
  monitor.print(" | Accel XYZ: ");
  monitor.print(campos[3]); monitor.print(", ");
  monitor.print(campos[4]); monitor.print(", ");
  monitor.print(campos[5]);
  monitor.print(" | Gyro XYZ: ");
  monitor.print(campos[6]); monitor.print(", ");
  monitor.print(campos[7]); monitor.print(", ");
  monitor.print(campos[8]);
  monitor.print(" | Temp: ");
  monitor.print(campos[9]);
  monitor.print(" *C | Press: ");
  monitor.print(campos[10]);
  monitor.print(" hPa");
  monitor.print(" | RSSI: ");
  monitor.print(rssi);
  monitor.print(" dBm | SNR: ");
  monitor.println(snr);
}

// Troca cada virgula por '\0' e guarda o inicio de cada campo em campos[].
// Retorna o total de campos encontrados (pode ser maior que maxCampos).
int separaCampos(char *buf, char *campos[], int maxCampos) {
  int total = 1;
  if (maxCampos > 0) campos[0] = buf;
  for (char *p = buf; *p; p++) {
    if (*p == ',') {
      *p = '\0';
      if (total < maxCampos) campos[total] = p + 1;
      total++;
    }
  }
  return total;
}

// Le um registrador do SX1278 direto pelo SPI (sem a biblioteca LoRa).
uint8_t leRegistroLoRa(uint8_t reg) {
  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
  digitalWrite(LORA_SS, LOW);
  SPI.transfer(reg & 0x7F);  // bit 7 = 0 -> leitura
  uint8_t valor = SPI.transfer(0x00);
  digitalWrite(LORA_SS, HIGH);
  SPI.endTransaction();
  return valor;
}

// Chamado quando o LoRa.begin() falha. O RegVersion (0x42) de um SX1278
// responde 0x12. O resultado mostra se o problema e comunicacao SPI ou outro.
void diagnosticoLoRa() {
  // reset manual do modulo
  pinMode(LORA_RST, OUTPUT);
  digitalWrite(LORA_RST, LOW);
  delay(10);
  digitalWrite(LORA_RST, HIGH);
  delay(10);

  uint8_t versao = leRegistroLoRa(0x42);
  monitor.print("[Diagnostico] RegVersion lido: 0x");
  monitor.println(versao, HEX);

  if (versao == 0x12) {
    monitor.println("[Diagnostico] SPI OK (0x12 = SX1278). Tente reiniciar o ESP32.");
  } else if (versao == 0x00 || versao == 0xFF) {
    monitor.println("[Diagnostico] Sem resposta do modulo. Confira SCK, MISO, MOSI, NSS,");
    monitor.println("[Diagnostico] RESET, alimentacao 3,3 V (nunca 5 V) e GND.");
  } else {
    monitor.println("[Diagnostico] Leitura estranha: ruido ou fio solto no SPI,");
    monitor.println("[Diagnostico] ou o modulo nao e um SX1278.");
  }
}