#include "../include/pci_discovery.h"
#include <sys/io.h>

uint32_t get_bar0(uint8_t bus, uint8_t slot, uint8_t func) {
    // 0x80000000 is the enable bit for PCI config access
    uint32_t config_addr = 0x80000000 | (bus << 16) | (slot << 11) | (func << 8) | 0x10;
    outl(config_addr, 0xCF8);
    // Return BAR0 with status bits masked out
    return inl(0xCFC) & ~0xF;
}