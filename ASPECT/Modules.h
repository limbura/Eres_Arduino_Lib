// Описывает классы слейвов системы для реализации простого интерфейса управления ими мастером
// Важно - в классах нет необходимой инициализации RF24, открытии труб и т.д., она должна быть выполнена отдельно до вызова методов классов

#pragma once

#include <Communication.h>
#include <RF24.h>
#include <BitOperations.h>
#include <TonTimer.h>
#include <CommonVarsDefines.h>

// Родительский класс
class Module {
	//private:
	public:
		unsigned int linkSuccessCounter = 0;  	// Счетчик успешных сеансев связи текущего периода статистики связи
		unsigned int linkFailedCounter = 0;   	// Счетчик неуспешных сеансев связи текущего периода статистики связи
		bool linkOk = false;					// В текущий период статистики связи был хотя бы один успешный сеанс связи
		byte deviceAddr[5];						// 5ти-байтный адрес устройства
		byte deviceID;							// ID адреса устройства (индекс по которому находитяс в таблице 5ти байтный адрес)
		RF24 *radio = nullptr;					// Указатель на радиомодуль
		Telegram telegram;						// Сообщение на прием или передачу

		// Изменяет ID сообщения
		void ChangeSeqNo(byte &seqNo) {
			if (seqNo == 255) seqNo = 0; else seqNo++;
		}
	
		// Возвращает true если в текущий период статистики связи был хотя бы один успешный сеанс связи
		bool IsLinkOk() {
			return linkOk;
		}
		
		// Возвращает общее кол-во сеансов связи за текущий период статистики
		unsigned int LinkPacketCount() {
			return linkSuccessCounter + linkFailedCounter;
		}
		
		// Возвращает процентное соотношение качества связи в текущий период статистики
		float LinkRatio() {
			// Отношение успешных сеансов связи к общему их количеству
			return ((float)linkSuccessCounter / (float)LinkPacketCount()) * 100.0;
		}
		
		// Сбрасывает период статистики связи и начинает новый период 
		// (обнуляет счечики успешных и провальных сеансов связи, сбрасывает linkOk)
		void ResetLinkStatistics() {
			linkSuccessCounter = 0;
			linkFailedCounter = 0;
			linkOk = false;
		}

		// Возвращает общее кол-во сеансов связи и процентное соотношение качества связи по указателям в текущий период статистики, 
		// затем сбрасывает период статистики
		void GetAndResetLinkStatistics(unsigned int *pLinkPacketCount, float *pLinkRatio) {
			*pLinkPacketCount = LinkPacketCount();
			*pLinkRatio = LinkRatio();
			ResetLinkStatistics();
		}

/*
		// Настройка частотного канала модуля
		void SetDeviceChannel(byte channel) {
			// Сформировать телеграмму команды настройки
			// telegram.type = TelType::Settings;
			telegram.subType = TelType::SetChannel;
			telegram.flag = TelFlag::Null;
			telegram.data = channel;
			telegram.data1 = 0;
			telegram.data2 = 0;
		}

		// Настройка ID модуля
		void SetDeviceID(byte id) {
			// Сформировать телеграмму команды настройки
			// telegram.type = TelType::Settings;
			telegram.subType = TelType::SetId;
			telegram.flag = TelFlag::Null;
			telegram.data = id;
			telegram.data1 = 0;
			telegram.data2 = 0;
		}

		// Настройка типа датчика. 0 = НР, 1 = НЗ
		void SetSensorType(bool isNormalClose) {
			// Сформировать телеграмму команды настройки
			// telegram.type = TelType::Settings;
			telegram.subType = TelType::SetSensType;
			telegram.flag = TelFlag::Null;
			telegram.data = isNormalClose;
			telegram.data1 = 0;
			telegram.data2 = 0;
		}

		// Настройка кол-ва сообщений о сработке датчика
		void SetResponceNumber(byte respNumber) {
			// Сформировать телеграмму команды настройки
			// telegram.type = TelType::Settings;
			telegram.subType = TelType::SetSensRespNumb;
			telegram.flag = TelFlag::Null;
			telegram.data = respNumber;
			telegram.data1 = 0;
			telegram.data2 = 0;
		}

		// Настройка задержки таймера антидребезга (мс)
		void SetDebounceDelay(int debounceDelay) {
			// Сформировать телеграмму команды настройки
			// telegram.type = TelType::Settings;
			telegram.subType = TelType::SetSensDelay;
			telegram.flag = TelFlag::Null;
			telegram.data = debounceDelay & 0xFF; 					// Младший байт int
			telegram.data1 = (debounceDelay >> 8) & 0xFF; 	// Старший байт int
			telegram.data2 = 0;
		}
*/
};

