// what a zox_packet_hosted says
typedef struct {
    uint room;
    uint turn;
    byte sent_on;       // another says it for that host
    byte ok;
    NetEndpoint at;
} NetHosted;
