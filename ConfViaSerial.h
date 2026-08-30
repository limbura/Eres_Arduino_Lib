// Функция настройки параметров модуля через serial с ПК

#pragma once

#include <AsyncStream.h>									// Асинхронное чтение из Serial
#include <RF24.h>											// Работа с радиомодулем
#include <EEPROM.h>											// Энергонезависимая память
#include <SimpleSerialPrint.h>								// Макросы для ускорения написания команд вывода в Serial
#include <CommonVarsDefines.h>								// Общие для всех модулей переменные, макросы и настройки
#include <Communication.h>									// Протокол связи поверх аппаратного RF24

using namespace su;											// su - StringUtils

// Команды настройки устройств
enum class ConfCommands : byte {
	Null = 0,
	SetAddress = 1,
	SetChannel = 2,
	SetSensorType = 10,
	SetSensorResp = 11,
	SetSensorDelay = 12,
	SetWatchdog = 30,
	SetMode = 40,
	SetModeOfflineDelay = 42,
	SetModeOfflineFlash = 43,
	DiagDebug = 50,
	DiagRadio = 51,
	Reboot = 60
};

// Структура команды настройки устройства
struct ConfCmd {
	ConfCommands cmd = ConfCommands::Null;
	word argument = 0;
};

// Объект для асинхронной работы с serial
AsyncStream<SERIAL_CMD_MAX_LENGTH> asyncSerial(&Serial, '\n');		// Конец команды - символ конца строки
// asyncSerial.setTimeout(100);										// Так можно задать таймаут в мс, но не здесь. По умолчанию 50

#ifndef SIMPLE_CONF
	void PrintHelpSetAddress() {
		PRINTL("set address <No>");
		PRINT("Задать адрес устройства. От 0 до ");
		PRINT_DATA(ADDRESS_LENGTH-1);
		PRINTL(" (включительно).");
		PRINTL("Адрес 0 - master-устройство.");
		ENTER;
	}
	void PrintHelpSetChannel() {
		PRINTL("set channel <No>");
		PRINTL("Задать частотный диапазон. От 0 до 125 (включительно).");
		ENTER;
	}
	#ifdef MODULE_WITH_SENSOR
		void PrintHelpSetSensorType() {
			PRINTL("set sensor type < NC / NO >");
			PRINTL("Задать тип датчика: нормально-открытый (НР, NO) или нормально-закрытый (НЗ, NC) контакт.");
			ENTER;
		}
		void PrintHelpSetSensorResponses() {
			PRINTL("set sensor responses <No>");
			PRINTL("Задать число ACK-Payload ответов о сработке. От 1 до 255 (включительно).");
			ENTER;
		}
		void PrintHelpSetSensorDelay() {
		PRINTL("set sensor delay <ms>");
		PRINTL("Задать задержку таймера антидребезга датчика. От 1 до 32767 мс.");
		ENTER;
	}
	#endif
	#ifdef COMBINED_MODULE
		PrintHelpSetModeOnline() {
			PRINTL("set mode online");
			PRINTL("Перейти в режим работы в составе системы.");
			ENTER;
		}
		PrintHelpSetModeOffline() {
			PRINTL("set mode offline < ON / OFF / SWITCH >");
			PRINTL("Перейти в автономный режим работы.");
			PRINTL("ON - со включением в норме выключенной нагрузки по датчику.");
			PRINTL("OFF - с выключением в норме включенной нагрузки по датчику.");
			PRINTL("SWITCH - с изменением состояния нагрузки на противоположное по датчику.");
			ENTER;
		}
		PrintHelpSetModeOff() {
			PRINTL("set mode off");
			PRINTL("Перейти в режим отключенной автоматики - нагрузка всегда включена.");
			ENTER;
		}
		PrintHelpSetDelay() {
			PRINTL("set delay <No>");
			PRINTL("Задать задержку восстановления состояния нагрузки в исходное после сработки датчика (для режимов offline ON, offline OFF).");
			PRINTL("От 1 до 65535 сек.");
			ENTER;
		}
	#endif
	void PrintHelpSetWatchdog() {
		PRINTL("set watchdog < ON / OFF >");
		PRINTL("Включить или выключить сторожевой таймер (для Old Bootloader).");
		ENTER;
	}
	void PrintHelpDiagDebug() {
		PRINTL("diag debug");
		PRINTL("Включает/выключает вывод служебной отладочной информации.");
		ENTER;
	}
	void PrintHelpDiagRadio() {
		PRINTL("diag radio");
		PRINTL("Выводит информацию и текущие параметры радиомодуля.");
	}
