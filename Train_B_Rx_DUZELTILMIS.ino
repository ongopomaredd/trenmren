#include <SPI.h>
#include <LoRa.h>

/*
  TRAIN B - LoRa -> bilgisayar ALICI

  Arduino Serial Monitor: 115200 baud
*/

static const int PIN_LORA_SCK  = 5;
static const int PIN_LORA_MISO = 19;
static const int PIN_LORA_MOSI = 27;
static const int PIN_LORA_SS   = 18;
static const int PIN_LORA_RST  = 14;
static const int PIN_LORA_DIO0 = 26;

static const long LORA_FREQUENCY = 915E6;

void setup()
{
  Serial.begin(115200);
  delay(500);

  Serial.println();
  Serial.println("TRAIN B basliyor...");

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
  LoRa.enableCrc();

  Serial.println("LoRa hazir. Paket bekleniyor...");
}

void loop()
{
  int packetSize = LoRa.parsePacket();

  if (packetSize <= 0)
  {
    return;
  }

  while (LoRa.available() > 0)
  {
    Serial.write((char)LoRa.read());
  }

  Serial.print(" | RSSI:");
  Serial.print(LoRa.packetRssi());
  Serial.print(" dBm | SNR:");
  Serial.print(LoRa.packetSnr(), 1);
  Serial.println(" dB");
}
