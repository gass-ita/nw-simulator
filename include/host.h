#ifndef HOST_H
#define HOST_H

#include <stdint.h>
#include <stdbool.h>
#include "nic.h"

// The Host (Endpoint) Device
typedef struct Host
{
    int id;
    char name[32]; // A friendly name like "Host_A"
    NIC *nic;      // The hardware plugged into this host
} Host;

// Function prototypes
Host *create_host(int id, const char *name, uint8_t *mac_address);

// The Host constructs a frame and pushes it to its NIC
void host_send_message(Host *host, uint8_t *dest_mac, const char *message);

// The Host checks its NIC for data and applies MAC filtering
void host_receive_frames(Host *host);

// Clean up
void free_host(Host *host);

// Helper to check for Broadcast MAC (FF:FF:FF:FF:FF:FF)
bool is_broadcast_mac(uint8_t *mac);

#endif // HOST_H