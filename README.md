---

# Raspberry Pi Pico RFM69 Telemetry Transmitter

This project demonstrates how to use a Raspberry Pi Pico to create a simple telemetry transmitter with an RFM69HW radio module. The device reads the Pico's internal temperature sensor, packages the data into a custom struct, and transmits it wirelessly at 868 MHz using FSK modulation.

The primary goal of this repository is to provide a clear and well-commented example of interfacing with an RFM69 module for custom packet radio communication.

## Project Overview

The system performs the following actions in a loop:

1.  **Initializes Peripherals**: Sets up the necessary hardware on the Pico, including SPI for the radio, ADC for the temperature sensor, and USB/UART for debugging output.
2.  **Configures RFM69 Module**: Initializes the radio module, setting its frequency, modulation scheme (FSK), transmission power, and packet format.
3.  **Reads Sensor Data**: Reads the Pico's internal temperature sensor via the onboard ADC.
4.  **Constructs Packet**: Creates a `TelemetryPacket` and fills it with the temperature data along with some simulated values (humidity, pressure, etc.).
5.  **Transmits Data**: Sends the packet wirelessly using the RFM69 module and simultaneously prints the packet data to the serial console for debugging.

## Features

*   **Driver for RFM69**: A straightforward driver for the RFM69 module, handling register reads/writes, mode setting, and packet transmission.
*   **FSK Modulation**: Configured for basic Frequency-Shift Keying (FSK) modulation, suitable for many simple radio projects.
*   **Custom Packet Structure**: Uses a defined C struct (`TelemetryPacket`) for organized data transmission.
*   **On-Chip Sensor Integration**: Reads the Raspberry Pi Pico's internal temperature sensor.
*   **Dual Debug Output**: Sends telemetry data over both the RFM69 radio and the serial (UART/USB) connection.
*   **CMake Build System**: Uses the standard Raspberry Pi Pico build system for easy compilation.

## Hardware Requirements

*   Raspberry Pi Pico
*   RFM69HW Radio Transceiver Module (868 MHz version used here)
*   Connecting wires (jumper wires)
*   A computer for programming and monitoring the serial output.

### Wiring Diagram

The RFM69 module must be connected to the Pico's SPI0 pins. The following connections are defined in `rfm69_telemetry.h`:

| Raspberry Pi Pico | RFM69 Pin | Description          |
| ----------------- | --------- | -------------------- |
| GP16 (PIN 21)     | MISO      | Master In, Slave Out |
| GP19 (PIN 25)     | MOSI      | Master Out, Slave In |
| GP18 (PIN 24)     | SCK       | SPI Clock            |
| GP17 (PIN 22)     | CS / NSS  | Chip Select          |
| GP9 (PIN 12)      | RST       | Reset                |
| GP20 (PIN 26)     | DIO0      | Interrupt Pin        |
| 3V3 (PIN 36)      | 3.3V      | Power                |
| GND (Any)         | GND       | Ground               |

**Note**: Ensure your RFM69 module is powered by the 3.3V pin, as it is not 5V tolerant.

## Software and Toolchain

To build this project, you need to have the Raspberry Pi Pico C/C++ SDK set up on your machine. This includes:

*   CMake
*   ARM GCC Cross-Compiler
*   Pico SDK

