// Подключение общих для всех модулей библиотек

#pragma once

#include <StringUtils.h>                // Оптимальная работа со строками
#include <buildTime.h>					// Вывод и парсинг даты-времени компиляции
#include <RF24.h>						// RF24
#include <BitOperations.h>				// Операции с битами
#include <SimpleSerialPrint.h>			// Макросы быстрого вывода информации в Serial
#include <Communication.h>				// Протокол связи поверх аппаратного RF24
#include <EEPROM.h>						// EEPROM
#include <Watchdog.h>					// Вотчдог
#include <TonTimer.h>					// Таймер
#include <CommonVarsDefines.h>			// Общие для всех устройств глобальные переменные, макросы, настройки
#include <CommonLibrary.h>				// Общие для всех устройств функции
#include <ConfViaSerial.h>				// Работа меню настроек через Serial