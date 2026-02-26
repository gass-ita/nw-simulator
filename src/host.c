#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "host.h"

// Helper to check if two MAC addresses match
static bool mac_equals(uint8_t *mac1, uint8_t *mac2)
{
    return memcmp(mac1, mac2, 6) == 0;
}

// Helper to check if it's a broadcast MAC (FF:FF:FF:FF:FF:FF)
bool is_broadcast_mac(uint8_t *mac)
{
    uint8_t broadcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    return mac_equals(mac, broadcast);
}

void host_send_message(Host *host, uint8_t *dest_mac, const char *message)
{
    if (host == NULL || dest_mac == NULL || message == NULL)
        return;

    Frame *frame = (Frame *)malloc(sizeof(Frame));
    memcpy(frame->dest_mac, dest_mac, 6);
    memcpy(frame->src_mac, host->nic->mac_address, 6);
    frame->ethertype = 0x0800;

    // --- NEW: Initialize the reference count! ---
    frame->refcount = 1;

    size_t payload_size = strlen(message) + 1;
    frame->payload = malloc(payload_size);
    memcpy(frame->payload, message, payload_size);
    frame->payload_size = payload_size;

    printf("[Host %s] Sending message: '%s'\n", host->name, message);
    send_frame(host->nic, frame);
}

void host_receive_frames(Host *host)
{
    if (host == NULL)
        return;

    while (host->nic->rx_queue->current_size > 0)
    {
        Frame *f = dequeue(host->nic->rx_queue);
        if (f == NULL)
            break;

        bool is_for_me = mac_equals(f->dest_mac, host->nic->mac_address);
        bool is_broadcast = is_broadcast_mac(f->dest_mac);

        if (is_for_me || is_broadcast)
        {
            printf("[Host %s] ACCEPTED frame. Payload: '%s'\n", host->name, (char *)f->payload);
        }
        else
        {
            printf("[Host %s] DROPPED frame. Dest MAC mismatch.\n", host->name);
        }

        // --- NEW: Safely release the frame when the OS is done with it ---
        release_frame(f);
    }
}

// Instantiate a new Host and its underlying hardware (NIC)
Host *create_host(int id, const char *name, uint8_t *mac_address)
{
    // 1. Allocate memory for the OS-level Host structure
    Host *host = (Host *)malloc(sizeof(Host));
    if (host == NULL)
    {
        fprintf(stderr, "Fatal: Memory allocation failed for Host %s.\n", name);
        exit(1);
    }

    // 2. Assign the ID
    host->id = id;

    // 3. Safely copy the name (preventing buffer overflows)
    strncpy(host->name, name, 31);
    host->name[31] = '\0'; // Guarantee null-termination

    // 4. Create the hardware (NIC) for this host
    // We use default values here: queue capacity 10, 1 Gbps bandwidth, 1.0 ms delay
    host->nic = create_nic(id, mac_address, 10, 1000000000.0, 1.0);

    host->nic->parent_device = (Device *)host; // Set the back-pointer to the Host

    return host;
}

// Clean up
void free_host(Host *host)
{
    if (host == NULL)
        return;
    free_nic(host->nic);
    free(host);
}