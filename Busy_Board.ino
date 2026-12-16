#include <Adafruit_NeoPixel.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>

#define PIN 8
#define NUM_LEDS 1

Adafruit_NeoPixel pixel(NUM_LEDS, PIN, NEO_GRB + NEO_KHZ800);

#define SERVICE_UUID     "12345678-1234-1234-1234-123456789abc"
#define COLOR_CHAR_UUID  "12345678-1234-1234-1234-123456789abd"
#define BRIGHT_CHAR_UUID "12345678-1234-1234-1234-123456789abe"
#define MODE_CHAR_UUID   "12345678-1234-1234-1234-123456789abf"

uint8_t r = 0, g = 0, b = 255;
uint8_t brillo = 50;
uint8_t modo = 0;

class ColorCallback : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* pChar) {
    String val = pChar->getValue();
    if (val.length() >= 3) {
      r = val[0]; g = val[1]; b = val[2];
      modo = 0;
      Serial.printf("Color: %d,%d,%d\n", r, g, b);
    }
  }
};

class BrightCallback : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* pChar) {
    String val = pChar->getValue();
    if (val.length() >= 1) {
      brillo = val[0];
      pixel.setBrightness(brillo);
      Serial.printf("Brillo: %d\n", brillo);
    }
  }
};

class ModeCallback : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* pChar) {
    String val = pChar->getValue();
    if (val.length() >= 1) {
      modo = val[0];
      Serial.printf("Modo: %d\n", modo);
    }
  }
};

void setup() {
  Serial.begin(115200);
  pixel.begin();
  pixel.setBrightness(brillo);
  pixel.show();

  BLEDevice::init("LorenzBoard");
  BLEServer* pServer = BLEDevice::createServer();
  BLEService* pService = pServer->createService(SERVICE_UUID);

  BLECharacteristic* pColor = pService->createCharacteristic(
    COLOR_CHAR_UUID,
    BLECharacteristic::PROPERTY_WRITE |
    BLECharacteristic::PROPERTY_WRITE_NR);
  pColor->setCallbacks(new ColorCallback());

  BLECharacteristic* pBright = pService->createCharacteristic(
    BRIGHT_CHAR_UUID,
    BLECharacteristic::PROPERTY_WRITE |
    BLECharacteristic::PROPERTY_WRITE_NR);
  pBright->setCallbacks(new BrightCallback());

  BLECharacteristic* pMode = pService->createCharacteristic(
    MODE_CHAR_UUID,
    BLECharacteristic::PROPERTY_WRITE |
    BLECharacteristic::PROPERTY_WRITE_NR);
  pMode->setCallbacks(new ModeCallback());

  pService->start();

  BLEAdvertising* pAdv = BLEDevice::getAdvertising();
  pAdv->addServiceUUID(SERVICE_UUID);
  pAdv->setScanResponse(true);
  pAdv->start();

  Serial.println("LorenzBoard BLE listo!");
}

uint16_t hue = 0;
uint8_t pulseVal = 0;
int8_t pulseDir = 5;

void loop() {
  switch (modo) {
    case 0: // Fest (sólido)
      pixel.setPixelColor(0, pixel.Color(r, g, b));
      pixel.show();
      delay(50);
      break;

    case 1: // Regenbogen (arcoíris)
      pixel.setPixelColor(0, pixel.ColorHSV(hue, 255, 255));
      pixel.show();
      hue += 256;
      delay(20);
      break;

    case 2: // Pulsieren (pulso)
      pixel.setPixelColor(0, pixel.Color(
        (r * pulseVal) / 255,
        (g * pulseVal) / 255,
        (b * pulseVal) / 255));
      pixel.show();
      pulseVal += pulseDir;
      if (pulseVal >= 250 || pulseVal <= 5) pulseDir = -pulseDir;
      delay(20);
      break;

    case 3: // Blitz (flash)
      pixel.setPixelColor(0, pixel.Color(r, g, b));
      pixel.show();
      delay(300);
      pixel.setPixelColor(0, 0);
      pixel.show();
      delay(300);
      break;

    case 4: { // Kerze (vela) - parpadeo cálido aleatorio
      uint8_t flicker = random(180, 255);
      // Mezcla el color elegido con tono cálido de vela
      uint8_t cr = ((r * flicker) / 255 + flicker) / 2;
      uint8_t cg = ((g * flicker) / 255 + flicker / 3) / 2;
      uint8_t cb = (b * flicker) / 255 / 4;
      pixel.setPixelColor(0, pixel.Color(cr, cg, cb));
      pixel.show();
      delay(random(30, 120));
      break;
    }

    case 5: { // Schlaflicht (luz para dormir) - pulso muy lento
      static uint16_t sleepPhase = 0;
      // Onda sinusoidal lenta usando tabla simple
      float breath = (sin(sleepPhase * 0.005) + 1.0) / 2.0;
      uint8_t sv = (uint8_t)(breath * 200) + 10;
      pixel.setPixelColor(0, pixel.Color(
        (r * sv) / 255,
        (g * sv) / 255,
        (b * sv) / 255));
      pixel.show();
      sleepPhase++;
      if (sleepPhase > 1256) sleepPhase = 0;
      delay(30);
      break;
    }
  }
}