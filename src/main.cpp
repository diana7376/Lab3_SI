#include <Arduino.h>
#include <Arduino_FreeRTOS.h>
#include <queue.h>

// ---------------------- PINI HW -------------------------
const uint8_t LED_STATUS_PIN   = 13; // LED care clipește (stare sistem)
const uint8_t LED_CONSUMER_PIN = 12; // LED controlat de consumer
const uint8_t BUTTON_PIN       = 7;  // buton între D7 și GND

// ---------------------- FREE RTOS -----------------------

TaskHandle_t xHandleBlink    = NULL;
TaskHandle_t xHandleButton   = NULL;
TaskHandle_t xHandleConsumer = NULL;

QueueHandle_t xButtonEventQueue = NULL;

typedef struct
{
    uint16_t pressCount;
    uint8_t  state;      // 1 = apăsat, 0 = eliberat (stare stabilă)
} ButtonEvent_t;

// ---------------------- TASK-URI ------------------------

// Task 1: blink periodic LED_STATUS_PIN
void vTaskBlink(void *pvParameters)
{
    pinMode(LED_STATUS_PIN, OUTPUT);
    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xPeriod = pdMS_TO_TICKS(500); // 500 ms

    for (;;)
    {
        digitalWrite(LED_STATUS_PIN, !digitalRead(LED_STATUS_PIN));
        vTaskDelayUntil(&xLastWakeTime, xPeriod);
    }
}

// Task 2: citire buton + debouncing, trimitere mesaje în coadă
void vTaskButton(void *pvParameters)
{
    // recomandat: buton între D7 și GND, cu INPUT_PULLUP
    pinMode(BUTTON_PIN, INPUT_PULLUP);

    uint8_t lastRaw       = HIGH;
    uint8_t debounced     = HIGH;
    uint8_t stableCounter = 0;
    const uint8_t DEBOUNCE_THRESHOLD = 5; // 5 * 20ms = 100ms
    uint16_t pressCount   = 0;

    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xPeriod = pdMS_TO_TICKS(20); // 20 ms

    for (;;)
    {
        uint8_t raw = digitalRead(BUTTON_PIN); // LOW = apăsat, HIGH = eliberat

        if (raw == lastRaw)
        {
            if (stableCounter < DEBOUNCE_THRESHOLD)
                stableCounter++;
        }
        else
        {
            stableCounter = 0;
        }
        lastRaw = raw;

        if (stableCounter >= DEBOUNCE_THRESHOLD)
        {
            if (raw != debounced)
            {
                debounced = raw;

                ButtonEvent_t evt;
                evt.state = (debounced == LOW) ? 1 : 0; // 1=apăsat, 0=eliberat

                if (evt.state == 1)   // front de apăsare
                    pressCount++;

                evt.pressCount = pressCount;

                if (xButtonEventQueue != NULL)
                    xQueueSend(xButtonEventQueue, &evt, portMAX_DELAY);
            }
        }

        vTaskDelayUntil(&xLastWakeTime, xPeriod);
    }
}

// Task 3: consumer – preia evenimentele și comandă LED_CONSUMER_PIN
void vTaskConsumer(void *pvParameters)
{
    pinMode(LED_CONSUMER_PIN, OUTPUT);
    ButtonEvent_t evt;
    uint16_t lastPressCount = 0;

    for (;;)
    {
        if (xQueueReceive(xButtonEventQueue, &evt, portMAX_DELAY) == pdPASS)
        {
            Serial.print("Button event: count=");
            Serial.print(evt.pressCount);
            Serial.print(" state=");
            Serial.println(evt.state ? "PRESSED" : "RELEASED");

            if (evt.state == 1 && evt.pressCount != lastPressCount)
            {
                lastPressCount = evt.pressCount;

                if (evt.pressCount % 2 == 1)
                    digitalWrite(LED_CONSUMER_PIN, HIGH);
                else
                    digitalWrite(LED_CONSUMER_PIN, LOW);
            }
        }
    }
}

// ---------------------- SETUP & MAIN --------------------

void setup()
{
    Serial.begin(9600);

    xButtonEventQueue = xQueueCreate(5, sizeof(ButtonEvent_t));
    if (xButtonEventQueue == NULL)
    {
        for (;;)
        {
            // eroare alocare coadă
        }
    }

    xTaskCreate(vTaskBlink,
                "Blink",
                128,
                NULL,
                1,
                &xHandleBlink);

    xTaskCreate(vTaskButton,
                "Button",
                256,
                NULL,
                2,
                &xHandleButton);

    xTaskCreate(vTaskConsumer,
                "Consumer",
                256,
                NULL,
                1,
                &xHandleConsumer);

    vTaskStartScheduler();

    for (;;)
    {
    }
}

void loop()
{
    // în FreeRTOS pe AVR, loop() nu se folosește
}
