#ifndef SWITCH_H
#define SWITCH_H

#include <stdint.h>
#include "nic.h"

#define MAX_PORTS 24
#define MAX_MAC_ENTRIES 100

// A single entry in the Switch's brain
typedef struct MacTableEntry
{
    uint8_t mac_address[6];
    int port_index; // Which port (0 to num_ports-1) this MAC is on
    bool is_active; // Is this entry currently in use?
} MacTableEntry;

// The Switch device
typedef struct Switch
{
    int id;
    int num_ports;
    NIC *ports[MAX_PORTS]; // Array of pointers to its NICs

    MacTableEntry mac_table[MAX_MAC_ENTRIES];
} Switch;

// Function prototypes
Switch *create_switch(int id, int num_ports, int queue_capacity);
void switch_process_frames(Switch *sw);
void free_switch(Switch *sw);

// Helper function to safely duplicate frames for flooding
Frame *clone_frame(Frame *original);

#endif // SWITCH_H