// Модуль выходов
class OutputModule : public Module {
	private:
		byte actualStates = 0;			// Реальные состояния выходов модуля
		byte requiedStates = 0;			// Требуемые состояния выходов
	public:
		// Конструктор, запись адреса устройства
		OutputModule(byte deviceID, RF24 *pRadio) {
			// Вычисляем 5ти байтный адрес по deviceID из массива, определенного в Communication.h
			memcpy(deviceAddr,address[deviceID],sizeof(address[deviceID]));
			radio = pRadio;
			this->deviceID = deviceID;
		}

		// Отключение неиспользуемых родительских методов
		// void SetSensorType(bool isNormalClose) = delete;
		// void SetResponceNumber(byte respNumber) = delete;
		// void SetDebounceDelay(int debounceDelay) = delete;
	
		// Включение выхода 0. Возвращает реальное состояние, но делает это не мгновенно, а асинхронно
		bool On() {
			bitSet(requiedStates,0);
			return bitRead(actualStates,0);
		}
		
		// Выключение выхода 0. Возвращает реальное состояние, но делает это не мгновенно, а асинхронно
		bool Off() {
			bitClear(requiedStates,0);
			return bitRead(actualStates,0);
		}
		
		// Включение выхода outNo. Возвращает реальное состояние, но делает это не мгновенно, а асинхронно
		bool On(byte outNo) {
			bitSet(requiedStates,outNo);
			return bitRead(actualStates,outNo);
		}
		
		// Выключение выхода outNo. Возвращает реальное состояние, но делает это не мгновенно, а асинхронно
		bool Off(byte outNo) {
			bitClear(requiedStates,outNo);
			return bitRead(actualStates,outNo);
		}
		
		// Установка состояния выхода 0. Возвращает реальное состояние, но делает это не мгновенно, а асинхронно
		bool SetState(bool state) {
			bitWrite(requiedStates,0,state);
			return bitRead(actualStates,0);
		}
		
		// Установка состояния выхода outNo. Возвращает реальное состояние, но делает это не мгновенно, а асинхронно
		bool SetState(byte outNo, bool state) {
			bitWrite(requiedStates,outNo,state);
			return bitRead(actualStates,outNo);
		}
		
		// Возвращает TRUE если выход 0 сейчас включен.  Инфа обновляется только после команд включения или выключения!
		bool IsOn() {
			return bitRead(actualStates,0);
		}
		
		// Возвращает TRUE если выход outNo сейчас включен. Инфа обновляется только после команд включения или выключения!
		bool IsOn(byte outNo) {
			return bitRead(actualStates,outNo);
		}
		
		// Общение с устройством. Должно вызываться постоянно (напр, каждый цикл). Возвращает true если сеанс связи успешен
		bool Communication() {
			bool _communicationOk = false;
			// Открыть трубу 0 по адресу устройства-слейва на запись
			radio->openWritingPipe(deviceAddr);
			// Собрать сообщение-команду управления выходами устройства
			// telegram.type = TelType::WriteOutputs;
			telegram.type = TelType::Null;
			telegram.flag = TelFlag::Null;
			telegram.data = requiedStates;
			telegram.data1 = 0;
			telegram.data2 = 0;
			// Отправить сообщение в трубу 0, открытую по адресу устройства-слейва на запись
			unsigned int _compressedTelegram = CompressSimpleTelegram(telegram);							// Сжать телеграмму
			bool writeSuccessful = radio->write(&_compressedTelegram, sizeof(_compressedTelegram));			// Отправить сжатую
			if (writeSuccessful) {
				// Отправлено успешно
				radio->startListening();
				if (radio->available()) {
					// Получен ACK Payload
					_compressedTelegram = 0;
					radio->read(&_compressedTelegram, sizeof(_compressedTelegram));							// Прочитать сжатую телеграмму
					telegram = DecompressSimpleTelegram(_compressedTelegram);								// Распаковать
					if (telegram.type == TelType::Reply) {
						// Тип полученного сообщения - состояние устройства
						_communicationOk = true;
						linkSuccessCounter++;
						// Записать текущее состояние
						actualStates = telegram.data;
					}
					else {
						// Тип полученного сообщения - не состояние устройства
						_communicationOk = false;
						linkFailedCounter++;
					}
				}
				else {
					// ACK не получен
					linkFailedCounter++;
				}
			}
			else {
				// Отправка не успешна
				linkFailedCounter++;
			}
			radio->stopListening();
			if (_communicationOk) {
				linkOk = true;
			}
			return _communicationOk;
		}
};

