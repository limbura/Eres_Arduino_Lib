// Общие элементы кода для всех модулей

#pragma once

#include <buildTime.h>			// Вывод даты-времени компиляции
#include <RF24.h>				// Работа с радиомодулем
#include <Watchdog.h>			// Сторожевой таймер
#include <EEPROM.h>				// Энергонезависимая память
#include <CommonVarsDefines.h>	// Общие для всех модулей переменные, макросы и настройки
#include <Communication.h>		// Протокол связи поверх аппаратного RF24
#include <TonTimer.h>			// Таймер
#include <ConfViaSerial.h>		// Командная строка настройки и диагностики

// Инициализация Serial для отладки
void SerialInit(const char deviceTypeName[]) {
	// Вотчдог 8c на случай записания при запуске об-ия
	if (!watchdogDisabled) {
		watchdog.enable(Watchdog::TIMEOUT_8S);
	}
	// Serial для отладки
	Serial.begin(SERIAL_SPEED);
	Serial.println();
	Serial.println(F("------------------------------------------------------------------------------------------------------------------------"));
	Serial.println(F("Система автоматизации спецэффектов для ролевых игр."));
	Serial.println(F("(с) МГ НОЧНАЯ СТРАЖА и ДМИТРИЙ *ЕРЕСЬ* ЕРИСОВ, 2023-2026гг."));
	Serial.println(deviceTypeName);
	Serial.print(F("Дата компиляции: "));
	Serial.print(BUILD_YEAR);
	Serial.print(".");
	Serial.print(BUILD_MONTH);
	Serial.print(".");
	Serial.print(BUILD_DAY);
	Serial.print(" ");
	Serial.print(BUILD_HOUR);
	Serial.print(":");
	Serial.print(BUILD_MIN);
	Serial.print(":");
	Serial.println(BUILD_SEC);
	Serial.println();
	Serial.println(F("ЗАПУСК УСТРОЙСТВА..."));
	Serial.println();	
}

