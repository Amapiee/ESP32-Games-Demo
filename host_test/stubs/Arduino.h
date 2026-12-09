#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define PROGMEM
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
inline int digitalRead(int) { return HIGH; }
inline int analogRead(int) { return 2048; }
inline void analogReadResolution(int) {}
class Print {
public:
    virtual ~Print() {}
    virtual size_t write(uint8_t c) = 0;
    size_t print(const char *s) { size_t n = 0; while (*s) n += write(static_cast<uint8_t>(*s++)); return n; }
    size_t print(int v) { char b[16]; snprintf(b, sizeof b, "%d", v); return print(b); }
    size_t println(const char *s) { size_t n = print(s); n += write('\n'); return n; }
};
struct HardwareSerial { void begin(int) {} void println(const char *) {} };
static HardwareSerial Serial __attribute__((unused));
