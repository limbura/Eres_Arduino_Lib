// Протокол связи поверх аппаратного RF24

#pragma once

#include "SimpleSerialPrint.h"

// Количество допустимых адресов
#define ADDRESS_LENGTH 50

// Номер трубы для чтения мастер-устройства (которая должна быть открыта на чтение мастером по адресу мастера)
#define MASTER_READING_PIPE_NUMBER 1

// Адрес мастер-устройства
#define MASTER_DEVICE_ID 0

// Адреса труб (пятибайтные), каждое слейв-устройство слушает одну трубу с адресом, однозначно закрепленным за ним
/* Диапазоны:
00 - мастер
01-04 - пульты (4шт)
05-14 - включаторы (15шт)
15-19 - аудио (5шт)
20-29 - датчики (10шт)
30-34 - RGB (5шт)
35-39 - пока свободны (5шт)
40-49 - комбинированные модули (умные лампы) (10шт)
*/
const byte address[ADDRESS_LENGTH][5] = {
{0x78,0x87,0x78,0x87,0x78}, // 0
{0x78,0x87,0x78,0x87,0xCE}, // 1
{0x78,0x87,0x78,0xCC,0xCE}, // 2
{0x78,0x87,0xBD,0xCC,0xCE}, // 3
{0x78,0x43,0xBD,0xCC,0xCE}, // 4
{0x65,0x42,0x78,0x87,0x78}, // 5
{0xCE,0x87,0x78,0xDB,0x78}, // 6
{0x78,0xA8,0x78,0xEA,0x78}, // 7
{0x78,0x53,0x78,0x48,0x78}, // 8
{0xAD,0x87,0xEA,0x87,0x78}, // 9
{0x89,0x87,0x78,0x73,0x78}, // 10
{0x7A,0x87,0x76,0x8B,0x78}, // 11
{0xA9,0x87,0x98,0x87,0x26}, // 12
{0x7A,0x8B,0x78,0x87,0x7C}, // 13
{0xC8,0x87,0xD8,0xE7,0x78}, // 14
{0xCA,0xCB,0x7C,0x8D,0x78}, // 15
{0x78,0x9A,0x97,0x68,0x6C}, // 16
{0xE4,0x87,0xD6,0x9A,0x78}, // 17
{0xBC,0xBD,0xA8,0x57,0x78}, // 18
{0x4B,0xE8,0x76,0x98,0x89}, // 19
{0x64,0x2C,0x21,0x14,0x97}, // 20
{0x16,0x0A,0xB2,0x1D,0xBC}, // 21
{0x59,0xD2,0xAE,0xCE,0x8A}, // 22
{0x16,0x2B,0x23,0x1C,0x04}, // 23
{0x64,0xD0,0xB3,0x57,0x7F}, // 24
{0x16,0x59,0x1E,0x94,0xC6}, // 25
{0xC5,0x49,0x91,0xCE,0x64}, // 26
{0xEB,0x31,0xA6,0x7C,0x94}, // 27
{0xFD,0x54,0x32,0xB0,0xAE}, // 28
{0xEA,0xB2,0x27,0xF1,0xFB}, // 29
{0x9B,0x7B,0x4F,0x24,0xE7}, // 30
{0x78,0xCD,0xBA,0xA6,0x72}, // 31
{0xE6,0x4B,0xD5,0xC5,0x92}, // 32
{0xF5,0xE1,0x76,0x1C,0x74}, // 33
{0x12,0xC7,0x38,0xA8,0x9C}, // 34
{0x98,0xB4,0xCB,0xE9,0x1E}, // 35
{0xC8,0x9F,0xFC,0xDC,0x94}, // 36
{0x4A,0xA5,0xB6,0x75,0x41}, // 37
{0xBE,0xE7,0x67,0x79,0xDA}, // 38
{0xC5,0xA5,0xB9,0x1A,0x71}, // 39
{0xC5,0xB1,0xB5,0x5B,0x61}, // 40
{0xC5,0x25,0x43,0x49,0x66}, // 41
{0xC5,0x36,0x32,0x5B,0x29}, // 42
{0xC5,0x11,0x16,0x3E,0xB4}, // 43
{0xC5,0xB8,0x78,0x2D,0x3E}, // 44
{0xC5,0x34,0xA9,0x31,0xBB}, // 45
{0xC5,0x64,0x65,0x64,0xAA}, // 46
{0xC5,0x74,0x44,0xB5,0xAB}, // 47
{0xC5,0xD4,0x27,0x12,0xB2}, // 48
{0xB5,0x77,0x14,0x86,0xAA}, // 49
};

