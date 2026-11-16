// Общие для всех модулей переменные, макросы, настройки

#pragma once

#include <RF24.h>
#include <Communication.h>
#include <Watchdog.h>

#define SERIAL_SPEED 9600							// Скорость общения по Serial с компом
#define LINK_LED_OFF_DELAY 1.0						// Время в секундах задержки отключения синего светодиода связи при пропаже связи
//#define SERIAL_CNTRL_CMD_MAX_LENGTH 30			// Макс размер команды управления от командной строки в режиме управления
#define SERIAL_CMD_MAX_LENGTH 40					// Макс размер команды полученной по Serial
#define SERIAL_CMD_MAX_COUNT 5						// Макс кол-во команд/аргументов в команде полученной по Serial
#define SERIAL_CMD_DIVIDER ' '						// Разделитель команды и аргументов в команде по Serail

// Адреса энергонезависимых настроек в EEPROM
namespace EepromAddr {
    enum EepromAddr {
        deviceChannel = 0,                          // byte, 1 byte. Частотный диапазон
        deviceId = 1,                               // byte, 1 byte. Адрес устройства
        sensorType = 2,                             // byte, 1 byte. Тип сигнала датчика. 1 = НЗ(NC), 0 = НР(NO)
        sensorRespNumber = 3,                       // byte, 1 byte. Число ACK сообщений о сработке датчика
        watchdogDisabled = 4,                       // bool, 1 byte. TRUE = сторожевой таймер отключен (для старого загрузчика)
        sensorDelay = 5,                            // word, 2 bytes. Задержка в мс таймера антидребезга модуля датчиков
        combinedModuleMode = 7,                     // byte, 1 byte. Режим работы комбинированного модуля (см. enum Mode)
        combinedModuleOfflineOnOffDelay = 8,        // word, 2 bytes. Задержка в сек включения/отключения нагрузки после срабатывания датчика в оффлайн режиме комбинированного модуля
        audioModuleVolume = 10,                     // byte, 1 byte. Громкость аудио модуля
        relayState = 11,                            // bool, 1 byte. Состояние реле (включено/выключено)
        combinedModuleOfflineFlashTime = 12,        // word, 2 bytes. Скорость мигания комбинированного модуля в режиме offlineFlash (мс, от 1 до 65535)
        // Следующий свободный адрес = 14
    };
}

// Глобальные переменные

Watchdog watchdog;                                  // Вотчдог
RF24 radio;             							// Радиомодуль RF24
Telegram telegram;                                  // Сообщение по радиосвязи
bool linkOk = false;                                // Связь с мастер-модулем есть (модуль получает допустимые команды от мастер-модуля), для мастера - связь со всеми устройствами есть
bool debugInfoToSerial = false;                    	// Вывод отладочной информации в serial
bool watchdogDisabled = false;                      // Вотчдог отключен (старый загрузчик)

namespace SerialCmdMode {
    enum SerialCmdMode : byte {                     // Режим работы командной строки. Меняется командой cmdMode
        confDevice = 0,                             // Режим настройки устройства (адрес, канал, др. параметры)
        confSystem = 1,                             // Режим настройки других устройств системы (их адреса, каналы, др. параметры) (только для MASTER)
        control = 2                                 // Режим управления (рабочий), используются команды, специфичные для текущего проекта
    };
}
SerialCmdMode::SerialCmdMode serialCmdMode = SerialCmdMode::confDevice;

#ifdef MODULE_WITH_SENSOR
    bool sensorTypeNc = false;						// Тип сигнала датчика. 1 = НЗ(NC), 0 = НР(NO)
    byte responsesNumber = 5;                       // Число ACK Payload в котором модуль сообщает мастеру о сработке для надежности доставки сообщения
    int debounceDelay = 1500;                       // Задержка таймера антидребезга датчика в мс
#endif

#if defined(COMBINED_MODULE) || defined(MASTER_MODULE)
    namespace Mode {
        // ВАЖНО! 0 всегда Unknown. Все числа всегда должны быть подряд, online всегда должен быть первым, а off последним
        // Новые режимы добавлять между ними, сдвигая нумерацию
        enum Mode : byte {                          // Режим работы автоматики комбинированного модуля
            unknown = 0,                            // Режим неизвестен (для инициализации переменных и для master когда нет связи)
            online = 1,                             // Работа в составе системы
            offlineOn = 2,                          // Автономная работа - команды управления по радио игнорируются, датчик включает в норме выключенную нагрузку, она снова выключается через время offlineOnOffDelay
            offlineOff = 3,                         // Автономная работа - команды управления по радио игнорируются, датчик выключает в норме включенную нагрузку, она снова включается через время offlineOnOffDelay
            offlineSwitch = 4,                      // Автономная работа - команды управления по радио игнорируются, датчик изменяет состояние нагрузки на противоположное
            offlineFlash = 5,                       // Автономная работа - команды управления по радио игнорируются, датчик мигает в норме выключенной нагрузкой в течении offlineOnOffDelay, после чего она выключается. Скорость мигания offlineFlashTime
            off = 6                                 // Работа без автоматики - реле по умолчанию включено, изменение состояния реле кнопкой
        };
    }
    Mode::Mode mode = Mode::offlineOn;
    word offlineOnOffDelay = 30;                    // Задержка в сек включения/отключения нагрузки после срабатывания датчика в режимах offlineOn / offlineOff
    word offlineFlashTime = 1000;                   // Скорость мигания в мс в режиме offlineFlash
#endif

#ifdef AUDIO_MODULE
    #define MAX_VOLUME 30                           // Самое большое допустимое значение громкости
    byte volume = MAX_VOLUME;                       // Текущая требуемая громкость
#endif