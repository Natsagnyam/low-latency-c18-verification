/* Tx_Router_ASROCK.c - Transmit Engine Activation Patch */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <arpa/inet.h>
#include <stddef.h>
#include "sovereign_nic.h" // Structures with 124-byte isolation padding

// Intel 82574L Target MMIO Register Offsets
#define TCTL_REG     0x00400  // Transmit Control Register
#define TDBAL_REG    0x04000  // Transmit Descriptor Base Address Low
#define TDBAH_REG    0x04004  // Transmit Descriptor Base Address High
#define TDLEN_REG    0x04008  // Transmit Descriptor Length
#define TDH_REG      0x04010  // Transmit Descriptor Head
#define TDT_REG      0x04018  // Transmit Descriptor Tail
#define TXDCTL_REG   0x03828  // Transmit Descriptor Control Queue

int main(int argc, char *argv[]) {
    printf("🚀 INITIALIZING DRIVERLESS INTEL 82574L INTER-MACHINE PIPELINE...\n");

    if (argc < 2) {
        printf("Usage: sudo %s <NIC_MMIO_PHYSICAL_ADDRESS_HEX>\n", argv[0]);
        printf("Example: sudo %s 0xf38c0000\n", argv[0]);
        return 1;
    }

    uint64_t nic_mmio_phys = strtoull(argv[1], NULL, 16);

    // 1. Establish direct hardware MMIO memory map lane
    int mem_fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (mem_fd < 0) {
        perror("[-] Failed to open memory access lane. Require sudo privilege");
        return 1;
    }

    volatile uint32_t *nic_mmio = (volatile uint32_t *)mmap(NULL, 128 * 1024, 
                                   PROT_READ | PROT_WRITE, MAP_SHARED, mem_fd, nic_mmio_phys);
    if (nic_mmio == MAP_FAILED) { 
        perror("[-] MMIO map failed"); 
        close(mem_fd); 
        return 1; 
    }

    // 2. ✅ DIRECT ATTACH TO THE 2MB HUGEPAGE BLOCK
    int shm_fd = open("/mnt/huge/natska_shm", O_RDWR);
    if (shm_fd < 0) { 
        perror("[-] Hugepage Open failed. Ensure your park_warehouse process is active under /mnt/huge!"); 
        munmap((void*)nic_mmio, 128 * 1024);
        close(mem_fd);
        return 1; 
    }
    
    struct shared_runway *runway = (struct shared_runway *)mmap(NULL, sizeof(struct shared_runway),
                                    PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (runway == MAP_FAILED) {
        perror("[-] Mapping hugepage shared runway structure failed");
        close(shm_fd);
        munmap((void*)nic_mmio, 128 * 1024);
        close(mem_fd);
        return 1;
    }

    // --- HARD CODED PHYSICAL LANDING ZONE ---
    // Memory coordination anchored stably at background PID 5116
    uint64_t runway_phys_base = 0x13fe00000; 
    printf("[+] Control Room Segment Virtual Target: %p\n", (void*)runway);
    printf("[+] SUCCESS: Forced Physical Coordinate Base: 0x%lx\n", runway_phys_base);

    // 3. Populate and frame network properties into the contiguous physical block
    printf("[+] Framing Layer-2 and Layer-3 custom security values...\n");
    for(int i = 0; i < RING_SIZE; i++) {
        memcpy(runway->packets[i].dest_mac, "\x00\x11\x22\x33\x44\x55", 6);
        memcpy(runway->packets[i].src_mac,  "\x66\x77\x88\x99\xAA\xBB", 6);
        runway->packets[i].eth_type = htons(0x0800); // IPv4 Protocol Designation

        runway->packets[i].ver_ihl = 0x45;
        runway->packets[i].total_length = htons(sizeof(struct raw_packet_frame));
        runway->packets[i].ttl = 64;
        runway->packets[i].protocol = 0xFD; // Dedicated experimental channel protocol
        runway->packets[i].src_ip = inet_addr("192.168.1.250");  
        runway->packets[i].dest_ip = inet_addr("192.168.1.100"); 
        
        // Compute precise offsets within the contiguous 2MB hugepage block
        uint64_t packet_offset = (uint64_t)&(runway->packets[i]) - (uint64_t)runway;
        uint64_t packet_phys = runway_phys_base + packet_offset;
        
        runway->tx_ring[i].buffer_addr = packet_phys;
        runway->tx_ring[i].length = sizeof(struct raw_packet_frame);
        runway->tx_ring[i].cmd = (1 << 3) | (1 << 0); // Report Status (RS) | End of Packet (EOP)
    }

    // 4. Register base configurations mapped directly to the hardware address
    printf("[+] Programming Hardware base registries directly...\n");
    
    uint64_t ring_offset = (uint64_t)&(runway->tx_ring) - (uint64_t)runway;
    uint64_t ring_phys_base = runway_phys_base + ring_offset;
    
    nic_mmio[TDBAL_REG / 4] = (uint32_t)(ring_phys_base & 0xFFFFFFFF);
    nic_mmio[TDBAH_REG / 4] = (uint32_t)(ring_phys_base >> 32);
    nic_mmio[TDLEN_REG / 4] = RING_SIZE * sizeof(struct intel_tx_desc);
    
    nic_mmio[TDH_REG / 4] = 0;
    nic_mmio[TDT_REG / 4] = 0;
    
    // Arm DMA hardware queues (Enable TX queue execution tracking)
    nic_mmio[TXDCTL_REG / 4] |= (1 << 25);

    // --- IGNITE THE TRANSMIT ENGINE CONTROL (TCTL) ---
    // Bit 1: TXEN (Transmit Enable)
    // Bit 3: PSP (Pad Short Packets)
    // Bit 12..21: COLD (Collision Distance for Gigabit Full Duplex, standard 0x40)
    printf("[+] Igniting Global Transmit Control Engine (TCTL)...\n");
    nic_mmio[TCTL_REG / 4] = (1 << 1) | (1 << 3) | (0x40 << 12);

    // Execute hardware synchronization barrier
    __sync_synchronize();

    uint64_t pulse_counter = 1;
    printf("💎 DRIVERLESS INTER-MACHINE CORE ACTIVE. FLYING THE DMA AIRPLANE...\n");

    while(1) {
        uint32_t hardware_head = nic_mmio[TDH_REG / 4];
        uint32_t current_tail  = nic_mmio[TDT_REG / 4];
        
        // ✅ GLOBAL RULE++ COMPLIANCE: Direct bitwise logic for fast ring wrapping
        uint32_t next_tail = (current_tail + 1) & RING_MASK;

        // Check for space limitations inside the ring
        if (next_tail == hardware_head) {
            __builtin_ia32_pause();
            continue;
        }

        // Store transmission parameters inside the current buffer index
        runway->packets[current_tail].monotonic_counter = pulse_counter;
        
        // Secure execution boundary synchronization
        __sync_synchronize();

        printf("⚡ [NIC TX] Frame Pushed to Hole [%2d] | Counter: %lu -> Sending over Router Line\n", 
               current_tail, pulse_counter);

        // Notify physical card controller by stepping the tail boundary
        nic_mmio[TDT_REG / 4] = next_tail;

        pulse_counter++;
        usleep(500000); // 500ms stable loop cycle timing pacing
    }

    munmap(runway, sizeof(struct shared_runway));
    close(shm_fd);
    munmap((void*)nic_mmio, 128 * 1024);
    close(mem_fd);
    return 0;
}