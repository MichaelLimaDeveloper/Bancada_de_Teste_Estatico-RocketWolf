// Leitura de termopar tipo K com módulo MAX6675 no Arduino Nano
// Ligações:
//   MAX6675 nº 1 SCK -> D4, CS -> D5, SO -> D6
//   MAX6675 nº 2 SCK -> D9, CS -> D8, SO -> D7
//   MAX6675 VCC -> 5V, GND -> GND (os dois módulos)
//   Cartão SD MISO -> D12, MOSI -> D11, CS -> D3, CLK -> D13
//   LED (gravando) -> D2
// Não precisa de biblioteca externa.

#include <SPI.h>
#include <SD.h>

const uint8_t PINO_SCK = 4;
const uint8_t PINO_CS  = 5;
const uint8_t PINO_SO  = 6;

const uint8_t PINO_SCK2 = 9;
const uint8_t PINO_CS2  = 8;
const uint8_t PINO_SO2  = 7;

const uint8_t PINO_SD_CS = 3;
const uint8_t PINO_LED   = 2;

File arquivo1; // só a temperatura 1
File arquivo2; // só a temperatura 2

// O MAX6675 leva ~220 ms para cada conversão, então não leia mais rápido que isso
const unsigned long INTERVALO_LEITURA = 250; // ms (~4 leituras por segundo, o máximo do MAX6675)

unsigned long ultimaLeitura = 0;

uint8_t lerByte(uint8_t pinoSck, uint8_t pinoSo) {
  uint8_t valor = 0;
  for (int8_t i = 7; i >= 0; i--) {
    digitalWrite(pinoSck, LOW);
    delayMicroseconds(10);
    if (digitalRead(pinoSo)) {
      valor |= (1 << i);
    }
    digitalWrite(pinoSck, HIGH);
    delayMicroseconds(10);
  }
  return valor;
}

float lerTemperaturaC(uint8_t pinoCs, uint8_t pinoSck, uint8_t pinoSo) {
  uint16_t v;

  digitalWrite(pinoCs, LOW);
  delayMicroseconds(10);
  v = lerByte(pinoSck, pinoSo);
  v <<= 8;
  v |= lerByte(pinoSck, pinoSo);
  digitalWrite(pinoCs, HIGH);

  // Bit 2 em 1 = termopar desconectado
  if (v & 0x4) {
    return NAN;
  }

  v >>= 3;             // descarta os 3 bits menos significativos
  return v * 0.25;     // resolução de 0,25 °C
}

// Imprime o tempo desde que o Arduino ligou, em milissegundos e em segundos
size_t imprimirTempo(Print &saida, unsigned long ms) {
  size_t escrito = saida.print(F("["));
  escrito += saida.print(ms);
  escrito += saida.print(F(" ms | "));
  escrito += saida.print(ms / 1000);
  escrito += saida.print(F(" s] "));
  return escrito;
}

// Grava no arquivo informado a mesma linha que é mostrada no monitor serial.
// Retorna true se a gravação funcionou.
bool gravarNoSD(File &arq, unsigned long ms, uint8_t numero, float temperatura) {
  size_t escrito = imprimirTempo(arq, ms);

  if (isnan(temperatura)) {
    escrito += arq.print(F("Erro: termopar "));
    escrito += arq.print(numero);
    escrito += arq.println(F(" desconectado"));
  } else {
    escrito += arq.print(F("Temperatura "));
    escrito += arq.print(numero);
    escrito += arq.print(F(": "));
    escrito += arq.print(temperatura, 2);
    escrito += arq.println(F(" C"));
  }

  arq.flush(); // garante que o dado foi gravado no cartão

  return escrito > 0;
}

void setup() {
  // O LED começa apagado e só acende quando há gravação de dados
  pinMode(PINO_LED, OUTPUT);
  digitalWrite(PINO_LED, LOW);

  Serial.begin(9600);

  pinMode(PINO_SCK, OUTPUT);
  pinMode(PINO_CS, OUTPUT);
  pinMode(PINO_SO, INPUT);

  pinMode(PINO_SCK2, OUTPUT);
  pinMode(PINO_CS2, OUTPUT);
  pinMode(PINO_SO2, INPUT);

  digitalWrite(PINO_CS, HIGH);
  digitalWrite(PINO_SCK, LOW);

  digitalWrite(PINO_CS2, HIGH);
  digitalWrite(PINO_SCK2, LOW);

  delay(500); // tempo para o MAX6675 estabilizar
  Serial.println(F("MAX6675 iniciado"));

  // Cartão SD: sem cartão, o programa para aqui e o LED não acende
  if (!SD.begin(PINO_SD_CS)) {
    Serial.println(F("Erro: cartao SD nao encontrado. Programa parado."));
    pinMode(PINO_LED, OUTPUT);
    while (true) {
      digitalWrite(PINO_LED, LOW); // LED apagado enquanto o programa está parado
    }
  }

  arquivo1 = SD.open("temp1.txt", FILE_WRITE);
  if (!arquivo1) {
    Serial.println(F("Erro: nao foi possivel abrir temp1.txt. Programa parado."));
    pinMode(PINO_LED, OUTPUT);
    while (true) {
      digitalWrite(PINO_LED, LOW); // LED apagado enquanto o programa está parado
    }
  }

  arquivo2 = SD.open("temp2.txt", FILE_WRITE);
  if (!arquivo2) {
    Serial.println(F("Erro: nao foi possivel abrir temp2.txt. Programa parado."));
    pinMode(PINO_LED, OUTPUT);
    while (true) {
      digitalWrite(PINO_LED, LOW); // LED apagado enquanto o programa está parado
    }
  }

  Serial.println(F("Cartao SD pronto. Gravando em temp1.txt e temp2.txt"));
}

void loop() {
  if (millis() - ultimaLeitura >= INTERVALO_LEITURA) {
    ultimaLeitura = millis();

    float temperatura = lerTemperaturaC(PINO_CS, PINO_SCK, PINO_SO);
    float temperatura2 = lerTemperaturaC(PINO_CS2, PINO_SCK2, PINO_SO2);

    imprimirTempo(Serial, ultimaLeitura);
    if (isnan(temperatura)) {
      Serial.println(F("Erro: termopar 1 desconectado"));
    } else {
      Serial.print(F("Temperatura 1: "));
      Serial.print(temperatura, 2);
      Serial.println(F(" C"));
    }

    bool gravou1 = gravarNoSD(arquivo1, ultimaLeitura, 1, temperatura);

    imprimirTempo(Serial, ultimaLeitura);
    if (isnan(temperatura2)) {
      Serial.println(F("Erro: termopar 2 desconectado"));
    } else {
      Serial.print(F("Temperatura 2: "));
      Serial.print(temperatura2, 2);
      Serial.println(F(" C"));
    }

    bool gravou2 = gravarNoSD(arquivo2, ultimaLeitura, 2, temperatura2);

    // O LED só acende quando os dados foram gravados; se a gravação falhar, apaga
    digitalWrite(PINO_LED, (gravou1 && gravou2) ? HIGH : LOW);
  }
}
