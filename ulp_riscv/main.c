/*
 * This program is free software; you can use it, redistribute it
 * and / or modify it under the terms of the GNU General Public License
 * (GPL) as published by the Free Software Foundation; either version 3
 * of the License or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 *  WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program, in a file called gpl.txt or license.txt.
 *  If not, write to the Free Software Foundation Inc.,
 *  59 Temple Place - Suite 330, Boston, MA  02111-1307 USA
 */

/*
 * ULP-RISC-V program (ESP32-S3), runs while the main CPU is in deep sleep.
 *
 * Reads the cell voltage (VCELL) of the MAX17048 fuel gauge and wakes the main CPU when it rises
 * by at least vcell_threshold above the lowest value seen since going to sleep, e.g. because the
 * car starts charging the battery. It also wakes the main CPU when VCELL reaches vcell_ext_supply,
 * a voltage only an external supply (USB) holds, because a full battery cannot rise much more.
 *
 * After the modem has been switched off, the cell voltage recovers for a while without any
 * charging. During the first settle_runs measurements the reference therefore follows the
 * reading instead of keeping the lowest value.
 *
 * I2C is done in software on RTC GPIOs, so it works on any RTC capable pin (GPIO0-21). The RTC
 * I2C peripheral would only support GPIO0-3.
 *
 * The main CPU sets the pins, the threshold and the start value before starting the program.
 * The program is started periodically by the ULP timer and returns after one measurement.
 */

#include <stdint.h>
#include "ulp_riscv_utils.h"
#include "ulp_riscv_gpio.h"

#define MAX17048_ADDR       0x36
#define MAX17048_REG_VCELL  0x02

// half SCL period, ~25 kHz. Slow enough for the weak internal pull-ups.
#define I2C_HALF_PERIOD_US  20
#define I2C_STRETCH_US      1000

/* shared with the main CPU (visible as ulp_<name>) */
uint32_t sda_pin = 0;
uint32_t scl_pin = 0;
uint32_t vcell_threshold = 0;   // raw VCELL units (78.125 µV/LSB)
uint32_t vcell_ext_supply = 0;  // raw VCELL units, 0 = off
uint32_t vcell_min = 0;         // lowest VCELL since sleep, start value is set by the main CPU
uint32_t settle_runs = 0;       // measurements where vcell_min follows the reading
uint32_t vcell_last = 0;        // last VCELL reading
uint32_t i2c_errors = 0;        // failed readings (debug)

static gpio_num_t sda;
static gpio_num_t scl;

static void i2c_delay(void) {
    ulp_riscv_delay_cycles(I2C_HALF_PERIOD_US * ULP_RISCV_CYCLES_PER_US);
}

// open drain: drive low by enabling the output (level is always 0), release by disabling it
static void line_low(gpio_num_t pin) {
    ulp_riscv_gpio_output_enable(pin);
}

static void line_release(gpio_num_t pin) {
    ulp_riscv_gpio_output_disable(pin);
}

static void scl_release(void) {
    line_release(scl);
    // honor clock stretching
    for (int i = 0; i < I2C_STRETCH_US && !ulp_riscv_gpio_get_level(scl); i++) {
        ulp_riscv_delay_cycles(ULP_RISCV_CYCLES_PER_US);
    }
}

static void pin_setup(gpio_num_t pin) {
    ulp_riscv_gpio_init(pin);
    ulp_riscv_gpio_input_enable(pin);
    ulp_riscv_gpio_pullup(pin);
    ulp_riscv_gpio_pulldown_disable(pin);
    ulp_riscv_gpio_output_level(pin, 0);
    ulp_riscv_gpio_output_disable(pin);
}

static void i2c_start(void) {
    line_release(sda);
    scl_release();
    i2c_delay();
    line_low(sda);
    i2c_delay();
    line_low(scl);
    i2c_delay();
}

static void i2c_stop(void) {
    line_low(sda);
    i2c_delay();
    scl_release();
    i2c_delay();
    line_release(sda);
    i2c_delay();
}

// returns 1 on ACK
static int i2c_write_byte(uint8_t data) {
    for (int i = 7; i >= 0; i--) {
        if (data & (1 << i)) {
            line_release(sda);
        } else {
            line_low(sda);
        }
        i2c_delay();
        scl_release();
        i2c_delay();
        line_low(scl);
    }
    line_release(sda);
    i2c_delay();
    scl_release();
    i2c_delay();
    const int ack = !ulp_riscv_gpio_get_level(sda);
    line_low(scl);
    return ack;
}

static uint8_t i2c_read_byte(int ack) {
    uint8_t data = 0;
    line_release(sda);
    for (int i = 0; i < 8; i++) {
        i2c_delay();
        scl_release();
        i2c_delay();
        data = (data << 1) | ulp_riscv_gpio_get_level(sda);
        line_low(scl);
    }
    if (ack) {
        line_low(sda);
    }
    i2c_delay();
    scl_release();
    i2c_delay();
    line_low(scl);
    line_release(sda);
    return data;
}

static int max17048_read_reg16(uint8_t reg, uint32_t *value) {
    int ok = 0;
    i2c_start();
    if (i2c_write_byte(MAX17048_ADDR << 1) && i2c_write_byte(reg)) {
        // repeated start, MAX17048 expects register pointer + read in one transaction
        i2c_start();
        if (i2c_write_byte((MAX17048_ADDR << 1) | 1)) {
            const uint8_t msb = i2c_read_byte(1);
            const uint8_t lsb = i2c_read_byte(0);
            *value = ((uint32_t) msb << 8) | lsb;
            ok = 1;
        }
    }
    i2c_stop();
    return ok;
}

int main(void) {
    sda = (gpio_num_t) sda_pin;
    scl = (gpio_num_t) scl_pin;
    pin_setup(sda);
    pin_setup(scl);

    uint32_t vcell;
    if (!max17048_read_reg16(MAX17048_REG_VCELL, &vcell)) {
        i2c_errors++;
        return 0;
    }
    vcell_last = vcell;

    if (settle_runs > 0) {
        settle_runs--;
        vcell_min = vcell;
    } else if (vcell_min == 0 || vcell < vcell_min) {
        vcell_min = vcell;
    } else if (vcell >= vcell_min + vcell_threshold || (vcell_ext_supply > 0 && vcell >= vcell_ext_supply)) {
        // no further runs, the main CPU takes over the I2C pins after boot
        ulp_riscv_timer_stop();
        ulp_riscv_wakeup_main_processor();
    }

    // ulp_riscv_halt() is called when main returns, the ULP timer starts the program again
    return 0;
}
