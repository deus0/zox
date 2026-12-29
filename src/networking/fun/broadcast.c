// Each network this machine is on has a broadcast address of its own. 255.255.255.255 goes out of one network only,
//  the one with the way out, so a vpn takes it and the lan never hears it
//  - a page in a browser has no networks to list
#ifndef zox_web
#ifdef zox_windows
typedef INTERFACE_INFO net_interface;
#else
typedef struct ifreq net_interface;
#endif

// the machine's networks as the system lists them, asked again with more room till all fit. NULL if it can't say
static net_interface* net_interfaces(int sock, int* count) {
    for (int room = 16; ; room *= 2) {
        const int size = room * (int) sizeof(net_interface);
        net_interface* list = malloc(size);
        if (!list) {
            return NULL;
        }
#ifdef zox_windows
        DWORD used = 0;
        const byte failed = WSAIoctl(sock, SIO_GET_INTERFACE_LIST, NULL, 0, list, size, &used, NULL, NULL) != 0;
        const byte is_short = failed && WSAGetLastError() == WSAEFAULT;
#else
        struct ifconf asked = { .ifc_len = size, .ifc_req = list };
        const byte failed = ioctl(sock, SIOCGIFCONF, &asked) != 0;
        const int used = asked.ifc_len;
        const byte is_short = !failed && used == size;     // it fills what it's given and says no more
#endif
        if (!failed && !is_short) {
            *count = (int) (used / sizeof(net_interface));
            return list;
        }
        free(list);
        if (!is_short) {
            check_socket_error("net_interfaces");
            return NULL;
        }
    }
}

// one's broadcast address, 0 if it has none: off, loopback, or a network of one (most vpns)
static uint net_interface_broadcast(int sock, const net_interface* one) {
#ifdef zox_windows
    (void) sock;
    const u_long flags = one->iiFlags;
    const uint ip = ntohl(one->iiAddress.AddressIn.sin_addr.s_addr);
    const uint mask = ntohl(one->iiNetmask.AddressIn.sin_addr.s_addr);
#else
    const uint ip = ntohl(((const struct sockaddr_in*) &one->ifr_addr)->sin_addr.s_addr);
    struct ifreq asked = *one;
    if (ioctl(sock, SIOCGIFFLAGS, &asked) != 0) {
        return 0;
    }
    const int flags = asked.ifr_flags;
    asked = *one;
    if (ioctl(sock, SIOCGIFNETMASK, &asked) != 0) {
        return 0;
    }
    const uint mask = ntohl(((const struct sockaddr_in*) &asked.ifr_addr)->sin_addr.s_addr);
#endif
    if (!(flags & IFF_UP) || !(flags & IFF_BROADCAST) || (flags & IFF_LOOPBACK) || mask == 0xffffffffu) {
        return 0;
    }
    return ip | ~mask;
}
#endif

// sends a packet to everyone on every network this machine is on, at a port
static void net_send_everyone(int sock, ushort port, const PacketWriter* w) {
    net_send_packet(sock, (byte4) { 255, 255, 255, 255 }, port, w);
#ifndef zox_web
    int count = 0;
    net_interface* list = net_interfaces(sock, &count);
    for (int i = 0; list && i < count; i++) {
        const uint to = net_interface_broadcast(sock, &list[i]);
        if (to) {
            net_send_packet(sock, (byte4) { to >> 24, (to >> 16) & 0xff, (to >> 8) & 0xff, to & 0xff }, port, w);
        }
    }
    free(list);
#endif
}
