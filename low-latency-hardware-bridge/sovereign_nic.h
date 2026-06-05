/* sovereign_nic.h */
#ifndef SOVEREIGN_NIC_H
#define SOVEREIGN_NIC_H

#include <stdint.h>

// Fast ring sizing using an explicit power-of-two (64 slots)
#define RING_SIZE 64
#define RING_MASK (RING_SIZE - 1)  // ✅ Fast bitwise '&' tracking instead of '%'

/* Intel 82574L Legacy Transmit Descriptor Layout */
struct intel_tx_desc {
    uint64_t buffer_addr;       // Physical Address of packet data buffer
    uint16_t length;            // Packet length
    uint8_t cso;                // Checksum offset
    uint8_t cmd;                // Descriptor command field (EOP, RS)
    uint8_t status;             // Descriptor status field (DD bit)
    uint8_t css;                // Checksum start
    uint16_t special;           // VLAN markings
} __attribute__((packed));

/* Custom 128-byte raw network frame matched to security parameters */
struct raw_packet_frame {
    // Layer 2: Ethernet Header
    uint8_t dest_mac[6];
    uint8_t src_mac[6];
    uint16_t eth_type;

    // Layer 3: IPv4 Header Baseline
    uint8_t ver_ihl;
    uint8_t tos;
    uint16_t total_length;
    uint16_t id;
    uint16_t fragment_offset;
    uint8_t ttl;
    uint8_t protocol;
    uint16_t checksum;
    uint32_t src_ip;
    uint32_t dest_ip;

    // Payload: Core Tracking Core Pulse
    uint64_t monotonic_counter;

    // Strict Padding to hit exactly 128 bytes (Matches 2 standard cache lines)
    uint8_t hardware_pad[86];
} __attribute__((packed));

/* * Global Shared Runway Matrix
 * Fully isolated structure ensuring no atomic battle between threads
 */
struct shared_runway {
    // Isolation padding before packet buffer matrix
    uint8_t pad_pre_packets[124];
    struct raw_packet_frame packets[RING_SIZE];
    uint8_t pad_post_packets[124];

    // Isolation padding before the hardware TX ring matrix
    uint8_t pad_pre_ring[124];
    struct intel_tx_desc tx_ring[RING_SIZE];
    uint8_t pad_post_ring[124];
} __attribute__((aligned(64)));

#endif /* SOVEREIGN_NIC_H */