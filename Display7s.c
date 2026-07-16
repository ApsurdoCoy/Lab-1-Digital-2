/*
 * Display7s.c
 *
 * Created: 13/07/2026 11:13:49 a. m.
 *  Author: Angel21
 */ 
/*
 * display7s.c
 * Implementacion de la libreria del display de 7 segmentos (multi-puerto)
 */

#include "Display7s.h"

/* Codificacion de numeros 0-9. Bit i controla el segmento en pin[i]. */
/* bit0=a, bit1=b, bit2=c, bit3=d, bit4=e, bit5=f, bit6=g */
static const uint8_t hex_digits[] = {
    0x3F, // 0
    0x06, // 1
    0x5B, // 2
    0x4F, // 3
    0x66, // 4
    0x6D, // 5
    0x7D, // 6
    0x07, // 7
    0x7F, // 8
    0x6F  // 9
};

void Display7s_Init(Display7s_t *d,
                     volatile uint8_t *ddr[7],
                     volatile uint8_t *port[7],
                     const uint8_t pin[7])
{
    for (uint8_t i = 0; i < 7; i++) {
        d->port[i] = port[i];
        d->pin[i]  = pin[i];
        *ddr[i] |= (1 << pin[i]);     /* Configurar como salida */
        *port[i] &= ~(1 << pin[i]);   /* Apagar el segmento al inicio */
    }
}

void Display7s_ShowNumber(Display7s_t *d, uint8_t number)
{
    if (number > 9) return;

    uint8_t patron = hex_digits[number];

    for (uint8_t i = 0; i < 7; i++) {
        if (patron & (1 << i)) {
            *(d->port[i]) |= (1 << d->pin[i]);
        } else {
            *(d->port[i]) &= ~(1 << d->pin[i]);
        }
    }
}

void Display7s_Clear(Display7s_t *d)
{
    for (uint8_t i = 0; i < 7; i++) {
        *(d->port[i]) &= ~(1 << d->pin[i]);
    }
}