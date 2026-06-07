#include "packet_pipeline.h"
#include <time.h>
#include <string.h>
#include <assert.h>

// Enforce standard layout constraints
alignas(64) static network_packet_t ring_buffer[RING_SIZE];

alignas(64) static struct producer_ctrl g_producer;
alignas(64) static struct consumer_ctrl g_consumer;

/* * C18 Static Assert Verification
 * Now that alignas(64) is assigned to the internal pad array definition, 
 * the compiler mathematically rounds the structure to 4 full cache lines (256 bytes).
 */
static_assert(sizeof(struct producer_ctrl) == 256, "CRITICAL: Producer layout geometry broken!");
static_assert(sizeof(struct consumer_ctrl) == 256, "CRITICAL: Consumer layout geometry broken!");

void init_pipeline(void) {
    atomic_init(&g_producer.tail, 0);
    atomic_init(&g_consumer.head, 0);
    memset(ring_buffer, 0, sizeof(ring_buffer));
}

int enqueue_packet(uint32_t id, const uint8_t *data, uint32_t len) {
    uint32_t current_tail = atomic_load_explicit(&g_producer.tail, memory_order_relaxed);
    uint32_t current_head = atomic_load_explicit(&g_consumer.head, memory_order_acquire);

    if ((current_tail - current_head) >= RING_SIZE) {
        return -1; 
    }

    uint32_t index = current_tail & BUFFER_MASK;
    
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    
    ring_buffer[index].timestamp_ns = (uint64_t)ts.tv_sec * 1000000000ULL + ts.tv_nsec;
    ring_buffer[index].packet_id = id;
    ring_buffer[index].payload_len = (len > PACKET_PAYLOAD_SIZE) ? PACKET_PAYLOAD_SIZE : len;
    
    if (data && len > 0) {
        memcpy(ring_buffer[index].payload, data, ring_buffer[index].payload_len);
    }

    atomic_store_explicit(&g_producer.tail, current_tail + 1, memory_order_release);
    return 0;
}

int dequeue_packet(network_packet_t *out_packet) {
    uint32_t current_tail = atomic_load_explicit(&g_producer.tail, memory_order_acquire);
    uint32_t current_head = atomic_load_explicit(&g_consumer.head, memory_order_relaxed);

    if (current_head == current_tail) {
        return -1; 
    }

    uint32_t index = current_head & BUFFER_MASK;
    *out_packet = ring_buffer[index];

    atomic_store_explicit(&g_consumer.head, current_head + 1, memory_order_release);
    return 0;
}