// Модуль аудио
class AudioModule : public Module {
	private:
		bool actualState = false;					// Cостояние модуля (true - идет воспроизведение)
		Telegram telegramOut;						// Сообщение на прием или передачу
		byte reqVolume;								// Требуемая громкость
		byte actualVolume;							// Текущая громкость
		const byte MAX_VOLUME = 30;					// Макс громкость
		volatile bool playingFeedbackDelay = false;	// Задержка реального опроса воспроизведения. Если TRUE, isPlaying возвращает всегда TRUE и только после задержки возвращает реальное значение
		float playingFeedbackDelayTime = 5.0;		// Значение задержки реального опроса возвроизведения (сек)
		TonTimer playingFeedbackDelayTimer;
	public:
		// Конструктор, запись адреса устройства
		AudioModule(byte deviceID, RF24 *pRadio, float playingFeedbackDelayTime = 5.0) {
			// Вычисляем 5ти байтный адрес по deviceID из массива, определенного в Communication.h
			memcpy(deviceAddr,address[deviceID],sizeof(address[deviceID]));
			radio = pRadio;
			telegramOut.type = TelType::Null;
			telegramOut.flag = TelFlag::Null;
			telegramOut.data = 0;
			telegramOut.data1 = 0;
			telegramOut.data2 = 0;
			reqVolume = MAX_VOLUME;
			this->playingFeedbackDelayTime = playingFeedbackDelayTime;
			this->deviceID = deviceID;
			playingFeedbackDelay = false;
		}
		// Отключение неиспользуемых родительских методов
		void SetSensorType(bool isNormalClose) = delete;
		void SetResponceNumber(byte respNumber) = delete;
		void SetDebounceDelay(int debounceDelay) = delete;

		// Запуск воспроизведения трека в папке однократно. Возвращает true если идет воспроизведение
		// Названия папок 01-99, названия треков 001-255
		bool PlayTrackOnce(byte folderNo = 1, byte trackNo = 1) {
			// Собрать сообщение-команду
			telegramOut.type = TelType::AudioPlayTrack;
			telegramOut.flag = TelFlag::AudioOnce;
			telegramOut.data = folderNo;
			telegramOut.data1 = trackNo;
			ChangeSeqNo(telegramOut.data2);
			playingFeedbackDelay = true;
			return actualState;
		}
		
		// Запуск воспроизведения трека в папке на повторе. Возвращает true если идет воспроизведение
		// Названия папок 01-99, названия треков 001-255
		bool PlayTrackLoop(byte folderNo = 1, byte trackNo = 1) {
			// Собрать сообщение-команду
			telegramOut.type = TelType::AudioPlayTrack;
			telegramOut.flag = TelFlag::AudioLoop;
			telegramOut.data = folderNo;
			telegramOut.data1 = trackNo;
			ChangeSeqNo(telegramOut.data2);
			playingFeedbackDelay = true;
			return actualState;
		}
		
		// Команда воспроизведения папки c номером на повторе (после последнего трека снова первый)
		// Названия папок 01-99
		bool PlayFolderLoop(byte folderNo) {
			// Собрать сообщение-команду
			telegramOut.type = TelType::AudioLoopFolder;
			telegramOut.flag = TelFlag::Null;
			telegramOut.data = folderNo;
			telegramOut.data1 = 0;
			ChangeSeqNo(telegramOut.data2);
			playingFeedbackDelay = true;
			return actualState;
		}
		
		// Команда воспроизведения всей музыки на карте на повторе (после последнего трека снова первый)
		bool PlayAllLoop() {
			// Собрать сообщение-команду
			telegramOut.type = TelType::AudioLoopAll;
			telegramOut.flag = TelFlag::Null;
			telegramOut.data = 0;
			telegramOut.data1 = 0;
			ChangeSeqNo(telegramOut.data2);
			playingFeedbackDelay = true;
			return actualState;
		}
		
		// Команда воспроизведения всей музыки на карте в случайном порядке (бесконечно на повторе)
		bool PlayAllRandom() {
			// Собрать сообщение-команду
			telegramOut.type = TelType::AudioRandomAll;
			telegramOut.flag = TelFlag::Null;
			telegramOut.data = 0;
			telegramOut.data1 = 0;
			ChangeSeqNo(telegramOut.data2);
			playingFeedbackDelay = true;
			return actualState;
		}
		
		// Команда остановки воспроизведения
		bool Stop() {
			// Собрать сообщение-команду
			telegramOut.type = TelType::AudioStop;
			telegramOut.flag = TelFlag::Null;
			telegramOut.data = 0;
			telegramOut.data1 = 0;
			ChangeSeqNo(telegramOut.data2);
			return actualState;
		}
		
		// Команда паузы воспроизведения
		bool Pause() {
			// Собрать сообщение-команду
			telegramOut.type = TelType::AudioPause;
			telegramOut.flag = TelFlag::Null;
			telegramOut.data = 0;
			telegramOut.data1 = 0;
			ChangeSeqNo(telegramOut.data2);
			return actualState;
		}
		
		// Команда возобновления воспроизведения после паузы
		bool Resume() {
			// Собрать сообщение-команду
			telegramOut.type = TelType::AudioPlay;
			telegramOut.flag = TelFlag::Null;
			telegramOut.data = 0;
			telegramOut.data1 = 0;
			ChangeSeqNo(telegramOut.data2);
			playingFeedbackDelay = true;
			return actualState;
		}

