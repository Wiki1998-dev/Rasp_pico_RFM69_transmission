#ifndef RFM69_TELEMETRY_H
#define RFM69_TELEMETRY_H


#include <stdio.h>
#include <stdint.h>
#include<stdbool.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "hardware/gpio.h"
#include "hardware/adc.h"


// Pin definitions
#define PIN_MISO 16
#define PIN_MOSI 19
#define PIN_SCK  18
#define PIN_CS   17 // Chip Select pin for RFM69
#define PIN_RST  9   // Reset pin - hardware reset for RFM69
#define PIN_DIO0 20  // Digital I/O 0 - interrupt signal from RFM69

//The SX1231 chip is controlled via ***memory-mapped registers** accessed through SPI. 
//Each register controls specific functionality (frequency, power, modulation, etc.). 
//The static const ensures these are compile-time constants stored in flash memory, not RAM.
// RFM69 register definitions
// From SX1231 datasheet
#define REG_FIFO          = 0x00;
#define REG_OPMODE        = 0x01;
#define REG_DATAMODUL     = 0x02;
#define REG_BITRATEMSB    = 0x03;
#define REG_BITRATELSB    = 0x04;
#define REG_FDEVMSB       = 0x05;
#define REG_FDEVLSB       = 0x06;
#define REG_FRFMSB        = 0x07;
#define REG_FRFMID        = 0x08;
#define REG_FRFLSB        = 0x09;
#define REG_PALEVEL       = 0x11;
#define REG_PARAMP        = 0x12;
#define REG_SYNCCONFIG    = 0x2E;
#define REG_SYNCVALUE1    = 0x2F;
#define REG_PACKETCONFIG1 = 0x37;
#define REG_PAYLOADLENGTH = 0x38;
#define REG_NODEADRS      = 0x39;
#define REG_BROADCASTADRS = 0x3A;
#define REG_FIFOTHRESH    = 0x3C;
#define REG_IRQFLAGS1     = 0x27;
#define REG_IRQFLAGS2     = 0x28;
#define REG_VERSION       = 0x10;
static const uint16_t crc16_polynomial = 0x1021; // CRC-16-CCITT polynomial--CRC-16-CCITT_0x1021_x^16+x^12+x^5+1

//operating modes 

#define MODE_SLEEP = 0x00;  // Lowest power (~0.1 µA)
#define MODE_STDBY = 0x04;  // Ready state (~1.25 mA)
#define MODE_TX = 0x0C;     // Transmitting (50-150 mA)
#define MODE_RX = 0x10;     // Receiving (~16 mA)

//telemetrey Packet Structure//based on data the sizes are set
typedef struct{
uint8_t header; //sync byte for packet alignment
uint8_t node_id; //// Identifies transmitter (multi-node networks)
uint16_t sequence; // Packet sequence number
uint16_t tempeture; // Temperature in centi-degrees Celsiusrequire more bytes and are slow to process on chips without FPUs), 
                    //Used fixed-point (int16_t temperature means actual temperature stored as value × 100)
uint16_t humidity; // Humidity in centi-percent
uint16_t pressure; // Pressure in Pascals
uint8_t rssi;     // Received Signal Strength Indicator
uint16_t battery;  // Battery voltage in millivolts
//uint16_t crc;      // CRC-8 checksum for data integrity--removed as chip auto calculate it so hardware crc is there no need for software crc
uint8_t footer;   // Packet footer (end marker)
}TelemetryPacket;

// Function prototypes
//1.initialisation by spi
void spi_rfm69_init(void);
//2.write registers in rfm69
void rfm69_write_reg(uint8_t reg, uint8_t value);
//3. set frequency
void rfm69_set_frequency(uint32_t freq_hz);
//4.power level control
void rfm69_set_power(int8_t power_dbm);
//modulation setup FSK
void rfm69_set_modulation_fsk(void);
//Packet transmission
void rfm69_send_packet(uint8_t *data, uint8_t len);
//read tempreture from adc 
float read_temperature(void);
void send_telemetry_packet(uint8_t node_id, uint16_t sequence);
bool rfm69_init(void);
uint8_t rfm69_read_reg(uint8_t reg);
void rfm69_set_mode(uint8_t mode);
void telemetry_init(void);
// UART pins (optional, for STM32 bridge)
#define UART_ID uart0
#define UART_TX_PIN 0
#define UART_RX_PIN 1
#define UART_BAUD 115200
void run_self_tests(void) ;

#endif // RFM69_TELEMETRY_H