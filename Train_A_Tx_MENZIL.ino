#include <SPI.h>
#include <LoRa.h>

/*
  TRAIN A - STM32 UART -> LoRa VERICI   (MENZIL ICIN DUZENLENMIS)

  Baglanti:
    STM32 PA2 / USART2_TX -> LILYGO IO4 (RX)
    STM32 GND             -> LILYGO GND

  STM32 UART        : 38400 baud, 8N1
  USB Serial Monitor: 115200 baud

  ==========================  MENZIL ICIN OKU  ==========================
  1) ANTEN: Karta uygun bantta anten TAKILI olmali (ve saglam otursun).
     Antensiz calistirmak menzili bitirir ve guc katini bozabilir.

  2) FREKANS: Asagidaki LORA_FREQUENCY, KARTININ bandi ile AYNI olmali.
     Turkiye'de yasal ve dogru bant 868 MHz'dir. LILYGO'nun bu bolgede
     satilan modelleri cogunlukla 868 surumudur. Kart 868 iken kod 915
     kalirsa anten detune olur ve menzil ~30 m'ye kadar duser.
     --> Kartin/antenin uzerindeki frekans etiketini kontrol et.

  3) Bu dosyadaki LoRa ayarlari Train B ile TAM AYNI olmali.
  =======================================================================
*/

// ---------------- Kullaniciya acik ayarlar (Train B ile AYNI!) -------------

// Kartinin bandiyla AYNI olmali:
//   Turkiye / Avrupa  -> 868E6
//   Kuzey Amerika     -> 915E6
//   Bazi modeller     -> 433E6
static const long LORA_FREQUENCY = 868E6;

// SF buyudukce menzil artar, veri hizi duser (dosya sonundaki NOT'a bak).
static const int  LORA_SF       = 7;       // 7..12  (7 = mevcut, en hizli)
static const long LORA_BW       = 125E3;   // 125E3 veya 62.5E3
static const int  LORA_CR       = 5;       // 5..8  => 4/5 .. 4/8
static const int  LORA_TX_POWER = 20;      // dBm, PA_BOOST ile en fazla 20
static const int  LORA_SYNCWORD = 0x34;
static const int  LORA_PREAMBLE = 8;

// --------------------------------------------------------------------------

// Pin adlari kart paketindeki LORA_SCK vb. makrolarla cakismasin diye PIN_ ekli.
static const int PIN_LORA_SCK  = 5;
static const int PIN_LORA_MISO = 19;
static const int PIN_LORA_MOSI = 27;
static const int PIN_LORA_SS   = 18;
static const int PIN_LORA_RST  = 14;
static const int PIN_LORA_DIO0 = 26;

static const int      STM32_RX_PIN = 4;
static const uint32_t STM32_BAUD   = 38400;

HardwareSerial STM32Serial(2);

static const size_t BUFFER_SIZE = 220;
char   lineBuffer[BUFFER_SIZE + 1];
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
  int result = LoRa.endPacket();   // 1 = gonderim tamam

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
  STM32Serial.begin(STM32_BAUD, SERIAL_8N1, STM32_RX_PIN, -1);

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
  LoRa.setTxPower(LORA_TX_POWER);   // PA_BOOST, +20 dBm yuksek guc yolu
  LoRa.enableCrc();

  Serial.print("LoRa hazir | ");
  Serial.print(LORA_FREQUENCY / 1E6); Serial.print(" MHz, SF");
  Serial.print(LORA_SF); Serial.print(", BW ");
  Serial.print(LORA_BW / 1E3); Serial.print(" kHz, CR 4/");
  Serial.print(LORA_CR); Serial.print(", TX ");
  Serial.print(LORA_TX_POWER); Serial.println(" dBm");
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

/*
  ===========================  MENZIL AYAR NOTU  ===========================
  Iki kartta da (Train A + Train B) AYNI degerler olmali.

    Hiz oncelikli (su an): SF7,  BW125,   CR4/5  -> en hizli, en kisa menzil
    Dengeli              : SF9,  BW125,   CR4/6
    Uzun menzil          : SF10, BW125,   CR4/8
    Maksimum menzil      : SF12, BW62.5,  CR4/8  -> en uzak, cok yavas

  DIKKAT - VERI HACMI SINIRI:
  Su anki kurulumda STM32 her ~500 ms'de 4-5 satir metin gonderiyor ve bu
  kod her satiri AYRI bir LoRa paketi yapiyor. Bu veri miktari SF7'yi zaten
  neredeyse doldurur. SF'yi 9 ve uzerine cikarirsan paket suresi (time-on-air)
  cok uzar, paketler birikir ve veri kaybolur.

  Yani: once ANTEN + FREKANS'i duzelt, SF7 ile menzili olc. Cogu durumda
  sorunun burada cozulur. SF'yi yukari cekip daha da uzaga gitmek istersen,
  once gonderilen veriyi kucultmen gerekir (kompakt telemetri) - bunu
  istersen ayrica yapariz.
  =========================================================================
*/