#endif

// Вывод в serial режима работы командной строки
void PrintSerialCmdMode() {
	PRINT("КОМАНДНАЯ СТРОКА: РЕЖИМ ");
	switch (serialCmdMode) {
		case SerialCmdMode::confDevice:
			PRINTL("НАСТРОЙКИ ЭТОГО УСТРОЙСТВА.");
			break;
		case SerialCmdMode::confSystem:
			PRINTL("НАСТРОЙКИ УСТРОЙСТВ СИСТЕМЫ. Пример синтаксиса: <Addr> set sensor type NC.");
			break;
		case SerialCmdMode::control:
			PRINTL("УПРАВЛЕНИЯ СИСТЕМОЙ.");
			break;
		default:
			serialCmdMode = (SerialCmdMode::SerialCmdMode)0;
	}
}

// Парсит конфигурационную команду из не разделеннной текстовой строки в ConfCmd, проверяет на допустимость, выводит в Serial ошибки / ответы
ConfCmd TextToConfCmd(Text cmdString) {
	// Размещение повторяющихся текстовых строк для экономии памяти
	PGM_P afterReboot = PSTR("Успешно. Изменения вступят в силу ПОСЛЕ ПЕРЕЗАГРУЗКИ.");
	PGM_P wrongValue = PSTR("Недопустимое значение: ");
	PGM_P wrongArgument = PSTR("Недопустимый аргумент команды ");
	PGM_P tooLessArguments = PSTR("Недостаточно аргументов команды ");
	PGM_P done = PSTR("Успешно.");
	Text _cmd[SERIAL_CMD_MAX_COUNT];													// Массив команды и ее аргументов
	int _ammount = cmdString.split(_cmd,SERIAL_CMD_MAX_COUNT,SERIAL_CMD_DIVIDER);		// Разделение строки на подстроки и определение их количества, строка переносится в ячейки массива _cmd
	ConfCmd _result;																	// Формируемая команда для последующего возврата из функции
	if (_cmd[0] == "set") { 															// set
		if (_ammount >= 2) {
			// Аргументы к команде set присутствуют
			if (_cmd[1] == "address") { 												// set address
				if (_ammount >= 3) {
					// Адрес задан в команде
					int _address = _cmd[2].toInt16();
					if ((_address >= 0) && (_address < ADDRESS_LENGTH)) {
						// Допустимый адрес
						_result.cmd = ConfCommands::SetAddress;
						_result.argument = (word)_address;
						#ifndef SIMPLE_CONF
							PRINT("Установлен адрес ");
							PRINT_DATA(_address);
							PRINTL(".");
						#endif
						FPRINTL(afterReboot);
						return _result;
					}
					else {
						// Недопустимый адрес
						FPRINT(wrongValue);
						PRINT_DATA(_cmd[2]);
						PRINTL(".");
						#ifndef SIMPLE_CONF
							PrintHelpSetAddress();
						#endif
						return _result;
					}
				}
				else {
					// Адрес не задан в команде
					FPRINT(tooLessArguments);
					PRINTL("set address.");
					#ifndef SIMPLE_CONF
						PrintHelpSetAddress();
					#endif
					return _result;
				}
			}
			else if (_cmd[1] == "channel") { 											// set channel
				if (_ammount >= 3) {
					// Канала задан в команде
					int _channel = _cmd[2].toInt16();
					if ((_channel >= 0) && (_channel <= 125)) {
						// Допустимый канал
						_result.cmd = ConfCommands::SetChannel;
						_result.argument = (word)_channel;
						#ifndef SIMPLE_CONF
							PRINT("Установлен частотный канал ");
							PRINT_DATA(_channel);
							PRINTL(".");
						#endif
						FPRINTL(afterReboot);
						return _result;
					} 
					else {
						// Недопустимый канал
						FPRINT(wrongValue);
						PRINT_DATA(_cmd[2]);
						PRINTL(".");
						#ifndef SIMPLE_CONF
							PrintHelpSetChannel();
						#endif
						return _result;
					}
				}
				else {
					// Канал не задан в команде
					FPRINT(tooLessArguments);
					PRINTL("set channel.");
					#ifndef SIMPLE_CONF
						PrintHelpSetChannel();
					#endif
					return _result;
				}
			}
			#ifdef MODULE_WITH_SENSOR
				else if (_cmd[1] == "sensor") { 										// set sensor
					if (_ammount >= 3) { 
						// Подкоманда set sensor задана
						if (_cmd[2] == "type") { 										// set sensor type
							if (_ammount >= 4) {
								// Тип датчика задан в команде
								byte _sensorType = 2;
								if (_cmd[3] == "NC") {
									_sensorType = 1;
									#ifndef SIMPLE_CONF
										PRINTL("Установлен НЗ тип сигнала.");
									#endif
								}
								else if (_cmd[3] == "NO") {
									_sensorType = 0;
									#ifndef SIMPLE_CONF
										PRINTL("Установлен НР тип сигнала.");
									#endif
								}
								if (_sensorType != 2) {
									// Допустимый тип датчика
									_result.cmd = ConfCommands::SetSensorType;
									_result.argument = (word)_sensorType;
									#ifdef SIMPLE_CONF
										FPRINTL(done);
									#endif
									return _result;
								} 
								else {
									// Недопустимый тип датчика
									FPRINT(wrongValue);
									PRINT_DATA(_cmd[3]);
									PRINTL(".");
									#ifndef SIMPLE_CONF
										PrintHelpSetSensorType();
									#endif
									return _result;
								}
							}
							else { 
								// Тип датчика не задан в команде
								FPRINT(tooLessArguments);
								PRINTL("set sensor type.");
								#ifndef SIMPLE_CONF
									PrintHelpSetSensorType();
								#endif
								return _result;
							}
						}
						else if (_cmd[2] == "responses") { 								// set sensor responses
							if (_ammount >= 4) { 
								// Количество ответов задано в команде
								int _resp = _cmd[3].toInt16();
								if ((_resp >= 1) && (_resp <= 255)) { 
									// Допустимое число ответов
									_result.cmd = ConfCommands::SetSensorResp;
									_result.argument = (word)_resp;
									#ifndef SIMPLE_CONF
										PRINT("Установлено число ответов ");
										PRINT_DATA(_resp);
										PRINTL(".");
									#else
										FPRINTL(done);
									#endif
									return _result;
								} 
								else { 
									// Недопустимое число ответов
									FPRINT(wrongValue);
									PRINT_DATA(_cmd[3]);
									PRINTL(".");
									#ifndef SIMPLE_CONF
										PrintHelpSetSensorResponses();
									#endif
									return _result;
								}
							}
							else { 
								// Количество ответов не задано в команде
								FPRINT(tooLessArguments);
								PRINTL("set sensor responses.");
								#ifndef SIMPLE_CONF
									PrintHelpSetSensorResponses();
								#endif
								return _result;
							}
						}
						else if (_cmd[2] == "delay") { 									// set sensor delay
							if (_ammount >= 4) {
								// Задержка задана в команде
								int _delay = _cmd[3].toInt16();
								if ((_delay >= 1) && (_delay <= 32767)) {
									// Допустимая задержка
									_result.cmd = ConfCommands::SetSensorDelay;
									_result.argument = (word)_delay;
									#ifndef SIMPLE_CONF
										PRINT("Установлена задержка ");
										PRINT_DATA(_delay);
										PRINTL(" мс.");
									#else
										FPRINTL(done);
									#endif
									return _result;
								}
								else { 
									// Недопустимая задержка
									FPRINT(wrongValue);
									PRINT_DATA(_cmd[3]);
									PRINTL(".");
									#ifndef SIMPLE_CONF
										PrintHelpSetSensorDelay();
									#endif
									return _result;
								}
							}
							else {
								// Задержка не задана в команде
								FPRINT(tooLessArguments);
								PRINTL("set sensor delay.");
								#ifndef SIMPLE_CONF
									PrintHelpSetSensorDelay();
								#endif
								return _result;
							}
						}
						else { 
							// Недопустимая команда set sensor
							FPRINT(wrongArgument);
							PRINT("set sensor: ");
							PRINT_DATA(_cmd[2]);
							PRINTL(".");
							return _result;
						}
					}
					else { 
						// Подкоманда set sensor не задана
						FPRINT(tooLessArguments);
						PRINTL("set sensor.");
						return _result;
					}
				}
			#endif
			else if (_cmd[1] == "watchdog") { 											// set watchdog
				if (_ammount >= 3) {
					// Настройка watchdog задана в команде
					byte _watchdog = 2;
					if (_cmd[2] == "ON") {
						_watchdog = 0;
						#ifndef SIMPLE_CONF
							PRINTL("Watchdog ВКЛ.");
						#endif
					}
					else if (_cmd[2] == "OFF") {
						_watchdog = 1;
						#ifndef SIMPLE_CONF
							PRINTL("Watchdog ВЫКЛ.");
						#endif
					}
					if (_watchdog != 2) {
						// Допустимая настройка watchdog
						_result.cmd = ConfCommands::SetWatchdog;
						_result.argument = (word)_watchdog;
						FPRINTL(afterReboot);
						return _result;
					}
					else {
						// Недопустимая настройка watchdog
						FPRINT(wrongValue);
						PRINT_DATA(_cmd[2]);
						PRINTL(".");
						#ifndef SIMPLE_CONF
							PrintHelpSetWatchdog();
						#endif
						return _result;
					}
				}
				else {
					// Настройка watchdog не задана в команде
					FPRINT(tooLessArguments);
					PRINTL("set watchdog.");
					#ifndef SIMPLE_CONF
						PrintHelpSetWatchdog();
					#endif
					return _result;
				}
			}
			#ifdef COMBINED_MODULE
				else if (_cmd[1] == "mode") { 											// set mode
					if (_ammount >= 3) {
						// Настройка mode задана в команде
						Mode::Mode _mode = Mode::Mode::unknown;
						if (_cmd[2] == "online") { 										// set mode online
							_mode = Mode::online;
							PRINTL("Режим изменен на онлайн.");
						}
						else if (_cmd[2] == "off") { 									// set mode off
							_mode = Mode::off;
							PRINTL("Режим изменен на без автоматики.");
						}
						else if (_cmd[2] == "offline") { 								// set mode offline
							if (_ammount >= 4) {
								// Настройка mode offline задана в команде
								if (_cmd[3] == "ON") { 									// set mode offline ON
									_mode = Mode::offlineOn;
									PRINTL("Режим изменен на автономный: вкл по датчику.");
								}
								else if (_cmd[3] == "OFF") { 							// set mode offline OFF
									_mode = Mode::offlineOff;
									PRINTL("Режим изменен на автономный: выкл по датчику.");
								}
								else if (_cmd[3] == "SWITCH") { 						// set mode offline SWITCH
									_mode = Mode::offlineSwitch;
									PRINTL("Режим изменен на автономный: перекл по датчику.");
								}
								else if (_cmd[3] == "FLASH") { 							// set mode offline FLAASH
									_mode = Mode::offlineFlash;
									PRINTL("Режим изменен на автономный: мигание по датчику.");
								}
								else { 
									// Недопустимая настройка mode offline
									FPRINT(wrongValue);
									PRINT_DATA(_cmd[3]);
									PRINTL(".");
									#ifndef SIMPLE_CONF
										PrintHelpSetModeOffline();
									#endif
								}
							}
							else {
								// Настройка mode offline не задана в команде
								FPRINT(tooLessArguments);
								PRINTL("set mode offline.");
								#ifndef SIMPLE_CONF
									PrintHelpSetModeOffline();
								#endif
							}
						}
						if (_mode != Mode::Mode::unknown) {
							// Режим успешно установлен
							_result.cmd = ConfCommands::SetMode;
							_result.argument = (word)_mode;
							return _result;
						}
						else { 
							// Недопустимая настройка mode
							FPRINT(wrongValue);
							PRINT_DATA(_cmd[2]);
							PRINTL(".");
							#ifndef SIMPLE_CONF
								ENTER;
								PrintHelpSetModeOnline();
								PrintHelpSetModeOffline();
								PrintHelpSetModeOff();
							#endif
							return _result;
						}
					}
					else { 
						// Настройка mode не задана в команде
						FPRINT(tooLessArguments);
						PRINTL("set mode.");
						#ifndef SIMPLE_CONF
							PrintHelpSetModeOnline();
							PrintHelpSetModeOffline();
							PrintHelpSetModeOff();
						#endif
						return _result;
					}
				}
				else if (_cmd[1] == "delay") { 											// set (mode offline) delay
					if (_ammount >= 3) {
						// Настройка delay задана в команде
						int32_t _tmpInt32 = _cmd[2].toInt32();
						if ((_tmpInt32 >= 1) && (_tmpInt32 <= 65535)) {
							// Допустимая настройка delay
							_result.cmd = ConfCommands::SetModeOfflineDelay;
							_result.argument = (word)_tmpInt32;
							#ifndef SIMPLE_CONF
								PRINT("Задержка восстановления в исх сост в режимах offlineOn/Off ");
								PRINT_DATA((word)_tmpInt32);
								PRINTL(" (сек).");
							#else
								FPRINTL(done);
							#endif
							return _result;
						}
						else {
							// Недопустимая настройка delay
							FPRINT(wrongValue);
							PRINT_DATA(_cmd[2]);
							PRINTL(".");
							#ifndef SIMPLE_CONF
								PrintHelpSetDelay();
							#endif
							return _result;
						}
					}
					else {
						// Настройка delay не задана в команде
						FPRINT(tooLessArguments);
						PRINTL("set delay.");
						#ifndef SIMPLE_CONF
							PrintHelpSetDelay();
						#endif
						return _result;
					}
				}
				else if (_cmd[1] == "flash") { 											// set (mode offline) flash (time)
					if (_ammount >= 3) {
						// Настройка flash задана в команде
						int32_t _tmpInt32 = _cmd[2].toInt32();
						if ((_tmpInt32 >= 1) && (_tmpInt32 <= 65535)) {
							// Допустимая настройка flash
							_result.cmd = ConfCommands::SetModeOfflineFlash;
							_result.argument = (word)_tmpInt32;
							#ifndef SIMPLE_CONF
								PRINT("Скорость мигания в режиме offlineFlash ");
								PRINT_DATA((word)_tmpInt32);
								PRINTL(" (мс).");
							#else
								FPRINTL(done);
							#endif
							return _result;
						}
						else {
							// Недопустимая настройка flash
							FPRINT(wrongValue);
							PRINT_DATA(_cmd[2]);
							PRINTL(".");
							#ifndef SIMPLE_CONF
								PrintHelpSetDelay();
							#endif
							return _result;
						}
					}
					else {
						// Настройка flash не задана в команде
						FPRINT(tooLessArguments);
						PRINTL("set flash.");
						#ifndef SIMPLE_CONF
							PrintHelpSetDelay();
						#endif
						return _result;
					}
				}
			#endif
			else { 
				// Недопустимый аргумент команды set
				FPRINT(wrongArgument);
				PRINT("set: ");
				PRINT_DATA(_cmd[1]);
				PRINTL(".");
				return _result;
			}
		}
		else { 
			// У команды set нет ни одного аргумента
			FPRINT(tooLessArguments);
			PRINTL("set.");
			return _result;
		}
	}

	else if (_cmd[0] == "diag") { 														// diag
		if (_ammount >= 2) {
			// Аргументы к команде diag присутствуют
			if (_cmd[1] == "debug") { 													// diag debug
				_result.cmd = ConfCommands::DiagDebug;
				_result.argument = 0;
				if (!debugInfoToSerial) PRINTL("Отладка вкл.");
				else PRINTL("Откадка выкл.");
				return _result;
			}
			else if (_cmd[1] == "radio") { 												// diag radio
				_result.cmd = ConfCommands::DiagRadio;
				_result.argument = 0;
				return _result;
			}
			else { 
				// Недопустимый аргумент к команде diag
				FPRINT(wrongArgument);
				PRINT("diag: ");
				PRINT_DATA(_cmd[1]);
				PRINTL(".");
				return _result;
			}
		}
		else { 
			// У команды diag нет ни одного аргумента
			FPRINT(tooLessArguments);
			PRINTL("diag.");
			return _result;
		}
	}

	else if (_cmd[0] == "reboot") { 													// reboot
		if (watchdogDisabled) PRINTL("Невозможно: watchdog отключен.");
		else {
			_result.cmd = ConfCommands::Reboot;
			_result.argument = 0;
			return _result;
		}
	}

	else { 
		// Недопустимая команда
		PRINT("Неизвестная команда: ");
		PRINT_DATA(_cmd[0]);
		PRINTL(".");
		return _result;
	}
	return _result;
}