Please follow the official [Getting Started with Raspberry Pi Pico](https://projects.raspberrypi.org/en/projects/getting-started-with-raspberry-pi-pico) guide for detailed setup instructions.

## How to Build and Flash

1.  **Clone the Repository**:
    ```bash
    git clone <your-repo-url>
    cd <your-repo-name>
    ```

2.  **Set Pico SDK Path**: Make sure the `PICO_SDK_PATH` environment variable is correctly set.
    ```bash
    export PICO_SDK_PATH=/path/to/pico-sdk
    ```

3.  **Create Build Directory**:
    ```bash
    mkdir build
    cd build
    ```

4.  **Run CMake and Make**:
    ```bash
    cmake ..
    make
    ```

5.  **Flash the Firmware**:
    *   Hold the `BOOTSEL` button on your Pico and connect it to your computer via USB.
    *   It will mount as a USB mass storage device.
    *   Drag and drop the `lora_telemetry.uf2` file from the `build` directory onto the Pico drive.
    *   The Pico will automatically reboot and start running the program.

## Code Structure and Flow

The logic is split between two main files for clarity:

*   `main.c`: Contains the main application entry point and the primary transmission loop.
*   `rfm69_telemetry.c`: Acts as a driver library for the RFM69, containing all functions related to SPI communication, radio configuration, and packet handling.
*   `rfm69_telemetry.h`: The header file defining constants, pinouts, register maps, and function prototypes.

### Initialization (`telemetry_init`)

When the program starts, the `telemetry_init()` function orchestrates the setup sequence:

1.  `stdio_init_all()`: Initializes the standard I/O, which is configured via CMake to use USB for `printf` debugging.
2.  `spi_rfm69_init()`: Configures the SPI0 peripheral and the associated GPIO pins (MISO, MOSI, SCK, CS).
3.  `adc_init()`: Initializes the ADC and enables the internal temperature sensor, which is connected to ADC channel 4.
4.  `uart_init()`: (Optional) Configures the UART for secondary data output.
5.  `rfm69_init()`: This is the most critical initialization step. It communicates with the RFM69 module to:
    *   Perform a hardware reset.
    *   Verify communication by reading the chip's version register (should be `0x24`).
    *   Set the operating mode to Standby, which is required for configuration.
    *   Configure the radio's core parameters:
        *   **Modulation**: FSK
        *   **Bitrate**: ~4.8 kbps
        *   **Frequency**: 868 MHz
        *   **TX Power**: 13 dBm
        *   **Packet Format**: Variable length with a sync word (`0x2DD4`) for packet detection.

### Main Loop

The `while(true)` loop in `main.c` is the heart of the application:

1.  `send_telemetry_packet()` is called.
2.  Inside this function, a `TelemetryPacket` struct is created on the stack.
3.  `read_temperature()` is called to get a reading from the ADC, which is converted to degrees Celsius and stored in the packet.
4.  Other fields in the packet (humidity, pressure) are filled with simulated data.
5.  The completed packet is passed to `rfm69_send_packet()` for wireless transmission.
6.  The program then sleeps for 100 milliseconds before repeating the process.

### Packet Transmission (`rfm69_send_packet`)

This function handles the low-level logic of sending data:

1.  **Enter Standby**: Ensures the radio is in a known state before starting.
2.  **Write to FIFO**: The function writes the data packet to the RFM69's internal 66-byte FIFO buffer via SPI. The first byte written is the payload length, followed by the payload itself.
3.  **Enter TX Mode**: The operating mode register is changed to put the radio into Transmit mode. This triggers the hardware to start sending the data from the FIFO.
4.  **Wait for Send**: The code polls the `IRQFLAGS2` register, waiting for the `PacketSent` flag to be set. This confirms the transmission is complete.
5.  **Return to Standby**: After transmission, the radio is put back into Standby mode to conserve power and await the next packet.

### Data Packet Format

The data is transmitted in a structured format defined by `TelemetryPacket`.

| Field       | Type      | Size (Bytes) | Description                                       |
| ----------- | --------- | ------------ | ------------------------------------------------- |
| `header`    | `uint8_t` | 1            | Start of packet marker (`0xAA`)                   |
| `node_id`   | `uint8_t` | 1            | Identifier for the transmitting node.             |
| `sequence`  | `uint16_t`| 2            | A counter that increments with each packet.       |
| `tempeture` | `int16_t` | 2            | Temperature in fixed-point (degrees Celsius * 100). |
| `humidity`  | `uint16_t`| 2            | Simulated humidity (value * 100).                 |
| `pressure`  | `uint16_t`| 2            | Simulated pressure in hPa.                        |
| `rssi`      | `uint8_t` | 1            | Received Signal Strength (for receiver use).      |
| `battery`   | `uint16_t`| 2            | Simulated battery level.                          |
| `footer`    | `uint8_t` | 1            | End of packet marker (`0x55`).                    |
| **Total**   |           | **14 Bytes** |                                                   |

*Note: The original `TelemetryPacket` in the header had `battery` as a `uint16_t` but the `send_telemetry_packet` function treats it as a `uint8_t`. The table above reflects the struct definition.*