		// Команда прерывания воспроизведения коротким файлом 
		// Файл должен быть в SD:/ADVERT/ и иметь название из 4 цифр 0001-3000. Сейчас эта библиотека поддерживает только 0001-0255
		bool Advertise(byte trackNo) {
			// Собрать сообщение-команду
			telegramOut.type = TelType::AudioAdvertise;
			telegramOut.flag = TelFlag::Null;
			telegramOut.data = trackNo;
			telegramOut.data1 = 0;
			ChangeSeqNo(telegramOut.data2);
			playingFeedbackDelay = true;
			return actualState;
		}

		// Установка громкости (допустимо 1-30). Возвращает реальную текущую громкость
		byte SetVolume(byte volume) {
			// Собрать сообщение-команду
			reqVolume = volume;
			telegramOut.type = TelType::AudioSetVolume;
			telegramOut.flag = TelFlag::Null;
			telegramOut.data = reqVolume;
			telegramOut.data1 = 0;
			ChangeSeqNo(telegramOut.data2);
			return actualVolume;
		}
		
		// Возвращает TRUE если воспроизведение сейчас идет. Сразу после команды всегда возвращает TRUE до истечении задержки на получение актуального состояния
		bool IsPlaying() {
			return (actualState || playingFeedbackDelay);
		}

		// Возвращает реальную текущую громкость
		byte ActualVolume() {
			return actualVolume;
		}

		// Устанавливает задержку в сек до реального опроса воспроизведения после отдачи команды на вопроизведение
		void SetPlayingFeedbackDelayTime(float playingFeedbackDelayTime) {
			this->playingFeedbackDelayTime = playingFeedbackDelayTime;
		}

		// Выполняет служебные действия, необходимо вызывать каждый цикл в конце кода
		void Processing() {
			// При включении задержки опроса состояния вопризведения считать время, по истечению времени отключить задержку опроса
			playingFeedbackDelayTimer.Parameters(playingFeedbackDelay,playingFeedbackDelayTime);
			if (playingFeedbackDelayTimer.Q()) {
				playingFeedbackDelay = false;
			}
		}
		
		// Общение с устройством. Должно вызываться постоянно (напр, каждый цикл). Возвращает true если сеанс связи успешен
		// Выполняет отправку сообщения с ПОСЛЕДНИМ вызванным методом до вызова Communication, т.к. методы перезаписывают телеграмму
		bool Communication() {
			bool _communicationOk = false;
			// Открыть трубу 0 по адресу устройства-слейва на запись
			radio->openWritingPipe(deviceAddr);
			// Отправить сообщение в трубу 0, открытую по адресу устройства-слейва на запись
			unsigned long _compressedFullTelegram = CompressFullTelegram(telegramOut);						// Сжать телеграмму
			bool writeSuccessful = radio->write(&_compressedFullTelegram, sizeof(_compressedFullTelegram));	// Отправить сжатую
			if (writeSuccessful) {
				// Отправлено успешно
				radio->startListening();
				if (radio->available()) {
					// Получен ACK Payload
					unsigned int _compressedSimpleTelegram = 0;
					radio->read(&_compressedSimpleTelegram, sizeof(_compressedSimpleTelegram));				// Прочитать сжатую телеграмму
					Telegram _telegramIn = DecompressSimpleTelegram(_compressedSimpleTelegram);				// Распаковать
					if (_telegramIn.type == TelType::Reply) {
						// Тип полученного сообщения - состояние устройства
						// Записать текущую громкость
						actualVolume = _telegramIn.data;
						// Определить и записать текущее состояние
						switch (_telegramIn.flag) {
							case TelFlag::AudioStatePlaying:
								actualState = true;
								_communicationOk = true;
								linkSuccessCounter++;
								break;
							case TelFlag::AudioStateStopped:
								actualState = false;
								_communicationOk = true;
								linkSuccessCounter++;
								break;
							default:
								// Получено недопустимое состояние устройства
								linkFailedCounter++;
								break;
						}
					}
					else {
						// Тип полученного сообщения - не состояние устройства
						linkFailedCounter++;
					}
				}
				else {
					// ACK не получен
					linkFailedCounter++;
				}
			}
			else {
				// Отправка не успешна
				linkFailedCounter++;
			}
			radio->stopListening();
			if (_communicationOk) {
				linkOk = true;
			}
			return _communicationOk;
		}
};

// Модуль датчиков
class SensorModule : public Module {
	private:
		bool actualState = false;		// Текущие состояния входа модуля
		bool flagState = false;			// Флаг сработки входа с последнего чтения
		bool trg = false;				// Триггер определения фронта сработки датчика
	public:
		// Конструктор, запись адреса устройства
		SensorModule(byte deviceID, RF24 *pRadio) {
			// Вычисляем 5ти байтный адрес по deviceID из массива, определенного в Communication.h
			memcpy(deviceAddr,address[deviceID],sizeof(address[deviceID]));
			radio = pRadio;
			this->deviceID = deviceID;
		}
		
