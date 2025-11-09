#include "rfm69_telemetry.h"

// ========== SPI FUNCTIONS ==========

void spi_rfm69_init(void){
        // Initialize SPI at 1 MHz (safe for RFM69)
    spi_init(spi0, 1000000);//1 MHz as in datasheet it supports up to 10 MHz
    spi_set_format(spi0, 8, 0, 0, SPI_MSB_FIRST); //data is sent and recieved in chunks of 8 bits "The RFM69HW's SPI interface and its FIFO buffer are explicitly designed to handle data in units of 8 bits per transfer"
    //CPOL=0 and CPHA=0, meaning the clock is low when idle, and data is captured on the rising edge, as required by RFM69.
    //The most significant bit is sent first, matching the RFM69 protocol.
//setting up GPIOs
    gpio_set_function(PIN_MISO, GPIO_FUNC_SPI);
    gpio_set_function(PIN_MOSI, GPIO_FUNC_SPI);
    gpio_set_function(PIN_SCK, GPIO_FUNC_SPI);
    gpio_init(PIN_CS);
    gpio_set_dir(PIN_CS,GPIO_OUT);

    gpio_put(PIN_CS, 1); // Deselect RFM69//to keep the RFM69 deselected when not actively communicating
    //Pulling CS low enables communication; set high when done, to avoid accidental changes.
    gpio_init(PIN_RST); 
    gpio_set_dir(PIN_RST, GPIO_OUT);
    gpio_put(PIN_RST, 1);  // Bring module out of reset
//Datasheet: to trigger a reset, set RESET high for 100 microseconds, then low for normal operation. Here, setting high brings the radio out of reset, ready for commands
    gpio_init(PIN_DIO0);
    gpio_set_dir(PIN_DIO0, GPIO_IN);//DIO0 is used by the RFM69 to signal events (like packet sent/received) via interrupts. Set as input to read these signals.may use laer for interrupts
    printf("SPI initialized: MISO=%d, MOSI=%d, SCK=%d, CS=%d\n",
           PIN_MISO, PIN_MOSI, PIN_SCK, PIN_CS);// Debug info
}

void rfm69_write_reg(uint8_t reg, uint8_t value) {
    uint8_t addr = reg | 0x80U;  // 1000 0000Set bit 7 for write//based on daasetsheet to write to a register, bit 7 of the address byte must be set to 1
    
    gpio_put(PIN_CS, 0);//pulled down to select the RFM69 for communication
    spi_write_blocking(spi0, &addr, 1);
    spi_write_blocking(spi0, &value, 1);
    //Single access mode: As described in the datasheet, page 44; each write takes two bytes: address then value.//datasheet page 44
    gpio_put(PIN_CS, 1);//end of transaction, set CS high to deselect RFM69
    
    sleep_us(10);  // Small delay to ensure write completes and let chip to settle
}

uint8_t rfm69_read_reg(uint8_t reg) {
    uint8_t addr = reg & 0x7F;  // Clear bit 7 for read
    uint8_t value = 0;//local stack variable for reading value
    
    gpio_put(PIN_CS, 0);//select RFM69
    spi_write_blocking(spi0, &addr, 1);//send regster address byte to specify which register to read 
    spi_read_blocking(spi0, 0, &value, 1);// clock out a dummy byte (value 0; not relevant for read) and 
                                        //simultaneously receive the register's value back from the RFM69 (
                                        //SPI is full-duplex: each clock cycle, the master sends a bit and receives a bit).
    gpio_put(PIN_CS, 1);//end of transaction, deselect RFM69
    
    return value;
}

// ========== RFM69 CONTROL FUNCTIONS ==========

void rfm69_set_mode(uint8_t mode) {
    rfm69_write_reg(REG_OPMODE, mode);
    sleep_ms(10);
    
    // ADD VERIFICATION:
    uint8_t actual_mode = rfm69_read_reg(REG_OPMODE);
    printf("Mode set: requested=0x%02X, actual=0x%02X\n", mode, actual_mode);
}

void rfm69_set_frequency(uint32_t freq_hz) {
    // Calculates a 19-bit frequency register value (Frf) for the desired carrier frequency
    // Frf = (Fstep * Freq) where Fstep = 61.03515625 Hz
    uint32_t frf = (freq_hz << 19U) / 32000000UL;//freq*2¹9 /32MHz
    //Each register gets 8 bits of the 19-bit value (most to least significant).
    rfm69_write_reg(REG_FRFMSB, (frf >> 16) & 0xFF);
    rfm69_write_reg(REG_FRFMID, (frf >> 8) & 0xFF);
    rfm69_write_reg(REG_FRFLSB, frf & 0xFF);
}

