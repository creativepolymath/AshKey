/**
 * @file main.cpp
 * @brief This file implements a BLE HID keyboard using the ESP32.
 * 
 * The program sets up a BLE HID device that can send keyboard inputs
 * to a connected client. It uses six buttons to send different key
 * combinations, such as Ctrl+C, Ctrl+V, and function keys.
 */

#define US_KEYBOARD 1

#include <Arduino.h>
#include "BLEDevice.h"
#include "BLEHIDDevice.h"
#include "HIDTypes.h"
#include "HIDKeyboardTypes.h"

/**
 * @brief Number of buttons and their corresponding GPIO pins.
 */
#define NUM_BUTTONS 6
const uint8_t BUTTON_PINS[NUM_BUTTONS] = {0, 1, 2, 3, 5, 6};
/**
 * @brief Messages to print when each button is pressed.
 */
const char* BUTTON_MESSAGES[NUM_BUTTONS] = {
    "Button 1 Pressed\n",
    "Button 2 Pressed\n",
    "Button 3 Pressed\n",
    "Button 4 Pressed\n",
    "Button 5 Pressed\n",
    "Button 6 Pressed\n"
};

/**
 * @brief Array to store the last press time for each button to implement debouncing.
 */
unsigned long lastPressTimes[NUM_BUTTONS] = {0};
const unsigned long debounceDelay = 300;

/**
 * @brief HID report ID and device name.
 */
#define REPORT_ID_KEYBOARD 0x01
#define DEVICE_NAME "AshKey 1.2"

/**
 * @brief Flag to indicate BLE connection status.
 */
bool isBleConnected = false;

// Vol Up   Vol Dn   Mute
// Space    Ctrl_V   Ctrl_C

/**
 * @brief Function declarations for BLE tasks and key sending.
 */
void bluetoothTask(void*);
void typeText(const char* text);
void sendCtrlC();
void sendCtrlV();
void sendSpacebar();
void sendCtrlF10();
void sendCtrlF11();
void sendCtrlF12();

/**
 * @brief BLE HID device and characteristics for input and output.
 */
BLEHIDDevice* hid;
BLECharacteristic* input;
BLECharacteristic* output;

/**
 * @brief Structure for input report to send key presses.
 */
struct InputReport {
    uint8_t modifiers;
    uint8_t reserved;
    uint8_t pressedKeys[6];
};

/**
 * @brief Structure for output report to receive LED states.
 */
struct OutputReport {
    uint8_t leds;
};

/**
 * @brief Constant for no key pressed state.
 */
const InputReport NO_KEY_PRESSED = { };

/**
 * @brief HID report map for the keyboard.
 */
static const uint8_t REPORT_MAP[] = {
    USAGE_PAGE(1),      0x01,
    USAGE(1),           0x06,
    COLLECTION(1),      0x01,
    REPORT_ID(1),       REPORT_ID_KEYBOARD,
    USAGE_PAGE(1),      0x07,
    USAGE_MINIMUM(1),   0xE0,
    USAGE_MAXIMUM(1),   0xE7,
    LOGICAL_MINIMUM(1), 0x00,
    LOGICAL_MAXIMUM(1), 0x01,
    REPORT_COUNT(1),    0x08,
    REPORT_SIZE(1),     0x01,
    HIDINPUT(1),        0x02,
    REPORT_COUNT(1),    0x01,
    REPORT_SIZE(1),     0x08,
    HIDINPUT(1),        0x01,
    REPORT_COUNT(1),    0x06,
    REPORT_SIZE(1),     0x08,
    LOGICAL_MINIMUM(1), 0x00,
    LOGICAL_MAXIMUM(1), 0x65,
    USAGE_MINIMUM(1),   0x00,
    USAGE_MAXIMUM(1),   0x65,
    HIDINPUT(1),        0x00,
    REPORT_COUNT(1),    0x05,
    REPORT_SIZE(1),     0x01,
    USAGE_PAGE(1),      0x08,
    USAGE_MINIMUM(1),   0x01,
    USAGE_MAXIMUM(1),   0x05,
    LOGICAL_MINIMUM(1), 0x00,
    LOGICAL_MAXIMUM(1), 0x01,
    HIDOUTPUT(1),       0x02,
    REPORT_COUNT(1),    0x01,
    REPORT_SIZE(1),     0x03,
    HIDOUTPUT(1),       0x01,
    END_COLLECTION(0)
};