// Наполнение телеграмм

// Тип телеграммы (бывший подтип). Занимает 4 бита, макс значение 15. 0 если это тип телеграммы по умолчанию для модуля
// Значение для разных модулей которые точно не могут пересекаться - дублируются
enum class TelType : byte {
  Reply =             1,    // Это ответ от слейва
	AudioPlayTrack = 		2,		// Команда воспроизведения трека в папке (flags - loop или once)
	AudioLoopFolder = 	3,		// Команда воспроизведения папки по кругу
	AudioRandomAll = 		4,		// Постоянное воспроизведение всего на карте памяти в случайном порядке
	AudioLoopAll = 			5,		// Постоянное воспроизведение всего на карте памяти по кругу подряд
	AudioStop =				 	6,		// Команда остановки воспроизведения
	AudioPause = 				7,		// Команда паузы воспроизведения
	AudioPlay = 				8,		// Команда продолжения воспроизведения после паузы
	AudioAdvertise = 		9,		// Команда прерывания воспроизведения коротким файлом в SD:/ADVERT/ (файлы должны состоять из 4 цифр: 0001-3000.mp3)
	AudioSetVolume = 		10,		// Команда установки громкости (допустимые значения 1-30)
  CombinedSetMode =   2,    // Команда установки режима автоматики комбинированного модуля
  // SetChannel =				  'C',		// Настройка канала удаленного устройства
	// SetId =							'I',		// Настройка адреса удаленного устройства
	// SetSensType =				'S',		// Настройка типа сигнала датчика удаленного устройства
	// SetSensRespNumb =		'r',		// Настройка мин кол-ва ACK сообщений о сработке датчика
	// SetSensDelay =			  'D',		// Настройка задержки антидребезга датчика в мс удаленного устройства
	// SetMode =						'M',		// Настройка режима комбинированного удаленного устройства
	// SetCombOnOffDelay =	'O',		// Настройка задержки в сек вкл/выкл нагрузки комбинированного удаленного устройства в автономном режиме
  Settings =          15,    // Команда настройки параметров устройства
  Null =              0
};

// Флаги (flag) в телеграммах. Занимает 4 бита, макс значение 15
enum class TelFlag : byte {
	AudioStatePlaying =	1,		// Состояние воспроизведения - воспроизводится
	AudioStateStopped = 2,		// Состояние воспроизведения - остановлено
	AudioOnce = 				3,		// Воспроизводить однократно
	AudioLoop = 				4,		// Воспроизводить на повторе
	Error = 						5,		// Ошибка при выполнении команды
	NotAvailable = 			6,		// Команда не поддерживается
  Success =           7,    // Команда выполнена успешно
  Null =              0
};

// Структура сообщения
struct Telegram
{
  public:
    TelType type = TelType::Null;           // Тип телеграммы. Занимает 4 бита, макс значение 16
    TelFlag flag = TelFlag::Null;	          // Дополнительные флаги в зависимости от типа и подтипа телеграммы. Занимает 4 бита, макс значение 16
    byte data = 0;                          // Данные в зависимости от типа и подтипа телеграммы. Занимает 8 бит
    byte data1 = 0;                         // Дополнительные данные, используемые только некоторыми устройствами. Занимает 8 бит
    byte data2 = 0;                         // Дополнительные данные, используемые только некоторыми устройствами.Занимает 8 бит. Для некоторых здесь ID сообщения, используемое для отличия нового сообщения от повторов старого. RGB модули используют для установки синего
    // Сравнение телеграмм (равно)
    bool operator==(const Telegram &rightOperand) {
      return ((type == rightOperand.type)
        && (flag == rightOperand.flag)
        && (data == rightOperand.data)
        && (data1 == rightOperand.data1)
        && (data2 == rightOperand.data2));
    }
    // Сравнение телеграмм (не равно)
    bool operator!=(const Telegram &rightOperand) {
      return !(*this == rightOperand);
    }
    // Запись одной телеграммы в другую
    void operator=(const Telegram &rightOperand) {
      type = rightOperand.type;
      flag = rightOperand.flag;
      data = rightOperand.data;
      data1 = rightOperand.data1;
      data2 = rightOperand.data2;
    }
    // Запись в телеграмму 0
    void operator=(const int &rightOperand) {
      if (rightOperand == 0) {
        type = TelType::Null;
        flag = TelFlag::Null;
        data = 0;
        data1 = 0;
        data2 = 0;
      } else PRINTL("Ош.#C1"); //С1 - Communication.h №1
    }
};