		// Возвращает TRUE если вход сейчас включен
		bool IsOn() {
			return actualState;
		}

		// Возвращает TRUE если вход включался с последней проверки этим методом
		bool WasOn() {
			bool _tmpBool = flagState;
			flagState = false;
			return _tmpBool;
		}

		// Возвращает TRUE на 1 цикл программы в момент обнаружения включения входа
		bool TrgOn() {
			return (actualState && !trg);
		}

		// Выполняет служебные действия, необходимо вызывать каждый цикл в конце кода
		void Processing() {
			trg = actualState;
		}
		
		// Общение с устройством. Должно вызываться постоянно (напр, каждый цикл). Возвращает true если сеанс связи успешен
		bool Communication() {
			bool _communicationOk = false;
			// Открыть трубу 0 по адресу устройства-слейва на запись
			radio->openWritingPipe(deviceAddr);
			// Собрать сообщение-команду чтение входов устройства
			// telegram.type = TelType::ReadInputs;
			telegram.type = TelType::Null;
			telegram.flag = TelFlag::Null;
			telegram.data = 0;
			telegram.data1 = 0;
			telegram.data2 = 0;
			// Отправить сообщение в трубу 0, открытую по адресу устройства-слейва на запись
			unsigned int _compressedTelegram = CompressSimpleTelegram(telegram);							// Сжать телеграмму
			bool writeSuccessful = radio->write(&_compressedTelegram, sizeof(_compressedTelegram));			// Отправить сжатую
			if (writeSuccessful) {
				// Отправлено успешно
				radio->startListening();
				if (radio->available()) {
					// Получен ACK Payload
					_compressedTelegram = 0;
					radio->read(&_compressedTelegram, sizeof(_compressedTelegram));							// Прочитать сжатую телеграмму
					telegram = DecompressSimpleTelegram(_compressedTelegram);								// Распаковать
					if (telegram.type == TelType::Reply) {
						// Тип полученного сообщения - состояние устройства
						_communicationOk = true;
						linkSuccessCounter++;
						// Записать текущее состояние
						actualState = bitRead(telegram.data,0);
						// Установка флага сработки
						if (actualState) {
							flagState = true;
						}
					}
					else linkFailedCounter++; 	// Тип полученного сообщения - не состояние устройства
				}
				else linkFailedCounter++; 		// ACK не получен
			}
			else linkFailedCounter++; 			// Отправка не успешна
			radio->stopListening();
			if (_communicationOk) {
				linkOk = true;
			}
			return _communicationOk;
		}
};

// Модуль пульта управления
class RemControlModule : public Module {
	private:
		char actualPressedKey = 0;			// Нажатая сейчас кнопка
		char pressedKey = 0;				// Последняя кнопка, нажатая с момента последнего опроса
		bool ledYellowState = false;		// Требуемое состояние желтого диода
		bool ledRedState = false;			// Требуемое состояние красного диода
		bool ledYellowFlashMode = false;	// Требуемый режим желтого диода - мигание
		bool ledRedFlashMode = false;		// Требуемый режим красного диода - мигание
		Telegram telegram;					// Сообщение на прием или передачу
		char trg = 0;						// Предыдущая нажатая кнопка
	public:
		// Конструктор, запись адреса устройства
		RemControlModule(byte deviceID, RF24 *pRadio) {
			// Вычисляем 5ти байтный адрес по deviceID из массива, определенного в Communication.h
			memcpy(deviceAddr,address[deviceID],sizeof(address[deviceID]));
			radio = pRadio;
			this->deviceID = deviceID;
		}

		// Отключение неиспользуемых родительских методов
		void SetSensorType(bool isNormalClose) = delete;
		void SetResponceNumber(byte respNumber) = delete;
		void SetDebounceDelay(int debounceDelay) = delete;
		
		// Возвращает нажатую в данный момент кнопку
		char IsPressed() {
			return actualPressedKey;
		}
		
		// Возвращает кнопку, нажатую с момента последнего вызова этого метода
		char WasPressed() {
			char _tmpChar = pressedKey;
			pressedKey = 0;
			return _tmpChar;
		}

		// Возвращает нажатую кнопку на 1 цикл программы в момент обнаружения ее нажатия
		char TrgPressed() {
			char _tmpChar = 0;
			if (actualPressedKey != 0) {
				// Какая-то кнопка сейчас нажата
				if (actualPressedKey != trg) {
					// Обнаружен фронт нажатия новой кнопки
					_tmpChar = actualPressedKey;
				}
			}
			return _tmpChar;
		}

		// Выполняет служебные действия, необходимо вызывать каждый цикл в конце кода
		void Processing() {
			trg = actualPressedKey;
		}
		
