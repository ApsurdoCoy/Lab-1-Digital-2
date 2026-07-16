/*
 * lab1 digital.c
 *
 * Created: 13/07/2026 11:12:12 a. m.
 * Author : Angel21
 */ 

/*
 * main.c
 * PRUEBA AISLADA: solo el display de 7 segmentos, sin contadores ni botones.
 *
 * Objetivo: verificar que el cableado a=A4, b=A5, c=D2, d=D3, e=D4, f=D5, g=D6
 * funciona correctamente y que D0/D1 ya no dan problemas al programar.
 *
 * Este programa simplemente muestra 0,1,2...9,0,1... en el display,
 * un numero por segundo, en un ciclo infinito.
 */

#define F_CPU 16000000UL

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdint.h>
#include "Display7s.h"

#define META 9 // Valor para ganar la carrera

// Estados del juego
typedef enum {
	ESPERA,
	CUENTA_REGRESIVA,
	CARRERA,
	FIN
} 
EstadoJuego_t;
volatile EstadoJuego_t estadoActual = ESPERA;
Display7s_t display;

// Variables para los jugadores (volátiles porque cambian en la interrupción)
volatile uint8_t contadorJ1 = 0;
volatile uint8_t contadorJ2 = 0;
volatile uint8_t ganador = 0;

volatile uint8_t debounceJ1 = 0;
volatile uint8_t debounceJ2 = 0;
volatile uint8_t estadoBotonJ1 = 1;
volatile uint8_t estadoBotonJ2 = 1;

// --- Funciones auxiliares para controlar los LEDs ---
void actualizarLedsJ1(uint8_t valor) {
	// 1. Apagar todos los LEDs del J1 primero
	PORTD &= ~(1 << PD7);
	PORTB &= ~((1 << PB0) | (1 << PB1) | (1 << PB2));
	
	// 2. Encender según los bits del valor
	if (valor & 0x01) PORTD |= (1 << PD7); // Bit 0
	if (valor & 0x02) PORTB |= (1 << PB0); // Bit 1
	if (valor & 0x04) PORTB |= (1 << PB1); // Bit 2
	if (valor & 0x08) PORTB |= (1 << PB2); // Bit 3
}

void actualizarLedsJ2(uint8_t valor) {
	// 1. Apagar todos los LEDs del J2 primero
	PORTB &= ~((1 << PB3) | (1 << PB4) | (1 << PB5));
	PORTC &= ~(1 << PC0);
	
	// 2. Encender según los bits del valor
	if (valor & 0x01) PORTB |= (1 << PB3); // Bit 0
	if (valor & 0x02) PORTB |= (1 << PB4); // Bit 1
	if (valor & 0x04) PORTB |= (1 << PB5); // Bit 2
	if (valor & 0x08) PORTC |= (1 << PC0); // Bit 3
}

// --- Configuración del Timer0 para anti-rebote ---
void Timer0_Init(void) {
	TCCR0A = (1 << WGM01); // Modo CTC
	TCCR0B = (1 << CS01) | (1 << CS00); // Prescaler 64
	OCR0A = 249; // Tope para 1 ms a 16 MHz
	TIMSK0 = (1 << OCIE0A); // Interrupción habilitada
	sei(); // Habilitar interrupciones globales
}

// --- Rutina de Interrupción (se ejecuta cada 1 ms) ---
ISR(TIMER0_COMPA_vect) {
	if (estadoActual == CARRERA) {
		
		// --- LECTURA JUGADOR 1 (PC2) ---
		uint8_t lecturaJ1 = (PINC & (1 << PC2)) ? 1 : 0;
		if (lecturaJ1 != estadoBotonJ1) {
			debounceJ1++;
			if (debounceJ1 >= 20) { // 20 ms de estabilidad
				estadoBotonJ1 = lecturaJ1;
				debounceJ1 = 0;
				if (estadoBotonJ1 == 0 && contadorJ1 < META) {
					contadorJ1++;
				}
			}
			} else {
			debounceJ1 = 0;
		}

		// --- LECTURA JUGADOR 2 (PC3) ---
		uint8_t lecturaJ2 = (PINC & (1 << PC3)) ? 1 : 0;
		if (lecturaJ2 != estadoBotonJ2) {
			debounceJ2++;
			if (debounceJ2 >= 20) {
				estadoBotonJ2 = lecturaJ2;
				debounceJ2 = 0;
				if (estadoBotonJ2 == 0 && contadorJ2 < META) {
					contadorJ2++;
				}
			}
			} else {
			debounceJ2 = 0;
		}
	}
}

