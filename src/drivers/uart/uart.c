#include "uart.h"

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>

#include <libopencm3/cm3/cortex.h>
#include <libopencm3/cm3/nvic.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/usart.h>

#define TX_BUF_SIZE 256u
#define TX_BUF_MASK (TX_BUF_SIZE - 1u)

static volatile uint8_t tx_buf[TX_BUF_SIZE];
static volatile uint16_t tx_head; // producer (putcu) writes
static volatile uint16_t tx_tail; // consumer (ISR) writes

void uart_init(void) {
    rcc_periph_clock_enable(UART_RCC_PORT);
    rcc_periph_clock_enable(UART_RCC);

    gpio_mode_setup(UART_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, UART_TX_PIN | UART_RX_PIN);
    gpio_set_af(UART_PORT, UART_AF, UART_TX_PIN | UART_RX_PIN);

    usart_set_baudrate(UART_USART, UART_BAUD);
    usart_set_databits(UART_USART, 8);
    usart_set_stopbits(UART_USART, USART_STOPBITS_1);
    usart_set_parity(UART_USART, USART_PARITY_NONE);
    usart_set_flow_control(UART_USART, USART_FLOWCONTROL_NONE);
    usart_set_mode(UART_USART, USART_MODE_TX_RX);

    nvic_set_priority(NVIC_USART1_IRQ, 6 << (8 - 4));
    nvic_enable_irq(NVIC_USART1_IRQ);

    usart_enable(UART_USART);
}

// Enqueue one byte; drop it if the buffer is full The brief interrupt mask
// makes this safe against both the drain ISR and a second task calling putcu
static void enqueue(uint8_t c) {
    CM_ATOMIC_CONTEXT();

    uint16_t next = (uint16_t)((tx_head + 1u) & TX_BUF_MASK);
    if (next != tx_tail) { // not full
        tx_buf[tx_head] = c;
        tx_head = next;
        usart_enable_tx_interrupt(UART_USART); // kick the drain
    }
}

void putcu(char c) {
    if (c == '\n') {
        enqueue('\r'); // CRLF for dumb terminals
    }
    enqueue((uint8_t)c);
}

// Drain the ring one byte per TXE. When empty, mask the interrupt so it stops
// re-firing (TXE stays asserted while the data register is empty).
void usart1_isr(void) {
    if (usart_get_flag(UART_USART, USART_FLAG_TXE)) {
        if (tx_tail == tx_head) {
            usart_disable_tx_interrupt(UART_USART);
        } else {
            usart_send(UART_USART, tx_buf[tx_tail]);
            tx_tail = (uint16_t)((tx_tail + 1u) & TX_BUF_MASK);
        }
    }
}

void uart_flush(void) {
    while (tx_tail != tx_head) {
        // The ISR drains the ring; just wait. Interrupts must be enabled here.
    }
    while (!usart_get_flag(UART_USART, USART_FLAG_TC)) {
        // Wait for the last byte to fully shift out (TXE empties one byte early).
    }
}

static void putintu(int val, int base, bool is_signed) {
    char buf[12];
    unsigned u;
    int i = 0;

    if (is_signed && val < 0) {
        putcu('-');
        u = (unsigned)(-(val + 1)) + 1u; // negate safely, even for INT_MIN
    } else {
        u = (unsigned)val;
    }

    do {
        int d = u % (unsigned)base;
        buf[i++] = (d < 10) ? ('0' + d) : ('a' + d - 10);
        u /= (unsigned)base;
    } while (u);

    while (i--) {
        putcu(buf[i]);
    }
}

void printu(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);

    for (const char *p = fmt; *p; p++) {
        if (*p != '%') {
            putcu(*p);
            continue;
        }

        p++; // consume
        switch (*p) {
        case 'd': {
            putintu(va_arg(ap, int), 10, true);
        }; break;
        case 'u': {
            putintu(va_arg(ap, int), 10, false);
        }; break;
        case 'x': {
            putintu(va_arg(ap, int), 16, false);
        }; break;
        case 'c': {
            putcu((char)va_arg(ap, int));
        }; break;
        case 's': {
            const char *s = va_arg(ap, char *);
            while (*s) {
                putcu(*s++);
            }
        }; break;
        case '%': {
            putcu('%');
        }; break;
        default: {
            printu("\nUnknown character!\n");
        }; break;
        }
    }

    va_end(ap);
}