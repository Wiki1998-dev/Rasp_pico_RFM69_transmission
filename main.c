#include "rfm69_telemetry.h"

int main() {
    // Initialize all systems
    telemetry_init();
    void run_self_tests(void) ;
    // Node configuration
    const uint8_t NODE_ID = 1;  // Pico transmitter = Node 1
    uint16_t packet_sequence = 0;
    
    printf("\nStarting RFM69 telemetry transmission...\n");
    printf("Node ID: %d\n", NODE_ID);
    printf("Transmit interval: 0.5 seconds\n");
    printf("Modulation: FSK (RFM69HW)\n\n");
    
    // Main loop: send telemetry every 5 seconds
    while (true) {
        send_telemetry_packet(NODE_ID, packet_sequence);
        packet_sequence++;
        printf("Sent packet #%d\n", packet_sequence);
        sleep_ms(100);
    }
    
    return 0;
}
