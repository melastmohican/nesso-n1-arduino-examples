#include <ArduinoIoTCloud.h>
#include <Arduino_ConnectionHandler.h>
#include "arduino_secrets.h"

void onLedChange();

bool led;

WiFiConnectionHandler ArduinoIoTPreferredConnection(SECRET_WIFI_SSID, SECRET_WIFI_PASS);

void initProperties(){
  ArduinoCloud.addProperty(led, Permission::ReadWrite).onUpdate(onLedChange);
  
  ArduinoCloud.setBoardId(SECRET_DEVICE_ID);
  ArduinoCloud.setSecretDeviceKey(SECRET_DEVICE_KEY);
}