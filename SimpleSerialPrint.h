///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Макросы для вывода в Serial. После них в коде ставить ; //
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ОПИСАНИЕ:
// 
// ENTER 					- переход на новую строку
// 
// Варианты вывода одной строки / переменной:
// 
// NF_PRINT / NF_PRINTL 	- для служебного внутреннего использования, не для вызова извне. печать строки / переменной из оперативной памяти (NF - no F macro)
// PRINT / PRINTL 			- печать строки с ее размещением в PROGMEM для экономии оперативы (включает макрос F())
// PRINT_DATA / PRINTL_DATA - печать строки / переменной из оперативной памяти
// FPRINT / FPRINTL			- печать строки, предварительно размещенной в PROGMEM, имеет смысл для многократного вывода одной и той же строки
// 							- пример размещения строки заранее: PGM_P ololo = PSTR("блабла"); или так: const char ololo[] PROGMEM = "блабла";
// На ESP32 для всего использовать PRINT / PRINTL, т.к. разные варианты размещения не нужны - все строковые константы автоматически отправляются во FLASH.
//
// Варианты печати нескольких строк:
// 
// PRINTLX где X цифра		- печать в одну строчку нескольких строк / переменных, после последней переход на новую строку
//							- печатает через NF_PRINT / NF_PRINTL, для размещения в PROGMEM ставить F() самостоятельно!
// 
// Диагностический вывод:
// 
// Все те же макросы, но с префиксом DEBUG_1 / DEBUG_2
// Перед подключением SimpleSerialPrint.h определить #define ERES_LIB_LOG_LEVEL от 0 до 2, где 0 - нет отладочного вывода, 2 - самый подробный отладочный вывод
// DEBUG_X выполняет вывод, если ERES_LIB_LOG_LEVEL >= X

#pragma once

#include <Arduino.h>
#ifdef ARDUINO_ARCH_AVR
    #include <avr/pgmspace.h>			// Только для архитектуры AVR - для поддержки __FlashStringHelper
#endif

// Строки / переменные из оперативной памяти //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define NF_PRINT(...) 					Serial.print(__VA_ARGS__)
#define NF_PRINTL(...) 					Serial.println(__VA_ARGS__)

// Строки сразу размещаемые в PROGMEM /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#ifdef ARDUINO_ARCH_AVR
	// Только для архитектуры AVR
	// Важно! Наличие F() ломало IntelliSense в VSCode, после вызова этих двух макросов IS переставал анализировать код!
	#define PRINT(text) 				Serial.print(F(text))
	#define PRINTL(text) 				Serial.println(F(text))
#else
	// Для ESP32 (F() не имеет смысла так как строки всегда итак размещены во FLASH)
	#define PRINT(...) 					NF_PRINT(__VA_ARGS__)
	#define PRINTL(...) 				NF_PRINTL(__VA_ARGS__)
#endif
#define ENTER 							Serial.println()
#define PRINT_DATA(...) 				NF_PRINT(__VA_ARGS__)
#define PRINTL_DATA(...) 				NF_PRINTL(__VA_ARGS__)

// Строки, предварительно размещенные в PROGMEM ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#ifdef ARDUINO_ARCH_AVR
    // Только для архитектуры AVR
	#ifndef FPSTR
    	#define FPSTR(pstr) 			(const __FlashStringHelper*)(pstr)  // Преобразование строки к __FlashStringHelper
	#endif
    #define FPRINT(string_in_progmem) 	Serial.print(FPSTR(string_in_progmem))
    #define FPRINTL(string_in_progmem) 	Serial.println(FPSTR(string_in_progmem))
#else
	// Для других архитектур просто заменяется на обычный PRINT / PRINTL
	#define FPRINT(...) 				PRINT(__VA_ARGS__)
    #define FPRINTL(...) 				PRINTL(__VA_ARGS__)
#endif

// Несколько строк/переменных размещенных в оперативной памяти (в одну строчку, после последней переход на новую строку) ///////////////////////////////////////////////////////////////////////

#define PRINTL2(x,y)					do {NF_PRINT(x); NF_PRINTL(y);} while (false)
#define PRINTL3(x,y,z)					do {NF_PRINT(x); NF_PRINT(y); NF_PRINTL(z);} while (false)
#define PRINTL4(x,y,z,q)				do {NF_PRINT(x); NF_PRINT(y); NF_PRINT(z); NF_PRINTL(q);} while (false)

