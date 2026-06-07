#ifndef PACKET_PIPELINE_H
#define PACKET_PIPELINE_H

#include <stdint.h>
#include <stddef.h>
#include <stdalign.h>
#include <stdatomic.h>

#define RING_SIZE_POWER 16
#define RING_SIZE (1 << RING_SIZE_POWER)
#define BUFFER_MASK (RING_SIZE - 1)
#define PACKET_PAYLOAD_SIZE 64

struct network_packet {
    uint64_t timestamp_ns;
    uint32_t packet_id;
    uint32_t payload_len;
    uint8_t  payload[PACKET_PAYLOAD_SIZE];
};
typedef struct network_packet network_packet_t;

/* * Natska_Rule++ Alignment Layout Geometry
 * Pure ISO C18 alignment specification: placing alignas(64) on the struct structure 
 * members forces the compiler to pad the entire structure definition up to 256 bytes.
 */
struct producer_ctrl {
    alignas(64) uint8_t pad1[124];
    atomic_uint tail;
    uint8_t pad2[124];
};

struct consumer_ctrl {
    alignas(64) uint8_t pad1[124];
    atomic_uint head;
    uint8_t pad2[124];
};

void init_pipeline(void);
int  enqueue_packet(uint32_t id, const uint8_t *data, uint32_t len);
int  dequeue_packet(network_packet_t *out_packet);

#endif // PACKET_PIPELINE_H