// Инициализация аппаратного обеспечения
void OtherInit(int pinRunLed, 
				int pinLinkLed, 
				int pinRadioCE, 
				int pinRadioCS, 
				byte &deviceID, 
				byte &deviceChannel) {
	
	// Конфигурация пинов
	pinMode(pinRunLed, OUTPUT);
	pinMode(pinLinkLed, OUTPUT);
	digitalWrite(pinRunLed, false);
	digitalWrite(pinLinkLed, false);
	
	Serial.println(F("Чтение EEPROM..."));
	
	// Чтение адреса устройства из EEPROM
	byte _tmpByte;
	_tmpByte = EEPROM.read(EepromAddr::deviceId);
	#ifndef SIMPLE_CONF
		PGM_P incorrectValue = PSTR(": недопустимое значение. Сброс на значение по-умолчанию.");
	#endif
	if (_tmpByte > (ADDRESS_LENGTH - 1)) {
		#ifndef SIMPLE_CONF
			PRINT("Адрес устройства");
			FPRINTL(incorrectValue);
		#endif
		EEPROM.update(EepromAddr::deviceId, deviceID);
	} else {
		deviceID = _tmpByte;
	}
	Serial.print(F("Адрес устройства: "));
	Serial.println(deviceID);

	// Чтение частотного канала из EEPROM
	_tmpByte = EEPROM.read(EepromAddr::deviceChannel);
	if (_tmpByte > 125) {
		#ifndef SIMPLE_CONF
			PRINT("Частотный канал");
			FPRINTL(incorrectValue);
		#endif
		EEPROM.update(EepromAddr::deviceChannel, deviceChannel);
	} else {
		deviceChannel = _tmpByte;
	}
	Serial.print(F("Частотный канал: "));
	Serial.println(deviceChannel);

	// Чтение настройки watchdog
	_tmpByte = EEPROM.read(EepromAddr::watchdogDisabled);
	if (_tmpByte > 1) {
		#ifndef SIMPLE_CONF
			PRINT("Настройка watchdog");
			FPRINTL(incorrectValue);
		#endif
		EEPROM.update(EepromAddr::watchdogDisabled, (byte)watchdogDisabled);
	} else {
		watchdogDisabled = (_tmpByte == 1);
	}
	Serial.print(F("Watchdog: "));
	if (!watchdogDisabled) {
		Serial.println(F("включен."));
	}
	else {
		Serial.println(F("выключен."));
	}
	
	#ifdef MODULE_WITH_SENSOR
		// Чтение типа сигнала датчика из EEPROM
		_tmpByte = EEPROM.read(EepromAddr::sensorType);
		if (_tmpByte > 1) {
			#ifndef SIMPLE_CONF
				PRINT("Тип сигнала датчика");
			FPRINTL(incorrectValue);
			#endif
			EEPROM.update(EepromAddr::sensorType, sensorTypeNc);
		} else {
			sensorTypeNc = _tmpByte;
		}
		Serial.print(F("Тип сигнала датчика: "));
		if (sensorTypeNc) {
			Serial.println(F("НЗ."));
		}
		else {
			Serial.println(F("НР."));
		}

		// Чтение количества ответов из EEPROM
		_tmpByte = EEPROM.read(EepromAddr::sensorRespNumber);
		if (_tmpByte == 0) {
			#ifndef SIMPLE_CONF
				PRINT("Число ответов о сработке датчика");
				FPRINTL(incorrectValue);
			#endif
			EEPROM.update(EepromAddr::sensorRespNumber, responsesNumber);
		} else {
			responsesNumber = _tmpByte;
		}
		Serial.print(F("Число ответов о сработке датчика (шт.): "));
		PRINTL_DATA(responsesNumber);

		// Чтение задержки антидребезга из EEPROM
		int _tmpInt = 0;
		EEPROM.get(EepromAddr::sensorDelay,_tmpInt);
		if (_tmpInt <= 0) {
			#ifndef SIMPLE_CONF
				PRINT("Задержка антидребезга датчика");
			FPRINTL(incorrectValue);
			#endif
			EEPROM.put(EepromAddr::sensorDelay, debounceDelay);
		} else {
			debounceDelay = _tmpInt;
		}
		Serial.print(F("Задержка антидребезга датчика (мс.): "));
		PRINTL_DATA(debounceDelay);
	#endif

	#ifdef COMBINED_MODULE
		// Чтение режима из EEPROM
		_tmpByte = EEPROM.read(EepromAddr::combinedModuleMode);
		if (_tmpByte < Mode::Mode::online || _tmpByte > Mode::Mode::off) {
			#ifndef SIMPLE_CONF
				PRINT("Режим работы");
				FPRINTL(incorrectValue);
			#endif
			EEPROM.update(EepromAddr::combinedModuleMode, (byte)mode);
		} else mode = (Mode::Mode)_tmpByte;
		Serial.print(F("Режим работы: "));
		switch (mode) {
		case Mode::online:
			PRINTL("в составе системы.");
			break;
		case Mode::offlineOn:
			PRINTL("автономный: вкл по датчику.");
			break;
		case Mode::offlineOff:
			PRINTL("автономный: выкл по датчику.");
			break;
		case Mode::offlineSwitch:
			PRINTL("автономный: перекл по датчику.");
			break;
		case Mode::off:
			PRINTL("ручной.");
			break;
		}

		// Чтение задержки включения/отключения для режимов offlineOn / offlineOff из EEPROM
		word _tmpWord = 0;
		EEPROM.get(EepromAddr::combinedModuleOfflineOnOffDelay,_tmpWord);
		if (_tmpWord < 1) {
			#ifndef SIMPLE_CONF
				PRINT("Задержка вкл/выкл");
				FPRINTL(incorrectValue);
			#endif
			EEPROM.put(EepromAddr::combinedModuleOfflineOnOffDelay, offlineOnOffDelay);
		} 
		else offlineOnOffDelay = _tmpWord;
		PRINT("Задержка вкл/выкл (для автономных режимов) (сек.): ");
		PRINTL_DATA(offlineOnOffDelay);

		// Чтение скорости мигания в режиме offlineFlash из EEPROM
		_tmpWord = 0;
		EEPROM.get(EepromAddr::combinedModuleOfflineFlashTime,_tmpWord);
		if (_tmpWord < 1) {
			#ifndef SIMPLE_CONF
				PRINT("Задержка вкл/выкл");
				FPRINTL(incorrectValue);
			#endif
			EEPROM.put(EepromAddr::combinedModuleOfflineOnOffDelay, offlineFlashTime);
		} 
		else offlineFlashTime = _tmpWord;
		PRINT("Время мигания (для автономных режимов) (мс.): ");
		PRINTL_DATA(offlineFlashTime);
	#endif

	#ifdef AUDIO_MODULE
		// Чтение громкости
		_tmpByte = EEPROM.read(EepromAddr::audioModuleVolume);
		if ((_tmpByte > MAX_VOLUME) || (_tmpByte < 1)) {
			#ifndef SIMPLE_CONF
				PRINT("Громкость");
				FPRINTL(incorrectValue);
			#endif
			EEPROM.update(EepromAddr::audioModuleVolume, (byte)MAX_VOLUME);
		}
		else volume = _tmpByte;
		Serial.print(F("Громкость: "));
		PRINT_DATA(volume);
		PRINT(" (из ");
		PRINT_DATA(MAX_VOLUME);
		PRINTL(")");
	#endif

	ENTER;

	// RF24
	Serial.println(F("Инициализация RF24..."));
	while (!radio.begin(pinRadioCE, pinRadioCS)) {                         	// Запуск RF24
		Serial.println(F("Ошибка: RF24 не отвечает."));
		Serial.println(F("Пробую снова через секунду..."));
		ENTER;
		delay(1000);
	}
	Serial.println();

	radio.setChannel(deviceChannel);              // Установить частотный канал
	radio.setAutoAck(true);						  // Автоматическое подтверждение включено
	radio.setDataRate(RF24_250KBPS);              // Скорость передачи данных
	radio.setRetries(5,5);                        // Задержка, число попыток достучаться до адресата
	// delay :	How long to wait between each retry, in multiples of 250 us. The minumum of 0 means 250 us, and the maximum of 15 means 4000 us. The default value of 5 means 1500us (5 * 250 + 250).
	// count :	How many retries before giving up. The default/maximum is 15. Use 0 to disable the auto-retry feature all together.
	radio.enableDynamicPayloads();                // Динамическая длина сообщений вроде бы необходима для работы ACKPayloads
	radio.enableAckPayload();                     // Включить телеметрию в ACK-сообщениях
	radio.setPALevel(RF24_PA_MAX);                // MAAAXIMUM POOOOOOWER!!
	if (deviceID != 0) {
		// Для слейва
		radio.openReadingPipe(1, address[deviceID]);  							// Открыть трубу 1 для чтения по адресу этого deviceID
		radio.startListening();                       							// Перевести RF24 в режим приема
	}
	else {
		// Для мастера
		radio.openReadingPipe(MASTER_READING_PIPE_NUMBER, address[deviceID]);   // Открыть трубу 1 для чтения по адресу мастера (этого устройства), в нее будут приходить ACK Payloads
		radio.stopListening();                                                  // Перевести RF24 в режим передачи
	}

	// Вотчдог 1c
	if (!watchdogDisabled) {
		watchdog.enable(Watchdog::TIMEOUT_2S);
	}

	Serial.println(F("ЗАПУСК УСПЕШЕН\nКоманды командной строки: см. документацию."));
	Serial.println();
	//Serial.print(F(" > "));
	digitalWrite(pinRunLed, true);
}