// Выполняет конфигурационную команду, формирует телеграмму-отчет о выполнении (используется для отчета мастеру когда слейв выполнил команду полученную по радиосвязи)
// Проверяет команду на допустимость перед выполнением, при недопустимости кодирует код ошибки в телеграмме-отчете
// Также возвращает флаг необходимости перезагрузки (должен быть инициализирован вовне функции!)
Telegram ExecuteConfCmd(ConfCmd confCmd, bool &rebootCmd) {
	Telegram _result;
	_result = 0;
	_result.type = TelType::Reply;
	_result.flag = TelFlag::Error;	// Инициализация на error
	switch (confCmd.cmd) {
		case ConfCommands::SetAddress: {
				byte _addr = (byte)confCmd.argument;
				if (_addr < ADDRESS_LENGTH) {
					EEPROM.update(EepromAddr::deviceId,_addr);
					_result.flag = TelFlag::Success;
				}
			}
		break;
		case ConfCommands::SetChannel: {
				byte _chan = (byte)confCmd.argument;
				if (_chan <= 125) {
					EEPROM.update(EepromAddr::deviceChannel,_chan);
					_result.flag = TelFlag::Success;
				}
			}
			break;
		case ConfCommands::SetSensorType: {
				#ifdef MODULE_WITH_SENSOR
					byte _sensType = (byte)confCmd.argument;
					if ((_sensType >= 0) && (_sensType <= 1)) {
						EEPROM.update(EepromAddr::sensorType,_sensType);
						sensorTypeNc = _sensType; // Установка глобальной переменной
						_result.flag = TelFlag::Success;
					}
				#else
					_result.flag = TelFlag::NotAvailable;
				#endif
			}
			break;
		case ConfCommands::SetSensorResp: {
				#ifdef MODULE_WITH_SENSOR
					byte _resp = (byte)confCmd.argument;
					if ((_resp >= 1) && (_resp <= 255)) {
						EEPROM.update(EepromAddr::sensorRespNumber,(byte)_resp);
						responsesNumber = _resp; // Установка глобальной переменной
						_result.flag = TelFlag::Success;
					}
				#else
					_result.flag = TelFlag::NotAvailable;
				#endif
			}
			break;
		case ConfCommands::SetSensorDelay: {
				#ifdef MODULE_WITH_SENSOR
				int _delay = (int)confCmd.argument;
					if ((_delay >=1) && (_delay <= 32767)) {
						EEPROM.put(EepromAddr::sensorDelay,_delay); // 2 байта - командой put
						debounceDelay = _delay; // Установка глобальной переменной
						_result.flag = TelFlag::Success;
					}
				#else
					_result.flag = TelFlag::NotAvailable;
				#endif
			}
			break;
		case ConfCommands::SetWatchdog: {
				byte _watchdog = (byte)confCmd.argument;
				if (_watchdog <= 1) {
					EEPROM.update(EepromAddr::watchdogDisabled,_watchdog);
					_result.flag = TelFlag::Success;
				}
			}
			break;
		case ConfCommands::SetMode: {
				#ifdef COMBINED_MODULE
					byte _mode = (byte)confCmd.argument;
					if ((_mode >= 1) && (_mode <= 5)) {
						EEPROM.put(EepromAddr::combinedModuleMode,(Mode::Mode)_mode);
						mode = (Mode::Mode)_mode; // Установка глобальной переменной
						_result.flag = TelFlag::Success;
					}
				#else
					_result.flag = TelFlag::NotAvailable;
				#endif
			}
			break;
		case ConfCommands::SetModeOfflineDelay: {
				#ifdef COMBINED_MODULE
					word _offlineOnOffDelay = confCmd.argument;
					if ((_offlineOnOffDelay >= 1) && (_offlineOnOffDelay <= 65535)) {
						EEPROM.put(EepromAddr::combinedModuleOfflineOnOffDelay,_offlineOnOffDelay);
						offlineOnOffDelay = _offlineOnOffDelay; // Установка глобальной переменной
						_result.flag = TelFlag::Success;
					}
				#else
					_result.flag = TelFlag::NotAvailable;
				#endif
			}
			break;
		case ConfCommands::SetModeOfflineFlash: {
				#ifdef COMBINED_MODULE
					word _offlineflashTime = confCmd.argument;
					if ((_offlineflashTime >= 1) && (_offlineflashTime <= 65535)) {
						EEPROM.put(EepromAddr::combinedModuleOfflineFlashTime,_offlineflashTime);
						offlineFlashTime = _offlineflashTime; // Установка глобальной переменной
						_result.flag = TelFlag::Success;
					}
				#else
					_result.flag = TelFlag::NotAvailable;
				#endif
			}
			break;
		case ConfCommands::DiagDebug: {
				debugInfoToSerial = !debugInfoToSerial; // Инверсия глобальной переменной
				_result.flag = TelFlag::Success;
			}
			break;
		case ConfCommands::DiagRadio: {
				char *_info = NULL;
				_info = new char[870];
				if (_info != NULL) {
					radio.sprintfPrettyDetails(_info);
					PRINTL_DATA(_info);
					delete [] _info;
					_result.flag = TelFlag::Success;
				}
				else PRINTL("Недостаточно памяти!");
			}
			break;
		case ConfCommands::Reboot: {
				if (!watchdogDisabled) {
					rebootCmd = true;
					_result.flag = TelFlag::Success;
				}
				else _result.flag = TelFlag::NotAvailable; // Вотчдог отключен, команда перезагрузки не поддерживается
			}
			break;
		default:
			#ifndef SIMPLE_CONF
				PRINTL("ExecuteConfCmd не знает этой команды.");
			#endif
			break;
	}
	return _result;
}

