/* get_pa.c */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>

/**
 * Resolves a virtual address within this process to its true hardware physical address.
 * Requires sudo privileges because /proc/self/pagemap exposes hardware positions.
 */
uint64_t get_physical_address(uint64_t virtual_addr) {
    long page_size = sysconf(_SC_PAGESIZE);
    uint64_t virtual_page_index = virtual_addr / page_size;
    uint64_t file_offset = virtual_page_index * sizeof(uint64_t);

    int fd = open("/proc/self/pagemap", O_RDONLY);
    if (fd < 0) {
        perror("[-] Cannot open /proc/self/pagemap. Are you running with sudo?");
        return 0;
    }

    // Seek directly to the 8-byte entry corresponding to this virtual page index
    if (lseek(fd, file_offset, SEEK_SET) == (off_t)-1) {
        perror("[-] Failed to seek inside pagemap");
        close(fd);
        return 0;
    }

    uint64_t pagemap_entry = 0;
    if (read(fd, &pagemap_entry, sizeof(pagemap_entry)) != sizeof(pagemap_entry)) {
        perror("[-] Failed to read pagemap entry");
        close(fd);
        return 0;
    }
    close(fd);

    // Bit 63 indicates if the page is currently present in physical RAM
    if (!(pagemap_entry & (1ULL << 63))) {
        fprintf(stderr, "[-] Target page is not present in RAM cells. Was it mlocked?\n");
        return 0;
    }

    // Bits 0-54 represent the Page Frame Number (PFN) assigned by hardware
    uint64_t pfn = pagemap_entry & ((1ULL << 55) - 1);
    uint64_t page_offset = virtual_addr % page_size;
    
    // Physical Address = (PFN * Page Size) + Internal Page Offset
    uint64_t physical_addr = (pfn * page_size) + page_offset;
    return physical_addr;
}

int main() {
    printf("📡 TESTING PHYSICAL ADDRESS POINTER GATEWAY...\n");

    // Let's allocate a test byte to trace its physical address path
    volatile char *test_cell = malloc(1);
    *test_cell = 0xA5; // Touch memory to force kernel page backing

    uint64_t va = (uint64_t)test_cell;
    uint64_t pa = get_physical_address(va);

    printf("[+] Virtual Address Location  : 0x%lx\n", va);
    printf("[+] Motherboard Physical Address: 0x%lx\n", pa);

    free((void*)test_cell);
    return 0;
}