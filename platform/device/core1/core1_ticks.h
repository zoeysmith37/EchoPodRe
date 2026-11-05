#pragma once

#include <stdint.h>

#include "device/core1_stream.h"
#include "device/tick_clock.h"
#include "registers.h"

enum {
    CORE1_TICKS_ENABLE = 0x7u,
    CORE1_TICK_MASK = 0x3FFFFu,
    CORE1_LOAD_WINDOW = 50000000u
};

#define CORE1_DEMCR 0xE000EDFCu
#define CORE1_DEMCR_TRACE 0x01000000u
#define CORE1_DWT_CTRL 0xE0001000u
#define CORE1_DWT_COUNTING 0x1u
#define CORE1_DWT_CYCLES 0xE0001004u
#define CORE1_CYCLE_MASK 0xFFFFFFFFu

static inline void core1_ticks_start(void)
{
    register_write(SYSTICK_RELOAD, CORE1_TICK_MASK);
    register_write(SYSTICK_CURRENT, 0);
    register_write(SYSTICK_CTRL, CORE1_TICKS_ENABLE);
    register_write(CORE1_DEMCR, register_read(CORE1_DEMCR) | CORE1_DEMCR_TRACE);
    register_write(CORE1_DWT_CYCLES, 0);
    register_write(CORE1_DWT_CTRL, register_read(CORE1_DWT_CTRL) | CORE1_DWT_COUNTING);
}

static inline uint32_t core1_cycles(void)
{
    return register_read(CORE1_DWT_CYCLES);
}

static inline uint32_t core1_ticks(void)
{
    return ~register_read(SYSTICK_CURRENT) & CORE1_TICK_MASK;
}

static inline void core1_ticks_measure(Core1Stream *stream)
{
    core1_stream_set_clock(stream, core1_cycles, CORE1_CYCLE_MASK, CORE1_LOAD_WINDOW);
}

static inline void core1_rest(void)
{
    register_write(SCB_ICSR, SCB_ICSR_PENDSTCLR);
    __asm__ volatile("dsb\n\twfi" ::: "memory");
}

static inline void core1_stream_forever(Core1Stream *stream)
{
    for (;;) {
        if (!core1_stream_step(stream) && core1_stream_resting(stream)) {
            core1_rest();
        }
    }
}
