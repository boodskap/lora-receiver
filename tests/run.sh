#!/bin/sh
# Checks that need no hardware. Needs g++ and Node.js.
set -e
cd "$(dirname "$0")/.."
cmp protocol/sensor_link.h firmware/receiver/sensor_link.h
cmp protocol/sensor_link.h examples/new_sensor/sensor_link.h
cmp protocol/sensor_link.h examples/new_motor_unit/sensor_link.h
cmp protocol/order_link.h firmware/receiver/order_link.h
cmp protocol/order_link.h examples/new_motor_unit/order_link.h
cmp examples/new_sensor/sensor_node.h examples/new_motor_unit/sensor_node.h
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
g++ -std=c++11 -Wall -Wextra tests/test_sensor_link.cpp -o "$out/link"
g++ -std=c++17 -Wall -Wextra -Itests/fake_arduino tests/test_sensors.cpp -o "$out/sensors"
g++ -std=c++17 -Wall -Wextra tests/test_warner.cpp -o "$out/warner"
g++ -std=c++17 -Wall -Wextra tests/test_orders.cpp -o "$out/orders"
g++ -std=c++17 -Wall -Wextra tests/test_rules.cpp -o "$out/rules"
g++ -std=c++17 -Wall -Wextra tests/test_cloud_orders.cpp -o "$out/cloud"
g++ -std=c++17 -Wall -Wextra tests/test_guide.cpp -o "$out/guide"
g++ -std=c++17 -Wall -Wextra tests/test_asks.cpp -o "$out/asks"
"$out/link"
"$out/sensors"
"$out/warner"
"$out/orders"
"$out/rules"
"$out/cloud"
"$out/asks"
"$out/guide"
node tests/test_payload_formatter.js
