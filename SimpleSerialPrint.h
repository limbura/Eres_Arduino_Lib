// Макросы для выводы в Serial. После них в коде ставить ;

#pragma once

#include <Arduino.h>

#ifdef ARDUINO_ARCH_AVR
    // Только для архитектуры AVR - для поддержки __FlashStringHelper
    #include <avr/pgmspace.h>
#endif

// Строки из оперативной памяти
#define NF_PRINT(text) 					Serial.print(text)
#define NF_PRINTL(text) 				Serial.println(text)

// Строки сразу размещаемые в PROGMEM
#ifdef ARDUINO_ARCH_AVR
	// Только для архитектуры AVR
	// Важно! Наличие F() ломал IntelliSense в VSCode, после вызова этих двух макросов IS переставал анализировать код!
	#define PRINT(text) 				Serial.print(F(text))
	#define PRINTL(text) 				Serial.println(F(text))
#else
	// Для ESP32 (F() не имеет смысла так как строки всегда итак размещены во FLASH)
	#define PRINT(text) 				NF_PRINT(text)
	#define PRINTL(text) 				NF_PRINTL(text)
#endif
#define ENTER 							Serial.println()
#define PRINT_DATA(data) 				Serial.print(data)
#define PRINTL_DATA(data) 				Serial.println(data)

// Строки, предварительно размещенные в PROGMEM
#ifdef ARDUINO_ARCH_AVR
    // Только для архитектуры AVR
    #define FPSTR(pstr) 				(const __FlashStringHelper*)(pstr)  // Преобразование строки к __FlashStringHelper
    #define FPRINT(string_in_progmem) 	Serial.print(FPSTR(string_in_progmem))
    #define FPRINTL(string_in_progmem) 	Serial.println(FPSTR(string_in_progmem))
#endif

// Несколько строк/переменных размещенных в оперативной памяти (в одну строчку, после последней переход на новую строку)
#define PRINTL2(x,y)					Serial.print(x); Serial.println(y)
#define PRINTL3(x,y,z)					Serial.print(x); Serial.print(y); Serial.println(z)
#define PRINTL4(x,y,z,q)				Serial.print(x); Serial.print(y); Serial.print(z); Serial.println(q)