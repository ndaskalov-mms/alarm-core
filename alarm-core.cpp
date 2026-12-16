#include <stdio.h>
#include <string.h>

typedef unsigned char byte;

#include "alarm-core-app.h"
#include "tests/hardware-zone-tests.h"

int setup() {
    alarm_setup();
    return 0;
}

void alarm_loop() {
    my_alarm.alarm_loop();
    MQTT_SERVICE(g_mqttCtx, MQTT_RECONNECT_mS);
}

#ifndef ARDUINO
void runJsonMQTTTests(Alarm& alarm, const char* fileName, const char* outFileName = nullptr);

int main() {
    runHardwareZoneTests();  // Temporary manual test
    LOG_DEBUG("Starting Alarm...\n");
    setup();

    //for (;;)
        alarm_loop();


    MQTT_DESTROY(g_mqttCtx);
    runJsonMQTTTests(my_alarm, jsonMqttTestVectorsFname);
    return 0;
}
//
#include "alarm-core-tests.h"
//
#endif
