/*
 * Sistem de detectare a nivelurilor
 * Senzor analogic pe A0
 * LED-uri:
 *   - Verde (Pin 2) - Nivel sc?zut
 *   - Galben (Pin 3) - Nivel mediu
 *   - Ro?u (Pin 4) - Nivel maxim
 */

#include <avr/io.h>
#include <avr/interrupt.h>
#define F_CPU 16000000UL
#include <util/delay.h>

// Pinii LED-urilor
#define LED_VERDE PD2
#define LED_GALBEN PD3
#define LED_ROSU PD4

// Pinul senzorului
#define SENZOR_PIN 0

// Mesaje UART
const char MSG_INIT[] = "Sistem pornit\r\n";
const char MSG_LOW[] = "Nivel scazut\r\n";
const char MSG_MED[] = "Nivel mediu\r\n";
const char MSG_HIGH[] = "Nivel maxim\r\n";

// Func?ie pentru ini?ializarea porturilor
void init_ports() {
    DDRD |= (1 << LED_VERDE) | (1 << LED_GALBEN) | (1 << LED_ROSU); // Configurare LED-uri ca ie?ire
    PORTD &= ~((1 << LED_VERDE) | (1 << LED_GALBEN) | (1 << LED_ROSU)); // Oprire LED-uri
}

// Func?ie pentru ini?ializarea UART
void init_uart() {
    UBRR0H = 0;
    UBRR0L = 103; // Baud rate 9600
    UCSR0B = (1 << TXEN0) | (1 << RXEN0) | (1 << RXCIE0); // Activare transmisie, recep?ie ?i întrerupere RX
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00); // Format 8N1
}

// Func?ie pentru trimiterea unui mesaj prin UART
void uart_send(const char *msg) {
    while (*msg) {
        while (!(UCSR0A & (1 << UDRE0))); // A?teptare buffer gol
        UDR0 = *msg++;
    }
}

// Func?ie pentru trimiterea unei valori numerice prin UART
void uart_send_value(uint16_t value) {
    char buffer[10];
    uint8_t i = 0;

    // Conversie valoare în ?ir de caractere (f?r? itoa)
    do {
        buffer[i++] = (value % 10) + '0';
        value /= 10;
    } while (value > 0);

    // Afi?are în ordine invers?
    while (i > 0) {
        while (!(UCSR0A & (1 << UDRE0))); // A?teptare buffer gol
        UDR0 = buffer[--i];
    }
}

// Func?ie pentru ini?ializarea ADC
void init_adc() {
    ADMUX = (1 << REFS0) | SENZOR_PIN; // Referin?? AVcc, canal A0
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1); // Activare ADC, prescaler 64
}

// Func?ie pentru citirea valorii de la ADC
uint16_t read_adc() {
    ADCSRA |= (1 << ADSC); // Porne?te conversia
    while (!(ADCSRA & (1 << ADIF))); // A?teptare conversie complet?
    ADCSRA |= (1 << ADIF);           // Resetare flag ADIF
    return ADC;
}

// Func?ie pentru controlul LED-urilor
void set_led_level(uint8_t level) {
    switch (level) {
        case 0: // Nivel sc?zut
            PORTD |= (1 << LED_VERDE);
            PORTD &= ~((1 << LED_GALBEN) | (1 << LED_ROSU));
            break;
        case 1: // Nivel mediu
            PORTD |= (1 << LED_GALBEN);
            PORTD &= ~((1 << LED_VERDE) | (1 << LED_ROSU));
            break;
        case 2: // Nivel maxim
            PORTD |= (1 << LED_ROSU);
            PORTD &= ~((1 << LED_VERDE) | (1 << LED_GALBEN));
            break;
        default: // Niciun nivel
            PORTD &= ~((1 << LED_VERDE) | (1 << LED_GALBEN) | (1 << LED_ROSU));
            break;
    }
}

// Variabile globale
volatile uint8_t nivel_curent = 0;
volatile uint8_t afisare_nivel = 0; // Flag pentru afi?are nivel detaliat (pe tasta 'n')
volatile uint16_t valoare_senzor = 0; // Stocare valoare senzor

// ISR pentru recep?ia serial?
ISR(USART_RX_vect) {
    char cmd = UDR0; // Comand? primit?
    if (cmd == 'n') {
        afisare_nivel = 1; // Setez flagul pentru afi?are nivel detaliat
    }
}

// Func?ie principal?
int main(void) {
    init_ports();
    init_uart();
    init_adc();
    uart_send(MSG_INIT);

    sei(); // Activare întreruperi globale

    while (1) {
        // Citire valoare senzor
        valoare_senzor = read_adc();

        // Determinare nivel
        if (valoare_senzor < 280) {
            nivel_curent = 0; // Nivel sc?zut
        } else if (valoare_senzor < 564) {
            nivel_curent = 1; // Nivel mediu
        } else {
            nivel_curent = 2; // Nivel maxim
        }

        // Actualizare LED-uri
        set_led_level(nivel_curent);

        // Afi?are continu? a valorii senzorului
        uart_send("Valoare senzor: ");
        uart_send_value(valoare_senzor);
        uart_send("\r\n");

        // Afi?are nivel detaliat pe ap?sare tasta 'n'
        if (afisare_nivel) {
            if (nivel_curent == 0) {
                uart_send(MSG_LOW);
            } else if (nivel_curent == 1) {
                uart_send(MSG_MED);
            } else if (nivel_curent == 2) {
                uart_send(MSG_HIGH);
            }
            afisare_nivel = 0; // Resetez flagul
        }

        // Mic? întârziere pentru stabilizare
        _delay_ms(500);
    }
}