/**
 * @brief BLE server callbacks to handle connection and disconnection events.
 */
class BleKeyboardCallbacks : public BLEServerCallbacks {
    void onConnect(BLEServer* server) {
        isBleConnected = true;
        BLE2902* ccc = (BLE2902*)input->getDescriptorByUUID(BLEUUID((uint16_t)0x2902));
        ccc->setNotifications(true);
        Serial.println("Client connected");
    }

    void onDisconnect(BLEServer* server) {
        isBleConnected = false;
        BLE2902* ccc = (BLE2902*)input->getDescriptorByUUID(BLEUUID((uint16_t)0x2902));
        ccc->setNotifications(false);
        Serial.println("Client disconnected");
    }
};

/**
 * @brief BLE characteristic callbacks to handle output report writes.
 */
class OutputCallbacks : public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic* characteristic) {
        OutputReport* report = (OutputReport*) characteristic->getData();
        Serial.print("LED state: ");
        Serial.println(report->leds);
    }
};

/**
 * @brief Arduino setup function to initialize serial communication and start the Bluetooth task.
 */
void setup() {
    Serial.begin(115200);
    for (int i = 0; i < NUM_BUTTONS; i++) {
        pinMode(BUTTON_PINS[i], INPUT_PULLUP);
    }
    xTaskCreate(bluetoothTask, "bluetooth", 20000, NULL, 5, NULL);
}

/**
 * @brief Arduino main loop to check button states and send corresponding key presses.
 */
void loop() {
    if (!isBleConnected) {
        delay(50);
        return;
    }

    for (int i = 0; i < NUM_BUTTONS; i++) {
        if (digitalRead(BUTTON_PINS[i]) == LOW) {
            unsigned long now = millis();
            if (now - lastPressTimes[i] > debounceDelay) {
                Serial.print(BUTTON_MESSAGES[i]);  // <--- Now prints when pressed

                switch (i) {
                    case 0: sendCtrlC(); break;
                    case 1: sendCtrlV(); break;
                    case 2: sendSpacebar(); break;
                    case 3: sendCtrlF10(); break;
                    case 4: sendCtrlF11(); break;
                    case 5: sendCtrlF12(); break;
                }

                lastPressTimes[i] = now;
            }
        }
    }

    delay(10);
}

/**
 * @brief Task to set up and start the BLE HID device and services.
 */
void bluetoothTask(void*) {
    BLEDevice::init(DEVICE_NAME);
    BLEServer* server = BLEDevice::createServer();
    server->setCallbacks(new BleKeyboardCallbacks());

    hid = new BLEHIDDevice(server);
    input = hid->inputReport(REPORT_ID_KEYBOARD);
    output = hid->outputReport(REPORT_ID_KEYBOARD);
    output->setCallbacks(new OutputCallbacks());

    hid->manufacturer()->setValue("Maker Community");
    hid->pnp(0x02, 0xe502, 0xa111, 0x0210);
    hid->hidInfo(0x00, 0x02);

    BLESecurity* security = new BLESecurity();
    security->setAuthenticationMode(ESP_LE_AUTH_BOND);

    hid->reportMap((uint8_t*)REPORT_MAP, sizeof(REPORT_MAP));
    hid->startServices();
    hid->setBatteryLevel(100);

    BLEAdvertising* advertising = server->getAdvertising();
    advertising->setAppearance(HID_KEYBOARD);
    advertising->addServiceUUID(hid->hidService()->getUUID());
    advertising->addServiceUUID(hid->deviceInfo()->getUUID());
    advertising->addServiceUUID(hid->batteryService()->getUUID());
    advertising->start();

    Serial.println("BLE ready");
    delay(portMAX_DELAY);
}