		// Включает желтый диод пульта. Возвращает требуемое состояние, обратной связи реального состояния нет
		bool LedYellowOn() {
			ledYellowState = true;
			ledYellowFlashMode = false;
			return (ledYellowState && !ledYellowFlashMode);
		}

		// Включает мигание желтого диода пульта. Возвращает требуемое состояние, обратной связи реального состояния нет
		bool LedYellowFlashOn() {
			ledYellowState = true;
			ledYellowFlashMode = true;
			return (ledYellowState && ledYellowFlashMode);
		}
		
		// Выключает желтый диод пульта. Возвращает требуемое состояние, обратной связи реального состояния нет
		bool LedYellowOff() {
			ledYellowState = false;
			return ledYellowState;
		}
		
		// Включает красный диод пульта. Возвращает требуемое состояние, обратной связи реального состояния нет
		bool LedRedOn() {
			ledRedState = true;
			ledRedFlashMode = false;
			return (ledRedState && !ledRedFlashMode);
		}

		// Включает мигание желтого диода пульта. Возвращает требуемое состояние, обратной связи реального состояния нет
		bool LedRedFlashOn() {
			ledRedState = true;
			ledRedFlashMode = true;
			return (ledRedState && ledRedFlashMode);
		}
		
		// Выключает красный диод пульта. Возвращает требуемое состояние, обратной связи реального состояния нет
		bool LedRedOff() {
			ledRedState = false;
			return ledRedState;
		}
		
		// Управляет желтым диодом пульта. Возвращает требуемое состояние, обратной связи реального состояния нет
		bool LedYellow(bool state, bool flashing = false) {
			ledYellowState = state;
			ledYellowFlashMode = flashing;
			return ledYellowState;
		}
		
		// Управляет красным диодом пульта. Возвращает требуемое состояние, обратной связи реального состояния нет
		bool LedRed(bool state, bool flashing = false) {
			ledRedState = state;
			ledRedFlashMode = flashing;
			return ledRedState;
		}
		
		// Возвращает TRUE если желтый диод пульта включен
		bool IsOnLedYellow() {
			return ledYellowState;
		}
		
		// Возвращает TRUE если красный диод пульта включен
		bool IsOnLedRed() {
			return ledRedState;
		}
		
		// Общение с устройством. Должно вызываться постоянно (напр, каждый цикл). Возвращает true если сеанс связи успешен
		bool Communication() {
			bool _communicationOk = false;
			actualPressedKey = 0;
			// Открыть трубу 0 по адресу устройства-слейва на запись
			radio->openWritingPipe(deviceAddr);
			// Собрать сообщение-команду управления выходами (светодиодами) устройства
			// telegram.type = TelType::WriteOutputs;
			telegram.type = TelType::Null;
			telegram.flag = TelFlag::Null;
			telegram.data = PackBits(false,false,false,false,ledRedFlashMode,ledYellowFlashMode,ledRedState,ledYellowState);
			telegram.data1 = 0;
			telegram.data2 = 0;
			// Отправить сообщение в трубу 0, открытую по адресу устройства-слейва на запись
			unsigned int _compressedTelegram = CompressSimpleTelegram(telegram);							// Сжать телеграмму
			bool writeSuccessful = radio->write(&_compressedTelegram, sizeof(_compressedTelegram));			// Отправить сжатую
			if (writeSuccessful) {
				// Отправлено успешно
				radio->startListening();
				if (radio->available()) {
					// Получен ACK Payload
					_compressedTelegram = 0;
					radio->read(&_compressedTelegram, sizeof(_compressedTelegram));							// Прочитать сжатую телеграмму
					telegram = DecompressSimpleTelegram(_compressedTelegram);								// Распаковать
					if (telegram.type == TelType::Reply) {
						// Тип полученного сообщения - состояние устройства
						_communicationOk = true;
						linkSuccessCounter++;
						// Записать текущее состояние
						actualPressedKey = telegram.data;
						// Установить флаг нажатия
						if (actualPressedKey != 0) {
							pressedKey = actualPressedKey;
						}
					}
					else {
						// Тип полученного сообщения - не состояние устройства
						linkFailedCounter++;
					}
				}
				else {
					// ACK не получен
					linkFailedCounter++;
				}
			}
			else {
				// Отправка не успешна
				linkFailedCounter++;
			}
			radio->stopListening();
			if (_communicationOk) {
				linkOk = true;
			}
			return _communicationOk;
		}
};

// Модуль RGB
class RGBModule : public Module {
	private:
		// Требуемые состояния выходов по цветам
		byte requiedR = 0;
		byte requiedG = 0;
		byte requiedB = 0;

		bool requiedOn = false;	// Требуемое состояние включено или выключено
		bool actualOn = false;	// Требуемое состояние включено или выключено

