#include "ble.h"

NimBLECharacteristic *pTxCharacteristic = nullptr;  // 发送特征值对象，用于发送数据到手机
bool deviceConnected = false;                      // 是否已连接到手机

// -----------------------
// 功能介绍：
// 处理手机写入的数据
// -----------------------
class BLECallbacks : public NimBLECharacteristicCallbacks
{
    void onWrite(NimBLECharacteristic *pCharacteristic, NimBLEConnInfo &connInfo) override
    {
        String command = pCharacteristic->getValue().c_str();
        command.trim();

        Serial.println("BLE recv: " + command);
    }
};

// -----------------------
// 功能介绍：
// 处理手机连接和断开
// -----------------------
class MyServerCallbacks : public NimBLEServerCallbacks
{
    void onConnect(NimBLEServer *server, NimBLEConnInfo &connInfo) override
    {
        deviceConnected = true;
        Serial.println("BLE connected");
    }

    void onDisconnect(NimBLEServer *server, NimBLEConnInfo &connInfo, int reason) override
    {
        deviceConnected = false;
        Serial.println("BLE disconnected");
        NimBLEDevice::startAdvertising();
    }
};

// -----------------------
// 功能介绍：
// 向手机发送消息
// -----------------------
// message → 要发送的消息
void sendToPhone(String message)
{
    if (deviceConnected && pTxCharacteristic != nullptr)
    {
        pTxCharacteristic->setValue(message.c_str());
        pTxCharacteristic->notify();
        Serial.println("Sent message to phone: " + message);
    }
}

void ble_init()
{
    NimBLEDevice::init("MyWatch");

    NimBLEServer *pServer = NimBLEDevice::createServer();
    pServer->setCallbacks(new MyServerCallbacks());

    NimBLEService *pService = pServer->createService(SERVICE_UUID);

    pTxCharacteristic = pService->createCharacteristic
    (TX_CHARACTERISTIC_UUID, NIMBLE_PROPERTY::NOTIFY);

    NimBLECharacteristic *pRxCharacteristic = pService->createCharacteristic
    (RX_CHARACTERISTIC_UUID, NIMBLE_PROPERTY::WRITE);
    pRxCharacteristic->setCallbacks(new BLECallbacks());

    NimBLEAdvertising *pAdvertising = NimBLEDevice::getAdvertising();
    pAdvertising->setName("MyWatch");
    pAdvertising->addServiceUUID(SERVICE_UUID);
    pAdvertising->enableScanResponse(true);
    NimBLEDevice::startAdvertising();

    Serial.println("蓝牙已开启，等待手机连接...");
}