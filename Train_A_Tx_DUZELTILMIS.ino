#include <SPI.h>
#include <LoRa.h>

/*
  TRAIN A - STM32 UART -> LoRa VERICI

  Baglanti:
  STM32 PA2 / D1 / USART2_TX -> LILYGO IO4
  STM32 GND                  -> LILYGO GND

  STM32 UART: 38400 baud, 8N1
  USB Serial Monitor: 115200 baud
*/

// Degisken adlari kart paketindeki LORA_SCK vb. makrolarla cakismasin diye
// PIN_ ile baslatildi.
static const int PIN_LORA_SCK  = 5;
static const int PIN_LORA_MISO = 19;
static const int PIN_LORA_MOSI = 27;
static const int PIN_LORA_SS   = 18;
static const int PIN_LORA_RST  = 14;
static const int PIN_LORA_DIO0 = 26;

static const int STM32_RX_PIN = 4;
static const uint32_t STM32_BAUD = 38400;
static const long LORA_FREQUENCY = 915E6;

HardwareSerial STM32Serial(2);

static const size_t BUFFER_SIZE = 220;
char lineBuffer[BUFFER_SIZE + 1];
size_t lineLength = 0;
uint32_t packetCounter = 0;

void sendLine()
{
  if (lineLength == 0)
  {
    return;
  }

  lineBuffer[lineLength] = '\0';

  LoRa.beginPacket();
  LoRa.print(packetCounter);
  LoRa.print("|");
  LoRa.write((const uint8_t *)lineBuffer, lineLength);

  int result = LoRa.endPacket();

  if (result == 1)
  {
    Serial.print("GONDERILDI #");
    Serial.print(packetCounter);
    Serial.print(": ");
    Serial.println(lineBuffer);
    packetCounter++;
  }
  else
  {
    Serial.println("HATA: LoRa paketi gonderilemedi.");
  }

  lineLength = 0;
}

void setup()
{
  Serial.begin(115200);
  delay(500);

  Serial.println();
  Serial.println("TRAIN A basliyor...");

  pinMode(STM32_RX_PIN, INPUT_PULLUP);

  STM32Serial.setRxBufferSize(2048);
  STM32Serial.begin(
    STM32_BAUD,
    SERIAL_8N1,
    STM32_RX_PIN,
    -1
  );

  SPI.begin(
    PIN_LORA_SCK,
    PIN_LORA_MISO,
    PIN_LORA_MOSI,
    PIN_LORA_SS
  );

  LoRa.setPins(
    PIN_LORA_SS,
    PIN_LORA_RST,
    PIN_LORA_DIO0
  );

  if (!LoRa.begin(LORA_FREQUENCY))
  {
    Serial.println("HATA: LoRa baslatilamadi.");
    while (true)
    {
      delay(1000);
    }
  }

  LoRa.setSyncWord(0x34);
  LoRa.setSpreadingFactor(7);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);
  LoRa.setTxPower(20);
  LoRa.enableCrc();

  Serial.println("LoRa hazir.");
  Serial.println("STM32 PA2 verisi IO4 pininden bekleniyor...");
}

void loop()
{
  while (STM32Serial.available() > 0)
  {
    char c = (char)STM32Serial.read();

    if (c == '\r')
    {
      continue;
    }

    if (c == '\n')
    {
      sendLine();
      continue;
    }

    if (lineLength < BUFFER_SIZE)
    {
      lineBuffer[lineLength++] = c;
    }
    else
    {
      sendLine();
      lineBuffer[lineLength++] = c;
    }
  }
}
