#ifndef UART_H
#define UART_H

#define UART_USART    USART1
#define UART_RCC      RCC_USART1
#define UART_PORT     GPIOA
#define UART_RCC_PORT RCC_GPIOA
#define UART_TX_PIN   GPIO9
#define UART_RX_PIN   GPIO10
#define UART_AF       GPIO_AF7
#define UART_BAUD     115200

void uart_init(void);
void putcu(char c);
void printu(const char *fmt, ...);
void uart_flush(void); // block until the TX ring is fully drained (boot/fault only)

// ANSI SGR escapes for the debug terminal. These are plain string literals, so
// they concatenate straight into a printu format:
//   printu(C_GREEN "lynx boot" C_RESET "\n");
//   printu(C_RED "imu init failed" C_RESET "\n");
// Always close a colored run with C_RESET or it bleeds into later output. The
// codes are inert bytes on the wire — a terminal without ANSI just shows them.
#define C_RESET   "\033[0m"
#define C_BOLD    "\033[1m"
#define C_DIM     "\033[2m"
#define C_RED     "\033[31m"
#define C_GREEN   "\033[32m"
#define C_YELLOW  "\033[33m"
#define C_BLUE    "\033[34m"
#define C_MAGENTA "\033[35m"
#define C_CYAN    "\033[36m"
#define C_WHITE   "\033[37m"

#endif // UART_H
