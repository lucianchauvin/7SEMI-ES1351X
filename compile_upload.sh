arduino-cli compile --fqbn esp32:esp32:esp32 .
arduino-cli upload -p /dev/ttyUSB0 --fqbn esp32:esp32:esp32
if [ -n "$1" ]; then
    arduino-cli monitor -p /dev/ttyUSB0 -c baudrate=115200
fi
