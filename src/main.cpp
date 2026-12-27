/*
 * ESP32-C3 BLE-MIDI Bridge
 *
 * DIN-5 / UART (31250 baud)  <-->  Bluetooth LE MIDI (peripheral)
 */
#include <Arduino.h>
#include <Control_Surface.h>
#include <driver/gpio.h>

// ---------------------------------------------------------------- Settings ---
constexpr int8_t MIDI_RX_PIN = 20; // from the optocoupler output (MIDI IN)
constexpr int8_t MIDI_TX_PIN = 21; // to DIN-5 pin 5 (MIDI OUT)
constexpr char BLE_DEVICE_NAME[] = "ESP32-C3 MIDI Bridge";

#ifndef ENABLE_STATUS_LED
#define ENABLE_STATUS_LED 1 // set to 0 to disable the LED completely
#endif
constexpr int8_t LED_PIN = 8;            // onboard LED of ESP32-C3 SuperMini
constexpr bool LED_ACTIVE_LOW = true;    // SuperMini LED lights up on LOW
constexpr uint32_t BLINK_HALF_MS = 500;  // slow blink while not connected
constexpr uint32_t FLASH_MS = 25;        // activity flash length
constexpr uint32_t FLASH_GAP_MS = 60;    // min. time between flash starts

constexpr size_t UART_RX_BUFFER = 2048;  // headroom for SysEx dumps
constexpr size_t UART_TX_BUFFER = 1024;

// -------------------------------------------------------------- Interfaces ---
HardwareSerialMIDI_Interface dinMidi {Serial1, 31250};
BluetoothMIDI_Interface bleMidi;
BidirectionalMIDI_Pipe bridge;

// ------------------------------------------------------------- Status LED ---
#if ENABLE_STATUS_LED
static bool activity = false;

// Observes traffic in both directions; forwarding itself is done by the pipes.
struct ActivityMonitor : MIDI_Callbacks {
    void onChannelMessage(MIDI_Interface &, ChannelMessage) override { activity = true; }
    void onSysExMessage(MIDI_Interface &, SysExMessage) override { activity = true; }
    void onSysCommonMessage(MIDI_Interface &, SysCommonMessage) override { activity = true; }
    void onRealTimeMessage(MIDI_Interface &, RealTimeMessage msg) override {
        if (msg.message != 0xFE) // ignore Active Sensing
            activity = true;
    }
} monitor;

static void setLed(bool on) {
    digitalWrite(LED_PIN, on != LED_ACTIVE_LOW ? HIGH : LOW);
}

static void updateLed() {
    static uint32_t flashStart = 0;
    const uint32_t now = millis();

    if (!bleMidi.isConnected()) {
        setLed((now / BLINK_HALF_MS) % 2 == 0);
        activity = false;
        return;
    }
    if (activity && now - flashStart >= FLASH_GAP_MS) {
        flashStart = now;
        activity = false;
    }
    setLed(now - flashStart < FLASH_MS);
}
#endif

// ------------------------------------------------------------------ Sketch ---
void setup() {
    Serial.begin(115200);     // native USB CDC, used for logs only
    Serial.setTxTimeoutMs(0); // never block if no USB host is listening

#if ENABLE_STATUS_LED
    pinMode(LED_PIN, OUTPUT);
    setLed(false);
    dinMidi.setCallbacks(monitor);
    bleMidi.setCallbacks(monitor);
#endif

    // Start the UART here, not through dinMidi.begin(): the pins must be explicit,
    // otherwise Serial1 may claim GPIO18/19, which are the USB pins on the C3.
    Serial1.setRxBufferSize(UART_RX_BUFFER);
    Serial1.setTxBufferSize(UART_TX_BUFFER);
    Serial1.begin(31250, SERIAL_8N1, MIDI_RX_PIN, MIDI_TX_PIN);
    // Keep RX idle-high when nothing is connected to MIDI IN.
    gpio_pullup_en(static_cast<gpio_num_t>(MIDI_RX_PIN));

    dinMidi | bridge | bleMidi; // transparent bridge in both directions

    bleMidi.setName(BLE_DEVICE_NAME);
    bleMidi.begin();

    Serial.println("BLE-MIDI bridge started");
}

void loop() {
    dinMidi.update();
    bleMidi.update();
#if ENABLE_STATUS_LED
    updateLed();
#endif
    if (!Serial1.available())
        delay(1); // yield to the idle task
}
