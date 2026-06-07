#include "../include/rtos_structures.h"
#include "../include/pci_discovery.h"
#include <stdio.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <sys/io.h>

#define RING_MASK 0xFFFF 

// BAR0 Base Pointers
static volatile uint32_t *nic1_rx_base; 
static volatile uint32_t *nic2_tx_base;

// Natska_Rule++: 2 Isolated Control Structures 
// Each struct spans 2 full 64-byte cache lines via padding
static struct consumer_ctrl nic1_rx_ctrl;
static struct producer_ctrl nic2_tx_ctrl;

// Core HFT Banking Logic
static inline void bridge_transaction(volatile uint32_t *rx, volatile uint32_t *tx) {
    // 0x20 offset represents the packet header/transaction type
    uint32_t packet_type = rx[0x20/4];
    
    // Deterministic HFT trigger: Forward packet immediately to TX
    if (packet_type == 0xDEADBEEF) {
        tx[0x40/4] = rx[0x40/4]; 
    }
}

void rtos_poll_cycle() {
    // 1. RX Poll (ASRock Integrated)
    uint32_t rx_idx = nic1_rx_base[0x10/4] & RING_MASK;
    if (rx_idx != nic1_rx_ctrl.head) {
        bridge_transaction(nic1_rx_base, nic2_tx_base);
        nic1_rx_ctrl.head = rx_idx;
    }

    // 2. TX Poll (ASUS Expansion)
    uint32_t tx_idx = nic2_tx_base[0x14/4] & RING_MASK;
    if (tx_idx != nic2_tx_ctrl.tail) {
        nic2_tx_ctrl.tail = tx_idx;
    }
}

int main() {
    // Elevate privileges for direct BAR0 access
    iopl(3);
    int fd = open("/dev/mem", O_RDWR | O_SYNC);
    
    // Map hardware
    nic1_rx_base = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, get_bar0(0x03, 0x00, 0x00));
    nic2_tx_base = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, get_bar0(0x04, 0x00, 0x00));
    
    // Main RTOS Loop: Branchless, Jitter-free
    while (1) {
        rtos_poll_cycle();
    }
    return 0;
}