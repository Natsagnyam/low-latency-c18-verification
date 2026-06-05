# C18 Zero-Jitter Lockless Packet Pipeline

This repository contains a high-performance, userspace packet processing pipeline written in standard ISO C18. It implements a thread-safe, lockless single-producer single-consumer (SPSC) ring buffer engineered specifically for zero-jitter execution on multi-core systems (such as high-frequency trading engines and DPDK-based network bypass systems).

The pipeline uses strict compile-time geometry alignment alongside explicit memory fences to eliminate the dual hazards of low-latency concurrency: **Atomic Bus Locking (Atomic Battle)** and **False Sharing**.

---

## Architectural Mechanics & Design Rules

To maintain sub-nanosecond processing timelines, the architecture enforces three mandatory engineering rules:

### 1. No Atomic Battle (Cache-Line Isolation)
When multiple CPU cores thwack the same cache line to update synchronization variables, the hardware bus locks up, destroying low-latency performance. This implementation prevents memory contention by placing the `producer_ctrl` and `consumer_ctrl` tracking structures on completely distinct cache lines via aggressive 124-byte padding buffers.



```c
struct producer_ctrl {
    uint8_t pad[124]; // Isolation: ensures the struct spans 2 full cache lines
    volatile uint32_t tail;
    uint8_t pad[124]; // Isolation: ensures the struct spans 2 full cache lines
} __attribute__((aligned(64)));

struct consumer_ctrl {
    uint8_t pad[124]; // Isolation: ensures the struct spans 2 full cache lines    
    volatile uint32_t head;
    uint8_t pad[124]; // Isolation
} __attribute__((aligned(64)));