/**
 * @brief Functions to send specific key combinations over BLE.
 */
void typeText(const char* text) {
    int len = strlen(text);
    for (int i = 0; i < len; i++) {
        uint8_t val = (uint8_t)text[i];
        if (val > KEYMAP_SIZE) continue;
        KEYMAP map = keymap[val];

        InputReport report = {
            .modifiers = map.modifier,
            .reserved = 0,
            .pressedKeys = { map.usage, 0, 0, 0, 0, 0 }
        };

        input->setValue((uint8_t*)&report, sizeof(report));
        input->notify();
        delay(5);

        input->setValue((uint8_t*)&NO_KEY_PRESSED, sizeof(NO_KEY_PRESSED));
        input->notify();
        delay(5);
    }
}

void sendCtrlC() {
    InputReport report = {
        .modifiers = 0x01,
        .reserved = 0,
        .pressedKeys = { 0x06, 0, 0, 0, 0, 0 }  // 'C'
    };
    input->setValue((uint8_t*)&report, sizeof(report));
    input->notify();
    delay(5);
    input->setValue((uint8_t*)&NO_KEY_PRESSED, sizeof(NO_KEY_PRESSED));
    input->notify();
    delay(5);
}

void sendCtrlV() {
    InputReport report = {
        .modifiers = 0x01,
        .reserved = 0,
        .pressedKeys = { 0x19, 0, 0, 0, 0, 0 }  // 'V'
    };
    input->setValue((uint8_t*)&report, sizeof(report));
    input->notify();
    delay(5);
    input->setValue((uint8_t*)&NO_KEY_PRESSED, sizeof(NO_KEY_PRESSED));
    input->notify();
    delay(5);
}

void sendCtrlF10() {
    InputReport report = {
        .modifiers = 0x01,  // Ctrl
        .reserved = 0,
        .pressedKeys = { 0x43, 0, 0, 0, 0, 0 }  // F10
    };
    input->setValue((uint8_t*)&report, sizeof(report));
    input->notify();
    delay(5);
    input->setValue((uint8_t*)&NO_KEY_PRESSED, sizeof(NO_KEY_PRESSED));
    input->notify();
    delay(5);
}

void sendCtrlF11() {
    InputReport report = {
        .modifiers = 0x01,  // Ctrl
        .reserved = 0,
        .pressedKeys = { 0x44, 0, 0, 0, 0, 0 }  // F11
    };
    input->setValue((uint8_t*)&report, sizeof(report));
    input->notify();
    delay(5);
    input->setValue((uint8_t*)&NO_KEY_PRESSED, sizeof(NO_KEY_PRESSED));
    input->notify();
    delay(5);
}

void sendCtrlF12() {
    InputReport report = {
        .modifiers = 0x01,  // Ctrl
        .reserved = 0,
        .pressedKeys = { 0x45, 0, 0, 0, 0, 0 }  // F12
    };
    input->setValue((uint8_t*)&report, sizeof(report));
    input->notify();
    delay(5);
    input->setValue((uint8_t*)&NO_KEY_PRESSED, sizeof(NO_KEY_PRESSED));
    input->notify();
    delay(5);
}

void sendSpacebar() {
    InputReport report = {
        .modifiers = 0x00,
        .reserved = 0,
        .pressedKeys = { 0x2C, 0, 0, 0, 0, 0 }  // Spacebar
    };
    input->setValue((uint8_t*)&report, sizeof(report));
    input->notify();
    delay(5);
    input->setValue((uint8_t*)&NO_KEY_PRESSED, sizeof(NO_KEY_PRESSED));
    input->notify();
    delay(5);
}
