/*
 * Display7s.h
 *
 * Created: 13/07/2026 11:14:09 a. m.
 *  Author: Angel21
/*
 * Display7s.h
 * Libreria propia: Display de 7 segmentos
 * Laboratorio 1 - Electronica Digital 2 (IEMT)
 *
 * Version multi-puerto configurada para usar los pines PD0 a PD6.
 * Nota: Recordar apagar el modulo USART en el main para liberar PD0(RX) y PD1(TX):
 * UCSR0B &= ~((1 << RXEN0) | (1 << TXEN0));
 *
 * Orden de segmentos: indice 0=a, 1=b, 2=c, 3=d, 4=e, 5=f, 6=g
 */

#ifndef DISPLAY7S_H_
#define DISPLAY7S_H_

#include <avr/io.h>
#include <stdint.h>

typedef struct {
    volatile uint8_t *port[7];
    uint8_t pin[7];
} Display7s_t;

/*
 * Ejemplo de inicializacion utilizando el Puerto D completo (incluyendo RX0 y TX1):
 *
 *   volatile uint8_t *ddrDisp[7]  = {&DDRD, &DDRD, &DDRD, &DDRD, &DDRD, &DDRD, &DDRD};
 *   volatile uint8_t *portDisp[7] = {&PORTD, &PORTD, &PORTD, &PORTD, &PORTD, &PORTD, &PORTD};
 *   const uint8_t pinDisp[7] = {0, 1, 2, 3, 4, 5, 6};
 *   Display7s_Init(&display, ddrDisp, portDisp, pinDisp);
 */
void Display7s_Init(Display7s_t *d,
                     volatile uint8_t *ddr[7],
                     volatile uint8_t *port[7],
                     const uint8_t pin[7]);

/* Muestra un digito de 0 a 9. Numeros fuera de rango se ignoran. */
void Display7s_ShowNumber(Display7s_t *d, uint8_t number);

/* Apaga todos los segmentos. */
void Display7s_Clear(Display7s_t *d);

#endif /* DISPLAY7S_H_ */