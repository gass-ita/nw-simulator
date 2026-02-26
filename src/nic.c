#include <stdlib.h>
#include <stdio.h>
#include <string.h> // For memcpy
#include "nic.h"

// Instantiate a new NIC and its internal queues
NIC *create_nic(int id, uint8_t *mac_address, int queue_capacity, double bw, double delay)
{
    NIC *nic = (NIC *)malloc(sizeof(NIC));
    if (nic == NULL)
    {
        fprintf(stderr, "Fatal: Memory allocation failed for NIC.\n");
        exit(1);
    }

    nic->id = id;

    // Copy the 6-byte MAC address into the struct
    if (mac_address != NULL)
    {
        memcpy(nic->mac_address, mac_address, 6);
    }
    else
    {
        memset(nic->mac_address, 0, 6);
    }

    nic->parent_device = NULL; // Will be set later when added to a Host/Router

    // Initialize Link properties
    nic->peer_nic = NULL; // Unplugged by default
    nic->bandwidth_bps = bw;
    nic->prop_delay_ms = delay;
    nic->bit_error_rate = 0.0; // Assume perfect cable by default

    // Create the hardware buffers
    nic->tx_queue = create_queue(queue_capacity);
    nic->rx_queue = create_queue(queue_capacity);

    nic->is_transmitting = false;

    return nic;
}

// "Plug in the cable" between two NICs
void connect_nics(NIC *nic_a, NIC *nic_b)
{
    if (nic_a == NULL || nic_b == NULL)
        return;

    // In a point-to-point full-duplex link, they point at each other
    nic_a->peer_nic = nic_b;
    nic_b->peer_nic = nic_a;

    // Note: In reality, bandwidth and delay are properties of the cable,
    // so both NICs should ideally have the same values configured.
}

// Safely destroy the NIC and its queues
void free_nic(NIC *nic)
{
    if (nic == NULL)
        return;

    // Free the internal queues (which will also free any stuck frames)
    if (nic->tx_queue != NULL)
    {
        free_queue(nic->tx_queue);
    }
    if (nic->rx_queue != NULL)
    {
        free_queue(nic->rx_queue);
    }

    // Unplug from the peer just to be safe (prevent dangling pointers)
    if (nic->peer_nic != NULL)
    {
        nic->peer_nic->peer_nic = NULL;
    }

    free(nic);
}

// Instantly moves a frame from this NIC's Tx to the peer's Rx
void process_tx_queue(NIC *nic)
{
    if (nic == NULL)
        return;

    Frame *f = dequeue(nic->tx_queue);
    if (f == NULL)
        return;

    if (nic->peer_nic == NULL)
    {
        printf("DROP (LINK): NIC %d is unplugged!\n", nic->id);
        // --- NEW: Cable unplugged, drop the frame ---
        release_frame(f);
        return;
    }

    if (!enqueue(nic->peer_nic->rx_queue, f))
    {
        printf("DROP (RX): NIC %d rx_queue is full.\n", nic->peer_nic->id);
        // --- NEW: Destination buffer overflow, drop the frame ---
        release_frame(f);
        return;
    }
}

Frame *process_rx_queue(NIC *nic)
{
    if (nic == NULL)
        return NULL;

    // Pull the next frame from the receive queue
    Frame *f = dequeue(nic->rx_queue);
    if (f == NULL)
    {
        return NULL; // No frames to process
    }

    return f;
}

// Queue a frame for sending, then immediately try to process the queue
int send_frame(NIC *nic, Frame *frame)
{
    if (nic == NULL || frame == NULL)
        return 0;

    if (!enqueue(nic->tx_queue, frame))
    {
        printf("DROP (TX): NIC %d tx_queue is full.\n", nic->id);

        // --- NEW: Safely drop the frame ---
        release_frame(frame);
        return 0;
    }

    process_tx_queue(nic);
    return 1;
}

Frame *receive_frame(NIC *nic)
{
    if (nic == NULL)
        return NULL;

    // Process the receive queue and return the next frame
    return process_rx_queue(nic);
}

// Increment the reference count (Call this when copying a pointer to a new queue)
void retain_frame(Frame *f)
{
    if (f != NULL)
    {
        f->refcount++;
    }
}

// Decrement the reference count. If it hits 0, ACTUALLY free the memory.
void release_frame(Frame *f)
{
    if (f == NULL)
        return;

    f->refcount--;

    if (f->refcount <= 0)
    {
        printf("Freeing frame with payload: '%s'\n", (char *)f->payload);
        // We are the last ones holding this frame. Safe to destroy it completely.
        if (f->payload != NULL)
        {
            free(f->payload);
        }
        free(f);
    }
}
