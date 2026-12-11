#include <stdbool.h>
#include <stdint.h>

#include "board.h"
#include "core/wall_time.h"
#include "cru.h"
#include "device/audio_math.h"
#include "gpio.h"
#include "hal/clock.h"
#include "registers.h"

#define I2C1_BASE 0x40050000u
#define RTC_CON (I2C1_BASE + 0x00u)
#define RTC_CLKDIV (I2C1_BASE + 0x04u)
#define RTC_MRXADDR (I2C1_BASE + 0x08u)
#define RTC_MRXRADDR (I2C1_BASE + 0x0Cu)
#define RTC_MTXCNT (I2C1_BASE + 0x10u)
#define RTC_MRXCNT (I2C1_BASE + 0x14u)
#define RTC_IEN (I2C1_BASE + 0x18u)
#define RTC_IPD (I2C1_BASE + 0x1Cu)
#define RTC_TXDATA (I2C1_BASE + 0x100u)
#define RTC_RXDATA (I2C1_BASE + 0x200u)
#define GRF_PIN_GROUPS (GRF_BASE + 0xBCu)
#define GRF_I2C1_GROUP_C 0x000C0008u
#define MRXADDR_VALID 0x01000000u

enum {
    GATE_I2C1 = 0x84,
    RESET_I2C1 = 0x1B,
    PIN_FUNCTION_I2C1C = 3,
    ENABLE = 0x01,
    MODE_RECEIVE = 0x02,
    START = 0x08,
    STOP = 0x10,
    NAK_LAST = 0x20,
    ALL_PENDING = 0x7F,
    TX_DONE = 0x04,
    RX_DONE = 0x08,
    START_DONE = 0x10,
    STOP_DONE = 0x20,
    NAK = 0x40,
    TIMEOUT_MS = 5,
    BUS_KHZ = 100,
    RESET_US = 200,
    CHIP_WRITE = 0xA2,
    CHIP_READ = CHIP_WRITE + 1,
    CONTROL_REGISTER = 0x00,
    SECONDS_REGISTER = 0x02,
    FAILURES_BEFORE_GIVING_UP = 3,
    BYTES_PER_WORD = 4,
    BITS_PER_BYTE = 8,
    WRITE_FRAME_BYTES = 4 + WALL_TIME_RTC_BYTES
};

static const GpioPin RTC_PINS[2] = {{2, 12}, {2, 13}};
static bool started;
static uint8_t failures;
static uint32_t pin_functions[2];

static bool wait_pending(uint32_t bits)
{
    uint32_t begun = hal_clock_milliseconds();
    while ((register_read(RTC_IPD) & bits) == 0) {
        if (hal_clock_milliseconds() - begun >= TIMEOUT_MS) {
            return false;
        }
    }
    return true;
}

static void start_bus(void)
{
    if (started) {
        return;
    }
    started = true;
    pin_functions[0] = gpio_function(RTC_PINS[0]);
    pin_functions[1] = gpio_function(RTC_PINS[1]);
    cru_gate(GATE_I2C1, true);
    gpio_mux(RTC_PINS[0], PIN_FUNCTION_I2C1C);
    gpio_mux(RTC_PINS[1], PIN_FUNCTION_I2C1C);
    register_write(GRF_PIN_GROUPS, GRF_I2C1_GROUP_C);
    cru_reset(RESET_I2C1, true);
    board_delay_us(RESET_US);
    cru_reset(RESET_I2C1, false);
    register_write(RTC_CON, 0);
}

static bool begin(uint32_t mode)
{
    register_write(RTC_CLKDIV, i2c_clock_divider(board_pclk_hz(), BUS_KHZ));
    register_write(RTC_IPD, ALL_PENDING);
    register_write(RTC_CON, ENABLE | mode | START);
    if (!wait_pending(START_DONE)) {
        return false;
    }
    register_write(RTC_IPD, START_DONE);
    register_write(RTC_CON, ENABLE | mode);
    return true;
}

static bool end(void)
{
    register_write(RTC_IPD, ALL_PENDING);
    register_write(RTC_CON, ENABLE | STOP);
    bool stopped = wait_pending(STOP_DONE);
    register_write(RTC_IPD, ALL_PENDING);
    register_write(RTC_CON, 0);
    return stopped;
}

static bool send(const uint8_t *bytes, uint32_t count)
{
    if (!begin(0)) {
        end();
        return false;
    }
    for (uint32_t word = 0; word * BYTES_PER_WORD < count; word++) {
        uint32_t value = 0;
        for (uint32_t byte = 0; byte < BYTES_PER_WORD && word * BYTES_PER_WORD + byte < count;
             byte++) {
            value |= (uint32_t)bytes[word * BYTES_PER_WORD + byte] << (BITS_PER_BYTE * byte);
        }
        register_write(RTC_TXDATA + BYTES_PER_WORD * word, value);
    }
    register_write(RTC_IPD, ALL_PENDING);
    register_write(RTC_MTXCNT, count);
    bool sent = wait_pending(TX_DONE | NAK) && (register_read(RTC_IPD) & NAK) == 0;
    return end() && sent;
}

static bool receive(uint8_t *bytes, uint32_t count)
{
    register_write(RTC_IPD, ALL_PENDING);
    register_write(RTC_IEN, 0);
    register_write(RTC_MRXADDR, MRXADDR_VALID + CHIP_READ);
    register_write(RTC_MRXRADDR, 0);
    if (!begin(MODE_RECEIVE)) {
        end();
        return false;
    }
    register_write(RTC_IPD, ALL_PENDING);
    register_write(RTC_CON, register_read(RTC_CON) | NAK_LAST);
    register_write(RTC_MRXCNT, count);
    bool received = wait_pending(RX_DONE);
    for (uint32_t index = 0; index < count; index++) {
        uint32_t word = register_read(RTC_RXDATA + BYTES_PER_WORD * (index / BYTES_PER_WORD));
        bytes[index] = (uint8_t)(word >> (BITS_PER_BYTE * (index % BYTES_PER_WORD)));
    }
    return end() && received;
}

static void release_bus(void)
{
    register_write(RTC_CON, 0);
    gpio_mux(RTC_PINS[0], pin_functions[0]);
    gpio_mux(RTC_PINS[1], pin_functions[1]);
    cru_reset(RESET_I2C1, true);
    cru_gate(GATE_I2C1, false);
}

static bool settle(bool worked)
{
    failures = worked ? 0 : (uint8_t)(failures + 1);
    if (failures >= FAILURES_BEFORE_GIVING_UP) {
        release_bus();
    }
    return worked;
}

bool hal_wall_clock_read(WallTime *time)
{
    if (failures >= FAILURES_BEFORE_GIVING_UP) {
        return false;
    }
    start_bus();
    static const uint8_t ADDRESS[2] = {CHIP_WRITE, SECONDS_REGISTER};
    uint8_t registers[WALL_TIME_RTC_BYTES];
    bool read = send(ADDRESS, sizeof ADDRESS) && receive(registers, sizeof registers);
    return settle(read) && wall_time_from_rtc(registers, time);
}

bool hal_wall_clock_write(WallTime time)
{
    if (failures >= FAILURES_BEFORE_GIVING_UP || !wall_time_valid(time)) {
        return false;
    }
    start_bus();
    uint8_t frame[WRITE_FRAME_BYTES] = {CHIP_WRITE, CONTROL_REGISTER, 0, 0};
    wall_time_to_rtc(time, frame + 4);
    return settle(send(frame, sizeof frame));
}