	public:
		// Конструктор, запись адреса устройства
		RGBModule(byte deviceID, RF24 *pRadio) {
			// Вычисляем 5ти байтный адрес по deviceID из массива, определенного в Communication.h
			memcpy(deviceAddr,address[deviceID],sizeof(address[deviceID]));
			radio = pRadio;
			this->deviceID = deviceID;
		}

		// Отключение неиспользуемых родительских методов
		// void SetSensorType(bool isNormalClose) = delete;
		// void SetResponceNumber(byte respNumber) = delete;
		// void SetDebounceDelay(int debounceDelay) = delete;

		// Задание цвета без изменения состояния вкл/выкл
		void SetColor(byte red, byte green, byte blue) {
			requiedR = red;
			requiedG = green;
			requiedB = blue;
		}

		// Включение установленного цвета. Возвращает реальное состояние вкл/выкл, но делает это не мгновенно, а асинхронно
		bool Set(byte red, byte green, byte blue) {
			SetColor(red,green,blue);
			requiedOn = true;
			return actualOn;
		}
	
		// Включение последнего заданного цвета. Возвращает реальное состояние вкл/выкл, но делает это не мгновенно, а асинхронно
		bool On() {
			requiedOn = true;
			return actualOn;
		}
		
		// Выключение нагрузки. Возвращает реальное состояние, но делает это не мгновенно, а асинхронно
		bool Off() {
			requiedOn = false;
			return actualOn;
		}
		
		// Установка состояния последнего заданного цвета вкл/выкл. Возвращает реальное состояние, но делает это не мгновенно, а асинхронно
		bool SetState(bool state) {
			requiedOn = state;
			return actualOn;
		}
		
		// Возвращает TRUE если выход 0 сейчас включен.  Инфа обновляется только после команд включения или выключения!
		bool IsOn() {
			return actualOn;
		}
		
		// Общение с устройством. Должно вызываться постоянно (напр, каждый цикл). Возвращает true если сеанс связи успешен
		bool Communication() {
			bool _communicationOk = false;
			// Открыть трубу 0 по адресу устройства-слейва на запись
			radio->openWritingPipe(deviceAddr);
			// Собрать сообщение-команду управления выходами устройства
			// telegram.type = TelType::WriteOutputs;
			telegram.type = TelType::Null;
			telegram.flag = TelFlag::Null;
			telegram.data = requiedR;
			telegram.data1 = requiedG;
			telegram.data2 = requiedB;
			// Отправить сообщение в трубу 0, открытую по адресу устройства-слейва на запись
			unsigned long _compressedFullTelegram = CompressFullTelegram(telegram);								// Сжать телеграмму
			bool writeSuccessful = radio->write(&_compressedFullTelegram, sizeof(_compressedFullTelegram));		// Отправить сжатую
			if (writeSuccessful) {
				// Отправлено успешно
				radio->startListening();
				if (radio->available()) {
					// Получен ACK Payload
					unsigned int _compressedSimpleTelegram = 0;
					radio->read(&_compressedSimpleTelegram, sizeof(_compressedSimpleTelegram));					// Прочитать сжатую телеграмму
					telegram = DecompressSimpleTelegram(_compressedSimpleTelegram);								// Распаковать
					if (telegram.type == TelType::Reply) {
						// Тип полученного сообщения - состояние устройства
						_communicationOk = true;
						linkSuccessCounter++;
						// Записать текущее состояние
						actualOn = bitRead(telegram.data,0);
					}
					else {
						// Тип полученного сообщения - не состояние устройства
						_communicationOk = false;
						linkFailedCounter++;
					}
				}
				else {
					// ACK не получен
					linkFailedCounter++;
				}
			}
			else {
				// Отправка не успешна
				linkFailedCounter++;
			}
			radio->stopListening();
			if (_communicationOk) {
				linkOk = true;
			}
			return _communicationOk;
		}
};

// Комбинированный модуль (умная лампа)
class CombinedModule : public Module {
	private:
		bool actualStateSensor = false;					// Текущие состояния датчика модуля
		bool flagStateSensor = false;					// Флаг сработки датчика с последнего чтения
		bool actualStateRelay = false;					// Реальное состояние реле модуля
		bool requiedStateRelay = false;					// Требуемое состояние реле модуля
		bool trg = false;								// Триггер определения фронта сработки датчика
		Mode::Mode actualMode = Mode::Mode::unknown; 	// Текущий режим работы модуля
		Mode::Mode requiedMode = Mode::Mode::online;	// Требуемый режим работы модуля
		bool changingMode = false;						// Изменение режима работы в процессе
		TonTimer changingModeTimer;						// Таймер на изменение режима работы
		const float CHANGING_MODE_TIME = 3.0;			// Время на изменение режима работы (сек)
	public:
		// Конструктор, запись адреса устройства
		CombinedModule(byte deviceID, RF24 *pRadio) {
			// Вычисляем 5ти байтный адрес по deviceID из массива, определенного в Communication.h
			memcpy(deviceAddr,address[deviceID],sizeof(address[deviceID]));
			radio = pRadio;
			this->deviceID = deviceID;
		}
		