// Инициалиазация общего оборудования при запуске (функция для вызова в большинстве случаев)
// Разбиение на две функции нужно чтобы между ними можно было вставить инициализацию уникального оборудования модуля, требующего вывода в отладочный интерфейс
void CommonHardwareInit(const char deviceTypeName[], 
						int pinRunLed, 
						int pinLinkLed,
						int pinRadioCE, 
						int pinRadioCS, 
						byte &deviceID, 
						byte &deviceChannel) {
	// Serial для отладки
	SerialInit(deviceTypeName);	
	// Общее аппаратное обеспечение
	OtherInit(pinRunLed,pinLinkLed,pinRadioCE,pinRadioCS,deviceID,deviceChannel);
}

// Вывод в отладочный интерфейс содержимое telegram
void PrintTelegramToSerial(Telegram &telegram) {
	// Serial.print(F("type = "));
    // Serial.println((char)telegram.type);
    Serial.print(F("type = "));
    Serial.println((byte)telegram.type);
    Serial.print(F("flag = "));
    Serial.println((byte)telegram.flag);
    Serial.print(F("data = "));
    Serial.println(telegram.data);
    //Serial.println();
	Serial.print(F("data1 = "));
    Serial.println(telegram.data1);
    //Serial.println();
	Serial.print(F("data2 = "));
    Serial.println(telegram.data2);
    Serial.println();
}

// Управление светодиодом связи
void LinkLedControl(int pinLinkLed) {
	// Включение
	if (linkOk) {
		digitalWrite(pinLinkLed, true);
	}
	// Отключение
	static TonTimer linkLedOffTimer;
	linkLedOffTimer.Parameters(!linkOk,LINK_LED_OFF_DELAY,TimeFormat::Seconds);
	if (linkLedOffTimer.Q()) {
		digitalWrite(pinLinkLed, false);
	}
}

// Общий код для главного цикла для всех модулей, возвращает спец команду от ConfViaSerial полученную из командной строки (длина не более SPECIAL_CMD_MAX_LENGTH)
su::Text CommonMainLoop(int pinLinkLed, bool rebootCondition, float rebootTimeout) {
	// Управление светодиодом связи
	LinkLedControl(pinLinkLed);
	// Настройка и диагностика устройства через отладочный интерфейс
	static bool rebootCmd = false;
	su::Text _cmd = ConfViaSerial(rebootCmd);
	// Сброс вотчдог
	static TonTimer rebootTimer;
	rebootTimer.Parameters(rebootCondition,rebootTimeout,TimeFormat::Seconds);
	static bool sendInfoMessage = false;
	if ((!rebootTimer.Q() || watchdogDisabled) && !rebootCmd) {
		watchdog.reset();
	}
	else if (!sendInfoMessage) {
		sendInfoMessage = true;
		PGM_P divider = PSTR("------------------------------------");
		Serial.println();
		FPRINTL(divider);
		Serial.println(F("ВЫПОЛНЯЕТСЯ НАМЕРЕННАЯ ПЕРЕЗАГРУЗКА!"));
		FPRINTL(divider);
	}
	return _cmd;
}