/* wake_nic.c */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <fcntl.h>

// Intel 82574L Global Register Offsets
#define REG_CTRL     0x00000  // Device Control Register
#define REG_STATUS   0x00008  // Device Status Register
#define REG_CTRL_EXT 0x00018  // Extended Device Control Register
#define REG_LEDCTL   0x00E00  // LED Control Register (4 Bytes)

// Control Register Bit Masks
#define CTRL_ASDE    (1U << 5)   // Auto-Speed Detection Enable
#define CTRL_SLU     (1U << 6)   // Set Link Up
#define CTRL_RST     (1U << 26)  // Device Reset

// LED Control Bit Formatting for Rule++ Fallback
// Forces LED0, LED1, LED2, and LED3 into manual "Forced On" electrical profiles
#define LEDCTL_FORCED_ON  0x0E0E0E0E 

int main(int argc, char *argv[]) {
    printf("📡 WAKING SILICON: INTEL 82574L BARE-METAL INITIALIZATION...\n");

    if (argc < 2) {
        printf("📋 Usage: sudo %s <NIC_MMIO_PHYSICAL_ADDRESS_HEX>\n", argv[0]);
        printf("Example (Your ASROCK Card): sudo %s 0xf31c0000\n", argv[0]);
        return 1;
    }

    uint64_t mmio_phys = strtoull(argv[1], NULL, 16);
    const uint32_t mmio_size = 128 * 1024; // 128KB layout space

    int mem_fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (mem_fd < 0) {
        perror("[-] Cannot open /dev/mem. Ensure you use sudo");
        return 1;
    }

    volatile uint32_t *nic_mmio = (volatile uint32_t *)mmap(NULL, mmio_size, 
                                   PROT_READ | PROT_WRITE, MAP_SHARED, mem_fd, mmio_phys);
    if (nic_mmio == MAP_FAILED) {
        perror("[-] Physical MMIO mapping failed");
        close(mem_fd);
        return 1;
    }

    printf("[+] Connected onto physical MMIO registers at base: 0x%lx\n", mmio_phys);

    // 1. Reset Core
    printf("[+] Sending Global Reset Signal to Silicon Core...\n");
    nic_mmio[REG_CTRL / 4] |= CTRL_RST;
    usleep(20000); 

    // 2. Configure Link Properties
    printf("[+] Enforcing Link-Up commands...\n");
    uint32_t ctrl = nic_mmio[REG_CTRL / 4];
    ctrl |= CTRL_SLU;   
    ctrl |= CTRL_ASDE;  
    nic_mmio[REG_CTRL / 4] = ctrl;
    nic_mmio[REG_CTRL_EXT / 4] &= ~(1U << 27); 

    // 3. Poll Link with Timed Boundary Window
    printf("[+] Waiting for hardware to complete link negotiation...\n");
    int retry = 15; // ~1.5 Seconds window
    uint32_t status = 0;
    int link_success = 0;
    
    while (retry-- > 0) {
        status = nic_mmio[REG_STATUS / 4];
        if (status & (1U << 1)) { // Bit 1 is Link Up (LU)
            link_success = 1;
            break;
        }
        printf(" .");
        fflush(stdout);
        usleep(100000); 
    }

    // 4. Rule++ Fallback: If Link Fails, Force LED Power On via Registry Override
    if (!link_success) {
        fprintf(stderr, "\n⚠️  LINK NEGOTIATION FAILED OR TIME OUT.\n");
        fprintf(stderr, "🔥 RULE++ TRIGGERED: Bypassing standard logic to force raw LED power...\n");
        
        // Write directly to the LED allocation matrix to ignite the physical copper ports
        nic_mmio[REG_LEDCTL / 4] = LEDCTL_FORCED_ON;
        __sync_synchronize();
        
        printf("[+] LED Control Registry overridden at Offset 0x00E00 with state: 0x%08X\n", LEDCTL_FORCED_ON);
        printf("💎 Physical RJ45 LED hardware should now be solid ON for visual verification.\n");
    } else {
        printf("\n⚡ LINK READY! Physical connection successfully established.\n");
        uint32_t speed = (status >> 5) & 0x3;
        printf("[+] Negotiated Speed Field: ");
        if (speed == 2)      printf("1000 Mbps (Gigabit Link)\n");
        else if (speed == 1) printf("100 Mbps\n");
        else                 printf("10 Mbps\n");
    }

    munmap((void*)nic_mmio, mmio_size);
    close(mem_fd);
    return 0;
}