# temp_sensors
Contains the source for tire temperature sensor monitoring and initializing the sensors. Designed for use with the ESP32-C3 and leverages the ESP-NOW 2.4ghz wireless protocol. Written using platformio.

Intended design for this is 4 nodes, 3 sensors per node, and one receiving unit.
The 3 sensors are for inside, middle, and outside of the tire tread.

> The expected address mapping for the MLX sensors is as follows:
> 
> - 0x5B - inside
> - 0x5C - middle
> - 0x5D - outside
> 
> 0x5A is left unused since it is the default address and to avoid potential firmware corruption if an unflashed sensor is accidentally added to the bus.

The package contains four scripts:
- **eeprom_flash**: used for updating the SMBus address of the MLX90614 sensors
- **smbus_scanner**: scans the SMBus for devices and prints out addresses it finds (for verifying sensor addressing)
- **sender_main**: code for the sending nodes
- **receiver_main**: code for the receiving node

### SMBus readdress procedure

Assuming you have wired everything appropriately with a flashable ESP32-C3.

1. Wire up the MLX90614 sensor that you want to readdress.
2. Update the `NEW_ADDR` variable in "eeprom_flash" to the desired address.
3. Flash the ESP32 with the sensor plugged in and monitor serial output. Per the logs disconnect VDD and reconnect in order to persist the eeprom update.
4. Switch over to and flash the "smbus_scanner" to the ESP32 and monitor serial output. You should see a device found at the new address.
5. You can unplug the sensor while the scanner script is running, add the new one, and return to step 2 and repeat.