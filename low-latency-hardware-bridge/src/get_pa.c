/* get_pa.c */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>

int main(int argc, char *argv[]) {
    if (argc < 3) {
        printf("📋 Usage: sudo %s <PID> <VIRTUAL_ADDRESS_HEX>\n", argv[0]);
        printf("Example:  sudo %s 3542 0x7f9a2b400000\n", argv[argv[0] ? 0 : 0]);
        return 1;
    }

    // 1. Parse input arguments
    pid_t target_pid = (pid_t)atoi(argv[1]);
    uint64_t virtual_addr = strtoull(argv[2], NULL, 16);

    // 2. Construct the target process path string
    char pagemap_path[64];
    snprintf(pagemap_path, sizeof(pagemap_path), "/proc/%d/pagemap", target_pid);

    // 3. Open the target pagemap interface
    int fd = open(pagemap_path, O_RDONLY);
    if (fd < 0) {
        perror("[-] Cannot open target pagemap. Ensure target PID exists and you have sudo rights");
        return 1;
    }

    // 4. Calculate offsets based on standard system architecture page rules
    long page_size = sysconf(_SC_PAGESIZE);
    uint64_t virtual_page_index = virtual_addr / page_size;
    uint64_t file_offset = virtual_page_index * sizeof(uint64_t);

    if (lseek(fd, file_offset, SEEK_SET) == (off_t)-1) {
        perror("[-] Failed to seek inside target memory map");
        close(fd);
        return 1;
    }

    uint64_t pagemap_entry = 0;
    if (read(fd, &pagemap_entry, sizeof(pagemap_entry)) != sizeof(pagemap_entry)) {
        perror("[-] Failed to read address entry row");
        close(fd);
        return 1;
    }
    close(fd);

    // Bit 63 validation: Verify if the address has been anchored down into physical cells
    if (!(pagemap_entry & (1ULL << 63))) {
        fprintf(stderr, "[-] Target address is not present in physical RAM cells.\n");
        fprintf(stderr, "    Ensure park_warehouse is actively running and memory is mlocked.\n");
        return 1;
    }

    // Bits 0-54 extract the exact Page Frame Number (PFN) assigned by the memory controller
    uint64_t pfn = pagemap_entry & ((1ULL << 55) - 1);
    uint64_t page_offset = virtual_addr % page_size;
    
    // Compute the ultimate physical hardware address wire line
    uint64_t physical_addr = (pfn * page_size) + page_offset;

    printf("\n🎯 CONTROL ROOM ADDRESS RESOLUTION SUCCESSFUL:\n");
    printf(" ├─ Target PID           : %d\n", target_pid);
    printf(" ├─ Virtual Landing Zone : 0x%lx\n", virtual_addr);
    printf(" └─ True Hardware Physical Address: 0x%lx\n\n", physical_addr);

    return 0;
}