// Функция работы командной строки
// Переключает режимы командной строки на мастере, парсит и выполняет команды
// Возвращает команду управления при работе в режиме управления / команду настройки системы в режиме настройки системы
// Также возвращает флаг полученной команды перезагрузки (внимание! rebootCmd необходимо заранее инициализировать)
Text ConfViaSerial(bool &rebootCmd) {
	Text _cmdToReturn("\0");
	if (asyncSerial.available()) {
		// Прочитана новая команда из Serial
		// Обработка команды
		Text _cmdString(asyncSerial.buf);												// Передать введенную команду в объект su::Text
		ENTER;
		Serial.print(F(" > "));
		PRINTL_DATA(_cmdString);														// Вывести введенную команду для истории в терминале
		ENTER;
		Text _cmd[SERIAL_CMD_MAX_COUNT];												// Массив команды и ее аргументов
		_cmdString.split(_cmd,SERIAL_CMD_MAX_COUNT,SERIAL_CMD_DIVIDER);					// Разделение строки на подстроки и определение их количества, строка переносится в ячейки массива _cmd
		if (_cmd[0] == "cmdMode") {														// Смена режима командной строки
			// Смена режима командной строки
			#ifdef MASTER_MODULE
				serialCmdMode = (SerialCmdMode::SerialCmdMode)((byte)serialCmdMode + 1);
				if (serialCmdMode > (SerialCmdMode::SerialCmdMode)2) serialCmdMode = (SerialCmdMode::SerialCmdMode)0;
				PrintSerialCmdMode();
			#else
				// Это не мастер модуль
				;
			#endif
		}
		else if (serialCmdMode == SerialCmdMode::confDevice) {							// Командная строка в режиме настройки этого устройства
			// Командная строка в режиме настройки этого устройства
			ExecuteConfCmd(TextToConfCmd(_cmdString),rebootCmd);						// Распарсить _cmdString и выполнить полученную команду, передать rebootCmd
		}
		else if (serialCmdMode == SerialCmdMode::confSystem) {							// Командная строка в режиме настройки системы
			// Командная строка в режиме настройки системы
			#ifndef MASTER_MODULE
				// Это не мастер модуль
				;
			#else
				// Обработка команд
				_cmdToReturn = _cmdString;
			#endif
		}
		else _cmdToReturn = _cmdString;
	}
	return _cmdToReturn;
}