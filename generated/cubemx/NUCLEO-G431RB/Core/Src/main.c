#include "main.h"

extern void robosurvivor_board_bootstrap(void);
void robosurvivor_board_bootstrap(void) __attribute__((weak));

void robosurvivor_board_bootstrap(void)
{
}

int main(void)
{
    robosurvivor_board_bootstrap();
    for (;;) {
    }
}
