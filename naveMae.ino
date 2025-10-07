#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

#define SERVICE_UUID        "12345678-1234-1234-1234-1234567890ab"
#define CHARACTERISTIC_UUID "abcd1234-5678-1234-5678-abcdef123456"
#define LED_BUILTIN

BLECharacteristic *pCharacteristic;
bool ligado = false;

class MyCallbacks: public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pChar) {
    std::string value = pChar->getValue();
    if (value == "1") {
      ligado = true;
      Serial.println("Ligado!");
    } else if (value == "0") {
      ligado = false;
      Serial.println("Desligado!");
    }
    // Notifica o novo valor para o cliente
    pChar->setValue(ligado ? "1" : "0");
    pChar->notify();
  }
};

class MyServerCallbacks: public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) {
    Serial.println("Cliente BLE conectado");
  }
  void onDisconnect(BLEServer* pServer) {
    Serial.println("Cliente BLE desconectado, reiniciando advertising");
    pServer->getAdvertising()->start();
  }
};

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  Serial.println("Iniciando BLE...");
  BLEDevice::init("ESP32_BLE");
  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());
  BLEService *pService = pServer->createService(SERVICE_UUID);

  pCharacteristic = pService->createCharacteristic(
                      CHARACTERISTIC_UUID,
                      BLECharacteristic::PROPERTY_READ   |
                      BLECharacteristic::PROPERTY_WRITE  |
                      BLECharacteristic::PROPERTY_NOTIFY
                    );
  pCharacteristic->setValue("0");
  pCharacteristic->setCallbacks(new MyCallbacks());
  pCharacteristic->addDescriptor(new BLE2902()); // Necessário para notificações

  pService->start();
  BLEDevice::startAdvertising();
  Serial.println("BLE pronto!");

  // Printar o MAC BLE real
  BLEAddress bleAddr = BLEDevice::getAddress();
  Serial.print("MAC BLE do ESP32: ");
  Serial.println(bleAddr.toString().c_str());
}

void loop() {
  // Envia notificação do status a cada 2 segundos
  static unsigned long lastNotify = 0;
  if (millis() - lastNotify > 2000) {
    Serial.println("Enviando notificação...");
    pCharacteristic->setValue(ligado ? "1" : "0");
    Serial.println(ligado ? "Ligado" : "Desligado");
    digitalWrite(LED_BUILTIN, ligado ? HIGH : LOW);

    ligado = !ligado; // Alterna o estado para demonstração

    pCharacteristic->notify();
    lastNotify = millis();
  }
}