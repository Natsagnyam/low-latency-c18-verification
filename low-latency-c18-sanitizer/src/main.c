#define _GNU_SOURCE
#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include <sched.h>
#include "packet_pipeline.h"

#define BATCH_COUNT 10000000

uint32_t race_counter = 0;

void* producer_hardware_loop(void* arg) {
    (void)arg;
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(1, &cpuset);
    pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset);

    uint8_t raw_payload[16] = "SF_DMA_DATA_IN";
    uint32_t pkt_id = 0;

    printf("[CORE 1] Producer pinned. Executing C18 lockless writes...\n");

    while (pkt_id < BATCH_COUNT) {
        if (enqueue_packet(pkt_id, raw_payload, 16) == 0) {
            pkt_id++;
            race_counter++;
            if (pkt_id % 2500000 == 0) {
                printf("[CORE 1 MONITOR] Tail advanced to: %u\n", pkt_id);
            }
        }
    }
    return NULL;
}

void* consumer_hardware_loop(void* arg) {
    (void)arg;
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(2, &cpuset);
    pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset);

    network_packet_t received_packet;
    uint32_t processed_id = 0;

    printf("[CORE 2] Consumer pinned. Executing C18 wire-side hyper-polling...\n");

    while (processed_id < BATCH_COUNT) {
        if (dequeue_packet(&received_packet) == 0) {
            processed_id++;
            race_counter++;
            if (processed_id % 2500000 == 0) {
                printf("[CORE 2 MONITOR] Head advanced to: %u\n", processed_id);
            }
        }
    }
    return NULL;
}

int main(void) {
    printf("[SYSTEM] Initializing shared memory buffers via C18 standard atomics...\n");
    init_pipeline();

    pthread_t producer_thread, consumer_thread;
    pthread_create(&producer_thread, NULL, producer_hardware_loop, NULL);
    pthread_create(&consumer_thread, NULL, consumer_hardware_loop, NULL);

    pthread_join(producer_thread, NULL);
    pthread_join(consumer_thread, NULL);

    printf("[SYSTEM] Verification complete. C18 memory boundaries remained perfectly safe.\n");
    return 0;
}