// Упаковка Telergam в которой не используется data1 и data2. Возвращает 2 байта
unsigned int CompressSimpleTelegram(const Telegram telegram) {
  // Порядок байтов в uint: typeFlag, data
	if (!(telegram.data1 == 0 && telegram.data2 == 0)) {
		PRINTL("Ош.#C2"); //C2 - ommunication.h №2
	}
	byte _type = (byte)telegram.type << 4;		        // Сдвинуть 4 бита type на старшие разряды
	byte _flag = (byte)telegram.flag & 0b00001111;	  // Обнулить 4 старших бита flag на случай если там что-то есть
	byte _typeFlag = _type | _flag;                   // Сформировать байт для типа и флага: 4 старших бита в нем type, 4 младших flag
  unsigned int _result = static_cast<unsigned int>(_typeFlag) << 8;             // Сдвинуть байт типа и флага на старшие 8 разрядов uint
  _result = _result | static_cast<unsigned int>(telegram.data);                 // Добавить на место младшего байта значение data
  return _result;
}

// Упаковка Telergam в которой используется data1 и data2. Возвращает 4 байта. 
unsigned long CompressFullTelegram(const Telegram telegram) {
  // Порядок байтов в ulong: data2, data1, typeFlag, data
	byte _type = (byte)telegram.type << 4;		                                        // Сдвинуть 4 бита type на старшие разряды
	byte _flag = (byte)telegram.flag & 0b00001111;	                                  // Обнулить 4 старших бита flag на случай если там что-то есть
	byte _typeFlag = _type | _flag;                                                   // Сформировать байт для типа и флага: 4 старших бита в нем type, 4 младших flag
  unsigned long _result = static_cast<unsigned long>(_typeFlag) << 8;               // Сдвинуть байт типа и флага на 8 разрядов
	_result = _result | static_cast<unsigned long>(telegram.data);                    // Добавить на место младшего байта значение data
	_result = _result | (static_cast<unsigned long>(telegram.data1) << 16);           // Добавить на место старшего байта значение data1
	_result = _result | (static_cast<unsigned long>(telegram.data2) << 24);           // Добавить на место второго байта значение data2
  return _result;
}

// Распаковка Telegram в которой не используется data1 и data2
Telegram DecompressSimpleTelegram(const unsigned int compressedTelegram) {
  // Порядок байтов в uint: typeFlag, data
  byte _type = (compressedTelegram >> 12) & 0xFF;     // Получить type: взять старшие 4 бита uint
  byte _flag = (compressedTelegram >> 8) & 0xFF;      // Получить старший байт uint
  _flag = _flag & 0b00001111;                         // Получить flag: обнулить старшие 4 бита старшего байта uint
  byte _data = compressedTelegram & 0xFF;             // Получить data: обнулить старший байт uint
  Telegram _telegram;
  _telegram.type = (TelType)_type;
  _telegram.flag = (TelFlag)_flag;
  _telegram.data = _data;
  _telegram.data1 = 0;
  _telegram.data2 = 0;
  return _telegram;
}

// Распаковка Telegram в которой используется data1 и data2
Telegram DecompressFullTelegram(const unsigned long compressedTelegram) {
  // Порядок байтов в ulong: data2, data1, typeFlag, data
  byte _type = (compressedTelegram >> 12) & 0xFF;     // Сдвинуть на младшие старшие 4 бита второго байта ulong
  _type = _type & 0b00001111;                         // Получить type: обнулить старшие 4 бита
  byte _flag = (compressedTelegram >> 8) & 0xFF;      // Сдвинуть на младшие младшие 4 бита второго байта ulong
  _flag = _flag & 0b00001111;                         // Получить flag: обнулить старшие 4 бита
  byte _data = compressedTelegram & 0xFF;             // Получить data: обнулить все байты ulong кроме младшего
  byte _data1 = (compressedTelegram >> 16) & 0xFF;    // Получить data1: взять старший байт ulong
  byte _data2 = (compressedTelegram >> 24) & 0xFF;    // Получить data2: взять третий байт ulong
  Telegram _telegram;
  _telegram.type = (TelType)_type;
  _telegram.flag = (TelFlag)_flag;
  _telegram.data = _data;
  _telegram.data1 = _data1;
  _telegram.data2 = _data2;
  return _telegram;
}