#ifndef IWDG_H
#define IWDG_H

void iwdg_init(void); // ~500 ms timeout off the LSI
void iwdg_kick(void);

#endif // IWDG_H
