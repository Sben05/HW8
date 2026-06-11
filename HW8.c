#include <stdio.h>
#include <math.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"

#define SPI_PORT        spi0
#define PIN_MISO        16
#define PIN_CS_DAC      17
#define PIN_SCK         18
#define PIN_MOSI        19
#define PIN_CS_RAM      13

#define NUM_SAMPLES     1000

#define RAM_WRSR        0x01
#define RAM_WRITE       0x02
#define RAM_READ        0x03
#define RAM_SEQ         0x40

static inline void cs_select(uint pin) {
    asm volatile("nop \n nop \n nop");
    gpio_put(pin, 0);
    asm volatile("nop \n nop \n nop");
}

static inline void cs_deselect(uint pin) {
    asm volatile("nop \n nop \n nop");
    gpio_put(pin, 1);
    asm volatile("nop \n nop \n nop");
}

void ram_config() {
    uint8_t cmd[2] = { RAM_WRSR, RAM_SEQ };
    cs_select(PIN_CS_RAM);
    spi_write_blocking(SPI_PORT, cmd, 2);
    cs_deselect(PIN_CS_RAM);
}

void ram_store(uint16_t addr, uint16_t val) {
    uint8_t cmd[5] = {
        RAM_WRITE,
        (addr >> 8) & 0xFF,
        addr & 0xFF,
        (val  >> 8) & 0xFF,
        val & 0xFF
    };
    cs_select(PIN_CS_RAM);
    spi_write_blocking(SPI_PORT, cmd, 5);
    cs_deselect(PIN_CS_RAM);
}

uint16_t ram_load(uint16_t addr) {
    uint8_t cmd[3] = { RAM_READ, (addr >> 8) & 0xFF, addr & 0xFF };
    uint8_t rx[2];
    cs_select(PIN_CS_RAM);
    spi_write_blocking(SPI_PORT, cmd, 3);
    spi_read_blocking(SPI_PORT, 0, rx, 2);
    cs_deselect(PIN_CS_RAM);
    return ((uint16_t)rx[0] << 8) | rx[1];
}

int main() {
    stdio_init_all();
    while (!stdio_usb_connected()) sleep_ms(100);
    printf("start\n");

    spi_init(SPI_PORT, 1000 * 1000);
    gpio_set_function(PIN_MISO,   GPIO_FUNC_SPI);
    gpio_set_function(PIN_CS_DAC, GPIO_FUNC_SIO);
    gpio_set_function(PIN_SCK,    GPIO_FUNC_SPI);
    gpio_set_function(PIN_MOSI,   GPIO_FUNC_SPI);
    gpio_set_dir(PIN_CS_DAC, GPIO_OUT);
    gpio_put(PIN_CS_DAC, 1);
    gpio_set_dir(PIN_CS_RAM, GPIO_OUT);
    gpio_put(PIN_CS_RAM, 1);

    ram_config();
    printf("ram ready\n");

    for (int i = 0; i < NUM_SAMPLES; i++) {
        float v     = 1.65f * sinf(2.0f * (float)M_PI * i / NUM_SAMPLES) + 1.65f;
        uint16_t raw = (uint16_t)(v / 3.3f * 1023.0f);
        uint16_t word = (1 << 14) | (1 << 13) | (1 << 12) | ((raw & 0x3FF) << 2);
        ram_store(2 * i, word);
    }
    printf("waveform stored\n");

    while (true) {
        for (int i = 0; i < NUM_SAMPLES; i++) {
            uint16_t word = ram_load(2 * i);
            uint8_t buf[2] = { word >> 8, word & 0xFF };
            cs_select(PIN_CS_DAC);
            spi_write_blocking(SPI_PORT, buf, 2);
            cs_deselect(PIN_CS_DAC);
            sleep_ms(1);
        }
    }
}
