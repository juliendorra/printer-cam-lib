#ifndef PC_CONTROLS_H
#define PC_CONTROLS_H
#include <stdint.h>
#define LANG(french,english) (fr?(french):(english))
enum { PC_HOLD_MS=1500, PC_STEPS=30 };
static inline unsigned pc_power_steps(uint32_t elapsed){
    return elapsed>=PC_HOLD_MS ? PC_STEPS : elapsed*PC_STEPS/PC_HOLD_MS;
}
static inline void pc_language(unsigned *french){ *french=!*french; }
#endif