// --- PROGRAMA PRINCIPAL ---
int main(void) {
	// Apagar USART
	UCSR0B &= ~((1 << RXEN0) | (1 << TXEN0));

	// Inicializar Display (D0 a D6)
	volatile uint8_t *ddrDisp[7]  = { &DDRD, &DDRD, &DDRD, &DDRD, &DDRD, &DDRD, &DDRD };
	volatile uint8_t *portDisp[7] = { &PORTD, &PORTD, &PORTD, &PORTD, &PORTD, &PORTD, &PORTD };
	const uint8_t pinDisp[7]      = { 5, 6, 1, 0, 2, 4, 3 };
	Display7s_Init(&display, ddrDisp, portDisp, pinDisp);

	// Configurar Entradas (Botones con Pull-Up)
	DDRC &= ~((1 << PC1) | (1 << PC2) | (1 << PC3)); // A1, A2, A3
	PORTC |= (1 << PC1) | (1 << PC2) | (1 << PC3);

	// Configurar Salidas (LEDs)
	DDRD |= (1 << PD7); // D7
	DDRB |= (1 << PB0) | (1 << PB1) | (1 << PB2) | (1 << PB3) | (1 << PB4) | (1 << PB5); // D8 a D13
	DDRC |= (1 << PC0); // A0
	
	// Asegurar que los LEDs arranquen apagados
	actualizarLedsJ1(0);
	actualizarLedsJ2(0);

	// Iniciar Timer
	Timer0_Init();

	while (1) {
		switch (estadoActual) {
			case ESPERA:
			if (!(PINC & (1 << PC1))) {
				_delay_ms(50);
				if (!(PINC & (1 << PC1))) {
					// Reiniciar contadores para una nueva partida
					contadorJ1 = 0;
					contadorJ2 = 0;
					actualizarLedsJ1(0);
					actualizarLedsJ2(0);
					estadoActual = CUENTA_REGRESIVA;
				}
			}
			break;

			case CUENTA_REGRESIVA:
			for (int8_t i = 5; i >= 0; i--) {
				Display7s_ShowNumber(&display, i);
				_delay_ms(1000);
			}
			Display7s_Clear(&display);
			estadoActual = CARRERA;
			break;

			case CARRERA:
			// Actualizar los LEDs en tiempo real
			actualizarLedsJ1(contadorJ1);
			actualizarLedsJ2(contadorJ2);

			// Detectar al ganador
			if (contadorJ1 >= META) {
				ganador = 1;
				estadoActual = FIN;
				} else if (contadorJ2 >= META) {
				ganador = 2;
				estadoActual = FIN;
			}
			break;

			case FIN:
			if (ganador == 1) {
				actualizarLedsJ1(15); // 15 = 1111 en binario (enciende los 4 LEDs)
				actualizarLedsJ2(0);  // Apaga los LEDs del J2
				Display7s_ShowNumber(&display, 1);
				} else if (ganador == 2) {
				actualizarLedsJ1(0);
				actualizarLedsJ2(15);
				Display7s_ShowNumber(&display, 2);
			}
			// Si presionan el botón de inicio nuevamente, vuelve al estado ESPERA
			if (!(PINC & (1 << PC1))) {
				_delay_ms(50);
				if (!(PINC & (1 << PC1))) {
					Display7s_Clear(&display);
					estadoActual = ESPERA;
				}
			}
			break;
		}
	}
}