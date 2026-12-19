/*
 * Modulino Thermo - Basic
 * 
 * This example demonstrates how to read temperature and humidity measurements
 * from the Modulino Thermo sensor.
 * 
 * The sensor provides:
 * - Temperature: Measured in degrees Celsius (°C)
 *   Typical range: -40°C to +85°C
 *   Accuracy: ±0.2°C
 * 
 * - Humidity: Measured in relative humidity percentage (rH%)
 *   Range: 0% to 100%
 *   Accuracy: ±2%
 * 
 * This example also demonstrates converting temperature from Celsius to Fahrenheit
 * using the formula: F = (C × 9/5) + 32
 * 
 * Applications:
 * - Weather stations
 * - Climate control
 * - Environmental monitoring
 * - Greenhouse automation
 * - HVAC systems
 *
 * This example code is in the public domain.
 * Copyright (C) Arduino s.r.l. and/or its affiliated companies
 * SPDX-License-Identifier: MPL-2.0
 */

// WORKAROUND for boards whose I2C bus already has a device at 0x44 (Arduino Nesso N1: I/O expander on Qwiic).
// ModulinoThermo::begin() treats an ACK at 0x44 as "old HS3003 Thermo" and never tries the SHT31 at 0x45.
// Only the three lines marked (*) differ from the stock example.
#include <SHT31.h>
#define private public      // (*) needed only to reach ModulinoThermo's private SHT31 driver
#include <Arduino_Modulino.h>
#undef private              // (*)

// Create object instance
ModulinoThermo thermo;

void setup(){
  Serial.begin(9600);
  while (!Serial) {};  // Wait for serial port to initialize
  delay(500); 

  // Initialize Modulino I2C communication
  Modulino.begin();
  // Detect and connect to temperature/humidity sensor module
  // (*) Bypass the 0x44 probe: give the object its SHT31 driver directly (Thermo with SHT chip lives at 0x45)
  thermo._sensor_sht31 = new SHT31(0x45, &Wire);
  thermo.initialized = thermo._sensor_sht31->begin();
  if(!thermo.initialized) {
    Serial.println("Failed to initialize Modulino Thermo sensor!");
    while(1); // Halt execution if sensor initialization fails
  }
}

void loop(){
  // Read temperature in Celsius from the sensor
  float celsius = thermo.getTemperature();

  // Convert Celsius to Fahrenheit
  // Formula: F = (C × 9/5) + 32
  float fahrenheit = (celsius * 9 / 5) + 32;

  // Read relative humidity percentage from the sensor
  // Returns value from 0.0 to 100.0
  float humidity = thermo.getHumidity();

  // Print temperature in Celsius
  Serial.print("Temperature (C) is: ");
  Serial.println(celsius);

  // Print temperature in Fahrenheit
  Serial.print("Temperature (F) is: ");
  Serial.println(fahrenheit);

  // Print relative humidity percentage
  Serial.print("Humidity (rH) is: ");
  Serial.println(humidity);
  delay(1000);  // Wait for 1 second before next reading
}
