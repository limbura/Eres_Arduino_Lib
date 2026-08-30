// IEC-таймер задержки включения
// Важно! Parameters лучше вызывать каждый цикл. Если не вызывать более 71,6 минут, то время будет некорректным, однако таймер продолжит работать и сработает не позже чем его уставка

#pragma once

// Обозначение форматов времени: секунды, часы и т.д.
enum class TimeFormat : char
{
	Microseconds = 'u',
	Miliseconds = 'i',
	Seconds = 's',
	Minutes = 'm',
	Hours = 'H',
	Days = 'D',
	Months = 'M',
	Years = 'Y'
};

// Таймер
class TonTimer
{

private:
	uint32_t 	prevMicros 		= 0;							// Значение micros() при предыдущем обновлении
	uint64_t  	elapsedMicros 	= 0;							// Прошедшее время с запуска в мкс
	uint64_t 	presetMicros 	= 0;							// Заданное время срабатывания в мкс
	bool 		output 			= false;						// Сработка таймера
	bool 		initialized		= false;						// Таймер был инициализирован после запуска
	TimeFormat 	timeFormat 		= TimeFormat::Seconds;			// Формат времени таймера
	uint64_t convertToMicros(float value, TimeFormat format)	// Конвертация времени из указанного формата в мкс
	{
		switch (format)
		{
		case TimeFormat::Microseconds:
			return (uint64_t)(value);
		case TimeFormat::Miliseconds:
			return (uint64_t)(value * 1000.0f);
		case TimeFormat::Seconds:
			return (uint64_t)(value * 1000000.0f);
		case TimeFormat::Minutes:
			return (uint64_t)(value * 60000000.0f);
		case TimeFormat::Hours:
			return (uint64_t)(value * 3600000000.0f);
		case TimeFormat::Days:
			return (uint64_t)(value * 86400000000.0f);
		case TimeFormat::Months:
			// 30 дней
			return (uint64_t)(value * 2592000000000.0f);
		case TimeFormat::Years:
			// 360 дней
			return (uint64_t)(value * 31104000000000.0f);
		default:
			// Если формат указан неправильно — считать секундами
			return (uint64_t)(value * 1000000.0f);
		}
	}
	float convertFromMicros(uint64_t value, TimeFormat format) {	// Конвертация времени из мкс в указанный формат
        switch (format) {
            case TimeFormat::Microseconds:
                return (float)(value);
            case TimeFormat::Miliseconds:
                return (float)(value / 1000.0f);
            case TimeFormat::Seconds:
                return (float)(value / 1000000.0f);
            case TimeFormat::Minutes:
                return (float)(value / 60000000.0f);
            case TimeFormat::Hours:
                return (float)(value / 3600000000.0f);
            case TimeFormat::Days:
                return (float)(value / 86400000000.0f);
            case TimeFormat::Months:
                // 30 дней
                return (float)(value / 2592000000000.0f);
            case TimeFormat::Years:
                // 360 дней
                return (float)(value / 31104000000000.0f);
            default:
				// Если формат указан неправильно — считать секундами
                return (float)(value / 1000000.0f);
        }
    }

public:

	// Выход таймера
	bool Q()
	{
		return output;
	}

    // Прошедшее время с запуска таймера
    float ET() {
        return convertFromMicros(elapsedMicros, timeFormat);
    }

	// Работа таймера
	void Parameters(bool in, float presetTime, TimeFormat format = TimeFormat::Seconds)
	{
		// Выключение таймера
		if (!in)
		{
			initialized = false;
            output = false;
            elapsedMicros = 0;
            prevMicros = 0;
			return;
		}

		// Получить текущее время
		uint32_t _currentMicros = micros();

		// Первый цикл после запуска таймера
		if (!initialized) {
            initialized = true;
            prevMicros = _currentMicros;
            elapsedMicros = 0;
            output = false;
			timeFormat = format;
			presetMicros = convertToMicros(presetTime,format);
            return;
        }

		// Вычисление времени со старта таймера
		if (!output)
		{
			// Таймер считает
			uint32_t deltaMicros = _currentMicros - prevMicros;	// Прошедшее число мкс с прошлого вызова Parameters (верный результат даже если currentMicros перейдет через 0)
			elapsedMicros += deltaMicros;						// Добавить прошедшее время с прошлого вызова к общему накопленному времени с запуска таймера
			prevMicros = _currentMicros;
			// Проверка достижения уставки времени
			if (elapsedMicros >= presetMicros) {
				output = true;
				elapsedMicros = presetMicros;
			}
		}

	}

};