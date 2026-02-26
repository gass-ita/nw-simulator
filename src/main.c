#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include "host.h"
#include "switch.h"

// A helper function to simulate the passage of time.
// Every time this is called, frames move exactly ONE hop across the network.
void network_tick(Switch **switches, int num_sw, Host **hosts, int num_hosts)
{
    // 1. All switches process their incoming queues
    for (int i = 0; i < num_sw; i++)
    {
        switch_process_frames(switches[i]);
    }
    // 2. All hosts process their incoming queues
    for (int i = 0; i < num_hosts; i++)
    {
        host_receive_frames(hosts[i]);
    }
}

int main()
{
    printf("--- BUILDING COMPLEX 5-SWITCH NETWORK ---\n");

    // 1. Create 5 Switches (4 ports each)
    Switch *sw[5];
    for (int i = 0; i < 5; i++)
    {
        sw[i] = create_switch(i + 1, 4, 100);
    }

    // 2. Create 4 Hosts
    uint8_t mac_a[6] = {0xAA, 0, 0, 0, 0, 0x01};
    uint8_t mac_b[6] = {0xBB, 0, 0, 0, 0, 0x02};
    uint8_t mac_c[6] = {0xCC, 0, 0, 0, 0, 0x03};
    uint8_t mac_d[6] = {0xDD, 0, 0, 0, 0, 0x04};

    Host *hosts[4];
    hosts[0] = create_host(100, "Alice", mac_a);
    hosts[1] = create_host(101, "Bob", mac_b);
    hosts[2] = create_host(102, "Charlie", mac_c);
    hosts[3] = create_host(103, "Dave", mac_d);

    // 3. Wire the Core and Distribution Switches (The Backbone)
    // Sw1 is the Core. Sw2 and Sw3 are connected to it.
    connect_nics(sw[0]->ports[0], sw[1]->ports[0]); // Sw1 <-> Sw2
    connect_nics(sw[0]->ports[1], sw[2]->ports[0]); // Sw1 <-> Sw3

    // Sw4 connects to Sw2. Sw5 connects to Sw3.
    connect_nics(sw[1]->ports[1], sw[3]->ports[0]); // Sw2 <-> Sw4
    connect_nics(sw[2]->ports[1], sw[4]->ports[0]); // Sw3 <-> Sw5

    // 4. Plug in the Hosts at the edges
    connect_nics(hosts[0]->nic, sw[3]->ports[1]); // Alice -> Sw4
    connect_nics(hosts[1]->nic, sw[4]->ports[1]); // Bob   -> Sw5
    connect_nics(hosts[2]->nic, sw[1]->ports[2]); // Charlie -> Sw2
    connect_nics(hosts[3]->nic, sw[2]->ports[2]); // Dave    -> Sw3

    // =========================================================================
    // TEST 1: The Massive Flood
    // Alice (on Sw4) sends to Bob (on Sw5). No switch knows where Bob is.
    // =========================================================================
    printf("\n--- TEST 1: Alice sends to Bob (Global Flood) ---\n");
    host_send_message(hosts[0], mac_b, "Hello across the network, Bob!");

    // It takes multiple hops (ticks) for the frame to cross the network:
    // Tick 1: Alice -> Sw4
    // Tick 2: Sw4 -> Sw2 (Flooded)
    // Tick 3: Sw2 -> Sw1 & Charlie (Flooded)
    // Tick 4: Sw1 -> Sw3 (Flooded)
    // Tick 5: Sw3 -> Sw5 & Dave (Flooded)
    // Tick 6: Sw5 -> Bob (Flooded)

    for (int tick = 1; tick <= 6; tick++)
    {
        printf("\n--- TICK %d ---\n", tick);
        network_tick(sw, 5, hosts, 4);
    }

    // =========================================================================
    // TEST 2: The Silent Unicast Return
    // Bob replies to Alice. The switches learned Alice's path during the flood!
    // =========================================================================
    printf("\n\n--- TEST 2: Bob replies to Alice (Learned Unicast Path) ---\n");
    host_send_message(hosts[1], mac_a, "I got your message, Alice!");

    // Watch the terminal output closely here. You will see it ONLY traverse
    // Sw5 -> Sw3 -> Sw1 -> Sw2 -> Sw4 -> Alice.
    // Charlie and Dave won't even see the packet dropped on their NICs!
    for (int tick = 1; tick <= 6; tick++)
    {
        printf("\n--- TICK %d ---\n", tick);
        network_tick(sw, 5, hosts, 4);
    }

    // --- CLEANUP ---
    for (int i = 0; i < 4; i++)
        free_host(hosts[i]);
    for (int i = 0; i < 5; i++)
        free_switch(sw[i]);

    return 0;
}