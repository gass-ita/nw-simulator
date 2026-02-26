#ifndef NIC_H
#define NIC_H

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include "queue.h"

// Forward declaration for the hardware connected to the NIC
typedef struct Device Device;

// Data Link Layer: The Ethernet Frame
typedef struct Frame
{
    uint8_t dest_mac[6]; // Destination MAC address
    uint8_t src_mac[6];  // Source MAC address
    uint16_t ethertype;  // Protocol type (e.g., 0x0800 for IPv4)
    void *payload;       // Pointer to the actual data (e.g., IP packet)
    size_t payload_size; // Size of the payload in bytes

    int refcount; // NEW: Tracks how many queues/devices own this frame
} Frame;

// The Network Interface Card (Now includes Physical Link properties)
typedef struct NIC
{
    int id;                 // Port number (e.g., 0 for eth0)
    uint8_t mac_address[6]; // Physical address
    Device *parent_device;  // The device this NIC belongs to

    // --- LINK FUNCTIONALITY ---
    struct NIC *peer_nic;  // The NIC plugged into the other end of this cable
    double bandwidth_bps;  // e.g., 1000000000.0 for 1 Gbps
    double prop_delay_ms;  // Time it takes a bit to travel the distance
    double bit_error_rate; // Probability of a bit flipping
    // --------------------------

    Queue *tx_queue;      // Buffer for outgoing frames
    Queue *rx_queue;      // Buffer for incoming frames
    bool is_transmitting; // True if currently writing bits to the wire
} NIC;

// Function prototypes
// Notice we added link properties to the creation function
NIC *create_nic(int id, uint8_t *mac_address, int queue_capacity, double bw, double delay);
void connect_nics(NIC *nic_a, NIC *nic_b); // Helper to plug them together
void free_nic(NIC *nic);

int send_frame(NIC *nic, Frame *frame);
Frame *receive_frame(NIC *nic);

// New Memory Management Prototypes
void retain_frame(Frame *f);
void release_frame(Frame *f);

#endif // NIC_H