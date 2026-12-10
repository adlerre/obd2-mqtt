// This program is free software; you can use it, redistribute it
// and / or modify it under the terms of the GNU General Public License
// (GPL) as published by the Free Software Foundation; either version 3
// of the License or (at your option) any later version.
//
// This program is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program, in a file called gpl.txt or license.txt.
// If not, write to the Free Software Foundation Inc.,
// 59 Temple Place - Suite 330, Boston, MA  02111-1307 USA
#ifndef DEVICE_WS_H
#define DEVICE_WS_H

#pragma once

#if defined(WS_A7670E)

#define MODEM_BAUDRATE                      (115200)
// Schematic V1/V2: UART_DTR via TXB0104 level shifter (GPIO 25 does not exist on the ESP32-S3).
// GPIO45 is a strapping pin (VDD_SPI), driving it after boot is fine.
#define MODEM_DTR_PIN                       (45)
#define MODEM_TX_PIN                        (18)
#define MODEM_RX_PIN                        (17)
// The modem boot pin needs to follow the startup sequence.
#define BOARD_PWRKEY_PIN                    (4)
#define BOARD_ADC_PIN                       (35)
// Switches the modem supply (HIGH = on), only if the DIP switch for the 4G module is off.
// PWRKEY is held active by hardware, the modem only stays off without supply.
#define BOARD_POWERON_PIN                   (33)
#define MODEM_RESET_PIN                     (5)
#define BOARD_MISO_PIN                      (2)
#define BOARD_MOSI_PIN                      (15)
#define BOARD_SCK_PIN                       (14)
#define BOARD_SD_CS_PIN                     (13)
#define MODEM_RESET_LEVEL                   HIGH
#define SerialAT                            Serial1

#define MODEM_GPS_ENABLE_GPIO               (-1)

#ifndef TINY_GSM_MODEM_A7670
#define TINY_GSM_MODEM_A7670
#endif

#define MAX17048_I2C_ADDRESS                0x36
#define MAX17048_I2C_SDA                    (3)
#define MAX17048_I2C_SCL                    (2)

#elif defined(WS_A7670E_R2)
#define MODEM_BAUDRATE                      (115200)
// Schematic V1/V2: UART_DTR via TXB0104 level shifter (GPIO 25 does not exist on the ESP32-S3).
// GPIO45 is a strapping pin (VDD_SPI), driving it after boot is fine.
#define MODEM_DTR_PIN                       (45)
#define MODEM_TX_PIN                        (18)
#define MODEM_RX_PIN                        (17)
// The modem boot pin needs to follow the startup sequence.
#define BOARD_PWRKEY_PIN                    (4)
#define BOARD_ADC_PIN                       (35)
// Switches the modem supply (HIGH = on), only if the DIP switch for the 4G module is off.
// PWRKEY is held active by hardware, the modem only stays off without supply.
// Schematic V2.0: GPIO21 -> R34 -> M2A gate (wired with BAT_SET from the DIP switch).
// Not GPIO 33 as on WS_A7670E: the ESP32-S3R8 has octal PSRAM, which uses GPIO 33-37.
#define BOARD_POWERON_PIN                   (21)
#define MODEM_RESET_PIN                     (5)
#define BOARD_MISO_PIN                      (2)
#define BOARD_MOSI_PIN                      (15)
#define BOARD_SCK_PIN                       (14)
#define BOARD_SD_CS_PIN                     (13)
#define MODEM_RESET_LEVEL                   HIGH
#define SerialAT                            Serial1

#define MODEM_GPS_ENABLE_GPIO               (127)

#ifndef TINY_GSM_MODEM_A7670
#define TINY_GSM_MODEM_A7670
#endif

#define MAX17048_I2C_ADDRESS                0x36
#define MAX17048_I2C_SDA                    (15)
#define MAX17048_I2C_SCL                    (16)
#endif

#endif //DEVICE_WS_H
