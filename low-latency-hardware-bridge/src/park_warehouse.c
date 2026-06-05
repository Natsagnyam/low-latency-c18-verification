/* parkhouse.c */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include "sovereign_nic.h"

// Define the absolute landing path on the mounted Hugepage filesystem
#define HUGEPAGE_FILE "/mnt/huge/natska_shm"

int main() {
    printf("🏢 WAREHOUSE STORAGE ENGINE: INITIALIZING HUGEPAGE ANCHOR...\n");

    // 1. Unlink any stale residual layout files
    unlink(HUGEPAGE_FILE);

    // 2. Open a direct file channel inside the Hugepage directory
    int fd = open(HUGEPAGE_FILE, O_CREAT | O_RDWR, 0777);
    if (fd < 0) {
        perror("[-] Warehouse failed to carve file path inside /mnt/huge. Ensure it is mounted!");
        return 1;
    }

    // 3. Map the complete shared runway memory space explicitly out of the 2MB hugepage block
    // Using MAP_SHARED forces changes to be immediately visible to Tx_Router_ASROCK
    struct shared_runway *runway = (struct shared_runway *)mmap(
        NULL, 
        sizeof(struct shared_runway), 
        PROT_READ | PROT_WRITE, 
        MAP_SHARED, 
        fd, 
        0
    );

    if (runway == MAP_FAILED) {
        perror("[-] Critical Error: Hugepage mmap allocation failed");
        close(fd);
        return 1;
    }

    // 4. Force a zero baseline across the entire physical matrix block
    memset(runway, 0, sizeof(struct shared_runway));

    // 5. Lock the pages permanently into physical RAM cells
    // This prevents the OS from ever swapping or shifting your descriptor runway coordinates
    if (mlock(runway, sizeof(struct shared_runway)) < 0) {
        perror("[!] Warning: mlock failed. Run as sudo to guarantee hardware pinning");
    } else {
        printf("[+] SUCCESS: Memory Runway locked securely into physical RAM cells.\n");
    }

    printf("[+] Warehouse Runway is locked open at Virtual Zone: %p\n", (void*)runway);
    printf("💎 HOUSING STATION STABLE. Pinned to background. Press [CTRL+C] to disarm storage.\n");

    // Keep the process alive indefinitely to serve as the physical memory anchor
    while (1) {
        sleep(3600);
    }

    // Cleanup sequence (unreachable unless interrupted)
    munmap(runway, sizeof(struct shared_runway));
    close(fd);
    return 0;
}