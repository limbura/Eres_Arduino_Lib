// Опрос матричной клавиатуры 3х4
// Имеет недостатки, лучше использовать стороннюю библиотеку!

#pragma once

/*
c0 c1 c2
-- -- --
1  2  3 | r0
4  5  6 | r1
7  8  9 | r2
*  0  # | r3
*/

#include <Arduino.h>

class MatrixKeyboard {
	
	private:
	
		#define C_COUNT 3	// Количество столбцов
		#define R_COUNT 4	// Количество строк
		
		const char ERROR = '!'; // Возвращаемый символ ошибки
		
		// Таблица перевода адреса нажатой кнопки в ее ASCII символ
		const char keys[C_COUNT][R_COUNT] = {
			{ '1', '4', '7', '*' },	// c=0
			{ '2', '5', '8', '0' },	// c=1
			{ '3', '6', '9', '#' }	// c=2
			//r=0  r=1  r=2  r=3
		};
		
		// Используемые клавиатурой пины
		int pinsC[C_COUNT];
		int pinsR[R_COUNT];
		
	public:
	
		// Конструктор. C столбцы, R строки. Номера пинов, куда подключено.
		MatrixKeyboard(int pinC0, int pinC1, int pinC2, int pinR0, int pinR1, int pinR2, int pinR3) {
			// Запись номеров пинов куда подключена клавиатура
			pinsC[0] = pinC0;
			pinsC[1] = pinC1;
			pinsC[2] = pinC2;
			pinsR[0] = pinR0;
			pinsR[1] = pinR1;
			pinsR[2] = pinR2;
			pinsR[3] = pinR3;
			// Конфигурация пинов
			for (int i = 0; i < C_COUNT; i++) {
				pinMode(pinsC[i], INPUT_PULLUP);
			}
			for (int i = 0; i < R_COUNT; i++) {
				pinMode(pinsR[i], OUTPUT);
				digitalWrite(pinsR[i], false);
			}
		}
		
		// Вернуть символ нажатой кнопки. 
		// 0 если не нажата, ASCII символ если нажата, ASCII символ ERROR если был найден столбец с нажатой кнопкой, но в нем не найжена строка в которой она нажата
		char CheckKeyboard() {
			int pressedKeyC = -1;	// Столбец нажатой кнопки
			int pressedKeyR = -1;	// Строка нажатой кнопки
			for (int c = 0; c < C_COUNT; c++) {
				// Проверяем все столбцы на предмет логического нуля
				if (!digitalRead(pinsC[c])) {
					// Обнаружена нажатая кнопка в столбце, поиск строки в которой она нажата
					pressedKeyC = c;
					for (int r = 0; r < R_COUNT; r++) {
						// Проверяем все строки, по очереди переставая подавать 0
						digitalWrite(pinsR[r], true);
						if (digitalRead(pinsC[c])) {
							// После подачи 1 в строку, в столбце появилась 1 - кнопка нажата в этой строке
							pressedKeyR = r;
							digitalWrite(pinsR[r], false); 	// Вернуть пин строки в исходное состояние
							break; 							// Завершить цикл т.к. кнопка найдена
						} 
						else {
							// После подачи 1 в строку, в столбце не появилась 1 - кнопка нажата не в этой строке
							digitalWrite(pinsR[r], false); 	// Вернуть пин строки в исходное состояние
						}
					}
					break; // Завершить цикл т.к. кнопка либо найдена, либо произошла какая-то хрень
				}
			}
			char key = 0;
			if ((pressedKeyC != -1) && (pressedKeyR != -1)) {
				// Обнаружено нажатие кнопки и нажатая кнопка определена
				key = keys[pressedKeyC][pressedKeyR];
			}
			if ((pressedKeyC != -1) && (pressedKeyR == -1)) {
				// Ошибка: произошла какая-то хрень - нажатие кнопки в столбце обнаружено, но кнопка не найдена ни в одной строке
				key = ERROR;
			}
			return key;
		}
};