void rfm69_set_power(int8_t power_dbm) {
    // RFM69HW: -2 to +20 dBm
    // PA1 + PA2 for high power
    uint8_t power_level;
    
    if (power_dbm > 17) {
        // High power mode (PA1 + PA2)
        power_level = 0x60 | ((power_dbm + 14) & 0x1F);
    } else {
        // Standard power mode (PA1)
        power_level = 0x80 | ((power_dbm + 18) & 0x1F);
    }
    
    rfm69_write_reg(REG_PALEVEL, power_level);
}

bool rfm69_init(void) {
    (void)printf("Initializing RFM69HW...\n");
    bool success = false;
    int8_t version = rfm69_read_reg(REG_VERSION);
    if (version == 0x24U) {
    // Hardware reset
    gpio_put(PIN_RST, 0);
    sleep_ms(10);
    gpio_put(PIN_RST, 1);
    sleep_ms(10);
    success = true;}
    return success;
        
    
    
    // Enter standby mode
    rfm69_set_mode(MODE_STDBY);//registers cannot be reliably reconfigured in Sleep or Transmit modes. Standby is the safe state for adjustments
    
    // Configure for FSK modulation
    rfm69_write_reg(REG_DATAMODUL, 0x00);  // Packet mode, FSK, no shaping
    
    // Set bitrate to 4.8 kbps (good balance)
    rfm69_write_reg(REG_BITRATEMSB, 0x1A);//4.8kbps is a common compromise for range and reliability in ISM band radios.
    rfm69_write_reg(REG_BITRATELSB, 0x0B);
    
    // Set frequency deviation to 5 kHz
    rfm69_write_reg(REG_FDEVMSB, 0x00);
    rfm69_write_reg(REG_FDEVLSB, 0x52);
    
    // Set frequency to 868 MHz (EU ISM band)
    rfm69_set_frequency(868000000);
    printf("Frequency set to 868 MHz\n");
    
    // Set TX power to 13 dBm
    rfm69_set_power(13);//: 13 dBm (about 20 mW) is a safe default—enough for short/medium range without excess power drain or legal risk. Adjusted using the PA settings in the radio 
    printf("TX power set to 13 dBm\n");
    
    // Configure packet format
    rfm69_write_reg(REG_PACKETCONFIG1, 0x90U);  // Variable length, no address filter
    rfm69_write_reg(REG_PAYLOADLENGTH, 64);    // Max 64 bytes
    
    // Configure sync word (2 bytes: 0x2D, 0xD4)
    rfm69_write_reg(REG_SYNCCONFIG, 0x88);  // Enable sync, 2 bytes
    rfm69_write_reg(REG_SYNCVALUE1, 0x2D);
    rfm69_write_reg(REG_SYNCVALUE1 + 1, 0xD4);
    
    // Configure FIFO threshold
    rfm69_write_reg(REG_FIFOTHRESH, 0x8F);  // Start TX when FIFO not empty
    //Controls when the radio starts transmitting—here, as soon as data is available in the FIFO.
    
    printf("RFM69HW initialized successfully!\n");
    return true;
}

void rfm69_send_packet(uint8_t *data, uint8_t len){
    // Enter standby mode
    rfm69_set_mode(MODE_STDBY);
    
    // Wait for mode ready
    while (!(rfm69_read_reg(REG_IRQFLAGS1) & 0x80U)) {
        sleep_us(10);
    }
    
    // Write packet to FIFO (length + data)
    gpio_put(PIN_CS, 0);
    uint8_t addr = REG_FIFO | 0x80;
    spi_write_blocking(spi0, &addr, 1);
    spi_write_blocking(spi0, &len, 1);
    spi_write_blocking(spi0, data, len);
    gpio_put(PIN_CS, 1);
    
    // VERIFY FIFO HAS DATA:
    uint8_t irqflags2 = rfm69_read_reg(REG_IRQFLAGS2);
    printf("Before TX: IRQFLAGS2=0x%02X (bit 6 should be 1 if FIFO not empty)\n", irqflags2);
    
    // Enter TX mode - TRY WRITING DIRECTLY TO FORCE IT:
    rfm69_write_reg(REG_OPMODE, 0x80 | MODE_TX);  // Disable sequencer + TX mode
    sleep_ms(10);
    
    // Check what mode we're actually in:
    uint8_t opmode = rfm69_read_reg(REG_OPMODE);
    printf("After TX request: OPMODE=0x%02X\n", opmode);
    
    if ((opmode & 0x1C) != MODE_TX) {
        printf("ERROR: Failed to enter TX mode!\n");
        return;
    }
    
    // Wait for packet sent (with timeout)
    uint32_t timeout = 0;
    while (!(rfm69_read_reg(REG_IRQFLAGS2) & 0x08)) {
        sleep_us(100);
        if (++timeout > 50000) {
            printf("ERROR: TX timeout!\n");
            break;
        }
    }
    
    rfm69_set_mode(MODE_STDBY);
}


