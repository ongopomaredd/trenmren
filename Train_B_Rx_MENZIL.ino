#include <SPI.h>
#include <LoRa.h>

/*
  TRAIN B - LoRa -> bilgisayar ALICI   (MENZIL ICIN DUZENLENMIS)

  Arduino Serial Monitor: 115200 baud

  ==========================  ONEMLI  ==========================
  Buradaki LoRa ayarlari (frekans, SF, BW, CR, syncword) Train A
  ile TAM OLARAK AYNI olmali. Anten bu kartta da saglam takili olmali.
  ==============================================================
*/

// ---------------- Train A ile AYNI olmali ---------------------------------
static const long LORA_FREQUENCY = 868E6;
static const int  LORA_SF       = 7;
static const long LORA_BW       = 125E3;
static const int  LORA_CR       = 5;
static const int  LORA_SYNCWORD = 0x34;
static const int  LORA_PREAMBLE = 8;
// --------------------------------------------------------------------------

static const int PIN_LORA_SCK  = 5;
static const int PIN_LORA_MISO = 19;
static const int PIN_LORA_MOSI = 27;
static const int PIN_LORA_SS   = 18;
static const int PIN_LORA_RST  = 14;
static const int PIN_LORA_DIO0 = 26;

void setup()
{
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println("TRAIN B basliyor...");

  SPI.begin(PIN_LORA_SCK, PIN_LORA_MISO, PIN_LORA_MOSI, PIN_LORA_SS);
  LoRa.setPins(PIN_LORA_SS, PIN_LORA_RST, PIN_LORA_DIO0);

  if (!LoRa.begin(LORA_FREQUENCY))
  {
    Serial.println("HATA: LoRa baslatilamadi. (Frekans / kart / anten kontrol et)");
    while (true)
    {
      delay(1000);
    }
  }

  LoRa.setSyncWord(LORA_SYNCWORD);
  LoRa.setSpreadingFactor(LORA_SF);
  LoRa.setSignalBandwidth(LORA_BW);
  LoRa.setCodingRate4(LORA_CR);
  LoRa.setPreambleLength(LORA_PREAMBLE);
  LoRa.enableCrc();

  Serial.print("LoRa hazir | ");
  Serial.print(LORA_FREQUENCY / 1E6); Serial.print(" MHz, SF");
  Serial.print(LORA_SF); Serial.println(". Paket bekleniyor...");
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

  // Menzil olcumu icin en onemli iki deger: RSSI ve SNR.
  // 1 metrede saglikli kurulum yaklasik RSSI -30..-50 dBm verir.
  Serial.print(" | RSSI:");
  Serial.print(LoRa.packetRssi());
  Serial.print(" dBm | SNR:");
  Serial.print(LoRa.packetSnr(), 1);
  Serial.println(" dB");
}
