#!/bin/sh
# Chạy trên PC (cần g++): biên dịch kiểm tra toàn bộ nguồn bằng stub Arduino/FreeRTOS,
# rồi chạy test logic của Console, Pong, lưu cài đặt, cuộn menu.
set -e
cd "$(dirname "$0")/.."
CXX="g++ -std=gnu++11 -Wall -Wextra -Wpedantic -g -Isrc -Ihost_test/stubs"
CORE="src/core/console.cpp src/core/storage.cpp"

echo "== kiểm tra cú pháp toàn bộ firmware (stub) =="
for f in src/*.cpp src/core/*.cpp src/games/*.cpp; do $CXX -fsyntax-only "$f"; done

echo "== test logic =="
$CXX host_test/test_console.cpp $CORE src/core/registry.cpp src/games/pong.cpp -o /tmp/esp8bit_test_console
$CXX host_test/test_scale.cpp $CORE -o /tmp/esp8bit_test_scale
/tmp/esp8bit_test_console | grep -E "FAIL|kiểm tra"
/tmp/esp8bit_test_scale   | grep -E "FAIL|kiểm tra"
echo "Xem hình ASCII của các màn hình:  /tmp/esp8bit_test_console | less"
