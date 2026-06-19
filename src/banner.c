#include "banner.h"

#include "drivers/uart/uart.h"

void print_banner(void) {
    static const char *const art[] = {
        " ██╗     ██╗   ██╗███╗   ██╗██╗  ██╗", " ██║     ╚██╗ ██╔╝████╗  ██║╚██╗██╔╝",
        " ██║      ╚████╔╝ ██╔██╗ ██║ ╚███╔╝ ", " ██║       ╚██╔╝  ██║╚██╗██║ ██╔██╗ ",
        " ███████╗   ██║   ██║ ╚████║██╔╝ ██╗", " ╚══════╝   ╚═╝   ╚═╝  ╚═══╝╚═╝  ╚═╝",
    };
    printu(C_BOLD C_CYAN "\n");
    for (unsigned i = 0; i < sizeof(art) / sizeof(art[0]); i++) {
        printu("%s\n", art[i]);
        uart_flush();
    }
    printu(C_RESET C_DIM "    ✈  fixed-wing flight controller\n\n" C_RESET);
    uart_flush();
}