		// Возвращает TRUE если датчик сейчас включен
		bool IsSensorOn() {
			return actualStateSensor;
		}

		// Возвращает TRUE если датчик включался с последней проверки этим методом
		bool WasSensorOn() {
			bool _tmpBool = flagStateSensor;
			flagStateSensor = false;
			return _tmpBool;
		}

		// Возвращает TRUE на 1 цикл программы в момент обнаружения включения датчика
		bool TrgSensorOn() {
			return (actualStateSensor && !trg);
		}

		// Включение реле. Возвращает реальное состояние, но делает это не мгновенно, а асинхронно
		bool On() {
			requiedStateRelay = true;
			return actualStateRelay;
		}
		
		// Выключение реле. Возвращает реальное состояние, но делает это не мгновенно, а асинхронно
		bool Off() {
			requiedStateRelay = false;
			return actualStateRelay;
		}

		// Установка состояния реле. Возвращает реальное состояние, но делает это не мгновенно, а асинхронно
		bool SetState(bool state) {
			requiedStateRelay = state;
			return actualStateRelay;
		}

		// Возвращает TRUE если реле сейчас включено. Инфа обновляется только после команд включения или выключения!
		bool IsRelayOn() {
			return actualStateRelay;
		}

		// Возвращает текущий режим работы модуля
		Mode::Mode ActualMode() {
			return actualMode;
		}

		// Установить режим работы модуля, возвращает реальный установленный режим, но делает это не мгновенно, а асинхронно
		Mode::Mode SetMode(Mode::Mode mode) {
			changingMode = true;
			requiedMode = mode;
			return actualMode;
		}

		// Выполняет служебные действия, необходимо вызывать каждый цикл в конце кода
		void Processing() {
			// Детекция фронта срабатывания датчика
			trg = actualStateSensor;
			// Прекращение отправки команды на изменение режима работы по таймауту
			changingModeTimer.Parameters(changingMode,CHANGING_MODE_TIME);
			if (changingModeTimer.Q()) {
				changingMode = false;
			}
		}
		
		// Общение с устройством. Должно вызываться постоянно (напр, каждый цикл). Возвращает true если сеанс связи успешен
		bool Communication() {
			bool _communicationOk = false;
			// Открыть трубу 0 по адресу устройства-слейва на запись
			radio->openWritingPipe(deviceAddr);
			// Собрать сообщение-команду чтение входов устройства
			if (changingMode) {
				// Идет смена режима модуля
				telegram.type = TelType::CombinedSetMode;
				telegram.flag = TelFlag::Null;
				telegram.data = (byte)requiedMode;
			}
			else {
				// Идет штатный опрос модуля
				telegram.type = TelType::Null;
				telegram.flag = TelFlag::Null;
				telegram.data = requiedStateRelay;
			}
			telegram.data1 = 0;
			telegram.data2 = 0;
			// Отправить сообщение в трубу 0, открытую по адресу устройства-слейва на запись
			unsigned int _compressedSimpleTelegram = CompressSimpleTelegram(telegram);									// Сжать телеграмму
			bool writeSuccessful = radio->write(&_compressedSimpleTelegram, sizeof(_compressedSimpleTelegram));			// Отправить сжатую
			if (writeSuccessful) {
				// Отправлено успешно
				radio->startListening();
				if (radio->available()) {
					// Получен ACK Payload
					unsigned long _compressedFullTelegram = 0;
					radio->read(&_compressedFullTelegram, sizeof(_compressedFullTelegram));								// Прочитать сжатую телеграмму
					telegram = DecompressFullTelegram(_compressedFullTelegram);											// Распаковать
					if (telegram.type == TelType::Reply) {
						// Тип полученного сообщения - состояние устройства
						_communicationOk = true;
						linkSuccessCounter++;
						// Data:    бит 0 - состояние датчика, бит 1 - состояние реле
  						// Data 1:  текущий режим
						// Записать текущее состояние модуля
						actualStateSensor = bitRead(telegram.data,0);
						actualStateRelay = bitRead(telegram.data,1);
						actualMode = (Mode::Mode)telegram.data1;
						// Установка флага сработки
						if (actualStateSensor) flagStateSensor = true;
						// Сброс флага установки режима если режим успешно установлен
						if (actualMode == requiedMode) changingMode = false;
					}
					else linkFailedCounter++; 	// Тип полученного сообщения - не состояние устройства
				}
				else linkFailedCounter++; 		// ACK не получен
			}
			else linkFailedCounter++; 			// Отправка не успешна
			radio->stopListening();
			if (_communicationOk) {
				linkOk = true;
			}
			return _communicationOk;
		}
};