// Диагностический вывод по уровням ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#ifndef ERES_LIB_LOG_LEVEL
    #define ERES_LIB_LOG_LEVEL 2
#endif

#if ERES_LIB_LOG_LEVEL < 0 || ERES_LIB_LOG_LEVEL > 2
    #error "Необходимо определить макрос ERES_LIB_LOG_LEVEL от 0 до 2 до подключения SimpleSerialPrint.h"
#endif

// ДИАГНОСТИКА УРОВНЯ 1

#if ERES_LIB_LOG_LEVEL >= 1
	#define DEBUG_1_ENTER				ENTER
    #define DEBUG_1_PRINT(...)			PRINT(__VA_ARGS__)
    #define DEBUG_1_PRINTL(...)			PRINTL(__VA_ARGS__)
    #define DEBUG_1_FPRINT(...)     	FPRINT(__VA_ARGS__)
    #define DEBUG_1_FPRINTL(...)    	FPRINTL(__VA_ARGS__)
	#define DEBUG_1_PRINT_DATA(...)     PRINT_DATA(__VA_ARGS__)
	#define DEBUG_1_PRINTL_DATA(...)    PRINTL_DATA(__VA_ARGS__)
    #define DEBUG_1_PRINTL2(x,y)		PRINTL2(x,y)
    #define DEBUG_1_PRINTL3(x,y,z)		PRINTL3(x,y,z)
    #define DEBUG_1_PRINTL4(x,y,z,q)	PRINTL4(x,y,z,q)
#else
	#define DEBUG_1_ENTER				((void)0)
    #define DEBUG_1_PRINT(...)   		((void)0)
    #define DEBUG_1_PRINTL(...)  		((void)0)
    #define DEBUG_1_FPRINT(...)  		((void)0)
    #define DEBUG_1_FPRINTL(...) 		((void)0)
	#define DEBUG_1_PRINT_DATA(...)     ((void)0)
	#define DEBUG_1_PRINTL_DATA(...)    ((void)0)
    #define DEBUG_1_PRINTL2(x,y)		((void)0)
    #define DEBUG_1_PRINTL3(x,y,z)		((void)0)
    #define DEBUG_1_PRINTL4(x,y,z,q)	((void)0)
#endif

// ДИАГНОСТИКА УРОВНЯ 2

#if ERES_LIB_LOG_LEVEL >= 2
	#define DEBUG_2_ENTER				ENTER
    #define DEBUG_2_PRINT(...) 	        PRINT(__VA_ARGS__)
    #define DEBUG_2_PRINTL(...)         PRINTL(__VA_ARGS__)
    #define DEBUG_2_FPRINT(...)     	FPRINT(__VA_ARGS__)
    #define DEBUG_2_FPRINTL(...)    	FPRINTL(__VA_ARGS__)
	#define DEBUG_2_PRINT_DATA(...)     PRINT_DATA(__VA_ARGS__)
	#define DEBUG_2_PRINTL_DATA(...)    PRINTL_DATA(__VA_ARGS__)
    #define DEBUG_2_PRINTL2(x,y)		PRINTL2(x,y)
    #define DEBUG_2_PRINTL3(x,y,z)		PRINTL3(x,y,z)
    #define DEBUG_2_PRINTL4(x,y,z,q)	PRINTL4(x,y,z,q)
#else
	#define DEBUG_2_ENTER				((void)0)
    #define DEBUG_2_PRINT(...)   		((void)0)
    #define DEBUG_2_PRINTL(...)  		((void)0)
    #define DEBUG_2_FPRINT(...)  		((void)0)
    #define DEBUG_2_FPRINTL(...) 		((void)0)
	#define DEBUG_2_PRINT_DATA(...)     ((void)0)
	#define DEBUG_2_PRINTL_DATA(...)    ((void)0)
    #define DEBUG_2_PRINTL2(x,y)		((void)0)
    #define DEBUG_2_PRINTL3(x,y,z)		((void)0)
    #define DEBUG_2_PRINTL4(x,y,z,q)	((void)0)
#endif