// ========== TELEMETRY FUNCTIONS ==========

void telemetry_init(void) {
    stdio_init_all();
    sleep_ms(3000);  // Wait for USB enumeration
    printf("\n=== RFM69 Telemetry Transmitter ===\n");
    
    // Initialize SPI
    spi_rfm69_init();    
    // Initialize ADC
    adc_init();
    adc_set_temp_sensor_enabled(true);
    adc_select_input(4);//channel 4 is internal channel for temperature sensor
    printf("ADC initialized (temperature sensor)\n");
    
    // Initialize UART (optional)
    uart_init(UART_ID, UART_BAUD);
    gpio_set_function(UART_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(UART_RX_PIN, GPIO_FUNC_UART);
    printf("UART initialized: TX=%d, RX=%d @ %d baud\n",
           UART_TX_PIN, UART_RX_PIN, UART_BAUD);
    
    // Initialize RFM69
    if (!rfm69_init()) {
        printf("FATAL: RFM69 initialization failed!\n");
        while (1) {
            sleep_ms(1000);
        }
    }
}

float read_temperature(void) {
    uint16_t raw = adc_read();
    float voltage = raw * 3.3f / 4096.0f;
    float temp_c = 27.0f - (voltage - 0.706f) / 0.001721f;
    return temp_c;
}


void send_telemetry_packet(uint8_t node_id, uint16_t sequence) 
{
    TelemetryPacket pkt;
    
    pkt.header = 0xAAU;
    pkt.node_id = node_id;
    pkt.sequence = sequence;
    
    float temp = read_temperature();
    pkt.tempeture = (int16_t)(temp * 100);
    
    pkt.humidity = 5500;    // Simulated: 55.00%
    pkt.pressure = 1013;    // Simulated: 1013 hPa
    pkt.battery = 85;       // Simulated: 85%
    pkt.rssi = 0;           // Only valid for RX
    
    pkt.footer = 0x55;
    
    // Send via RFM69
    rfm69_send_packet((uint8_t*)&pkt, sizeof(pkt));
    
    // Also send via UART
    uart_write_blocking(UART_ID, (uint8_t*)&pkt, sizeof(pkt));
    
    printf("TX: Seq=%d, Temp=%.2f°C, Hum=%.2f%%, Press=%d hPa, Batt=%d%%, CRC=0x%02X\n",
           sequence, temp, pkt.humidity / 100.0f, pkt.pressure, pkt.battery,pkt.footer);
}
void run_self_tests(void) {
    printf("\n=== Running Self Tests ===\n");
    
    // Test 1: Packet size
    if (sizeof(TelemetryPacket) == 11) {
        printf("✓ Packet structure correct size\n");
    } else {
        printf("✗ Packet size wrong: %d bytes\n", sizeof(TelemetryPacket));
    }
    
    // Test 2: CRC function
    uint8_t test_data[] = {0xAA, 0x01, 0x00, 0x00};
    uint8_t crc = crc8(test_data, 4);
    printf("✓ CRC8 calculated: 0x%02X\n", crc);
    
    // Test 3: Frequency calculation
    uint32_t frf = (868000000UL << 19) / 32000000UL;
    if (frf == 14221312) {
        printf("✓ Frequency calculation correct\n");
    }
    
    // Test 4: Temperature conversion
    float temp = 25.34f;
    int16_t temp_fixed = (int16_t)(temp * 100);
    if (temp_fixed == 2534) {
        printf("✓ Fixed-point conversion correct\n");
    }
    
    printf("=== Self Tests Complete ===\n\n");
}
