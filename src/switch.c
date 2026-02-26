#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "switch.h"

// Helper to check if two MAC addresses match
bool macs_equal(uint8_t *mac1, uint8_t *mac2)
{
    return memcmp(mac1, mac2, 6) == 0;
}

// Deep copy a frame (vital for flooding!)
Frame *clone_frame(Frame *original)
{
    if (original == NULL)
        return NULL;

    Frame *copy = (Frame *)malloc(sizeof(Frame));
    memcpy(copy->dest_mac, original->dest_mac, 6);
    memcpy(copy->src_mac, original->src_mac, 6);
    copy->ethertype = original->ethertype;
    copy->payload_size = original->payload_size;

    // Deep copy the payload memory
    if (original->payload != NULL && original->payload_size > 0)
    {
        copy->payload = malloc(original->payload_size);
        memcpy(copy->payload, original->payload, original->payload_size);
    }
    else
    {
        copy->payload = NULL;
    }
    return copy;
}

// Instantiate a new switch
Switch *create_switch(int id, int num_ports, int queue_capacity)
{
    Switch *sw = (Switch *)malloc(sizeof(Switch));
    sw->id = id;
    sw->num_ports = num_ports > MAX_PORTS ? MAX_PORTS : num_ports;

    // Initialize the MAC table to empty
    for (int i = 0; i < MAX_MAC_ENTRIES; i++)
    {
        sw->mac_table[i].is_active = false;
    }

    // Create the NICs (Ports)
    for (int i = 0; i < sw->num_ports; i++)
    {
        // We pass NULL for MAC because switch ports don't have their own MACs
        sw->ports[i] = create_nic(i, NULL, queue_capacity, 1000000000.0, 1.0);
        sw->ports[i]->parent_device = (Device *)sw; // Set the back-pointer to the Switch
    }

    return sw;
}

// The core logic: Learning and Forwarding
void switch_process_frames(Switch *sw)
{
    if (sw == NULL)
        return;

    // Check every port's rx_queue for incoming frames
    for (int i = 0; i < sw->num_ports; i++)
    {
        NIC *incoming_port = sw->ports[i];
        Frame *f = receive_frame(incoming_port);

        if (f == NULL)
            continue; // No frames on this port right now

        // --- 1. LEARNING ---
        // Record the Source MAC and the port it came from
        bool learned = false;
        for (int j = 0; j < MAX_MAC_ENTRIES; j++)
        {
            if (!sw->mac_table[j].is_active || macs_equal(sw->mac_table[j].mac_address, f->src_mac))
            {
                memcpy(sw->mac_table[j].mac_address, f->src_mac, 6);
                sw->mac_table[j].port_index = i;
                sw->mac_table[j].is_active = true;
                learned = true;
                break;
            }
        }

        if (!learned)
        {
            printf("Switch %d: MAC table full, cannot learn new address.\n", sw->id);
        }

        // --- 2. FORWARDING / FLOODING ---
        int target_port = -1;
        // Look up the destination MAC in our table
        for (int j = 0; j < MAX_MAC_ENTRIES; j++)
        {
            if (sw->mac_table[j].is_active && macs_equal(sw->mac_table[j].mac_address, f->dest_mac))
            {
                target_port = sw->mac_table[j].port_index;
                break;
            }
        }

        if (target_port != -1)
        {
            // Unicast: We know where this goes! Send it directly.
            printf("Switch %d: Forwarding frame to Port %d\n", sw->id, target_port);
            send_frame(sw->ports[target_port], f);
        }
        else
        {
            // FLOODING: We don't know where this goes.
            printf("Switch %d: Flooding unknown destination out all other ports.\n", sw->id);

            for (int p = 0; p < sw->num_ports; p++)
            {
                if (p != i) // Don't send back out the incoming port`
                {

                    // 1. Tell the frame it has another owner!
                    retain_frame(f);

                    // 2. Send the EXACT SAME POINTER to the other port
                    if (!send_frame(sw->ports[p], f))
                    {
                        // If the send failed (queue full), send_frame usually frees it.
                        // But now, it will just call release_frame(f), safely dropping the count.
                    }
                }
            }

            // 3. The switch itself is done with its original ownership of the frame
            release_frame(f);
        }
    }
}

// Clean up memory
void free_switch(Switch *sw)
{
    if (sw == NULL)
        return;
    for (int i = 0; i < sw->num_ports; i++)
    {
        free_nic(sw->ports[i]);
    }
    free(sw);
}