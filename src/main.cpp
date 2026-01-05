#include <chrono>
#include <fstream>
#include <iostream>
#include <vector>
#include <cstring>
#include <iomanip>
#include <thread> // Added for sleep
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <net/ethernet.h> 
#include <linux/if_packet.h>
#include <net/if.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <netinet/ip.h>
#include <netinet/tcp.h>

// ==========================================
// YOUR GATEWAY MAC ADDRESS
// ==========================================
unsigned char DEST_MAC[] = {0x00, 0x15, 0x5d, 0x50, 0xc5, 0xc9}; 

#define BUFFER_SIZE 65536

struct PseudoHeader {
    uint32_t src_ip;
    uint32_t dest_ip;
    uint8_t reserved;
    uint8_t protocol;
    uint16_t tcp_len;
};

// Standard Internet Checksum Algorithm
unsigned short calculate_checksum(void* b, int len) {
    unsigned short* buf = (unsigned short*)b;
    unsigned int sum = 0;
    unsigned short result;
    for (sum = 0; len > 1; len -= 2) sum += *buf++;
    if (len == 1) sum += *(unsigned char*)buf;
    sum = (sum >> 16) + (sum & 0xFFFF);
    sum += (sum >> 16);
    result = ~sum;
    return result;
}

class NeuroStack {
private:
    int sock_fd;
    int if_index;
    std::string interface_name;
    unsigned char src_mac[6];
    uint32_t src_ip;

    // TCP State Tracking
    uint32_t my_seq_num;
    uint32_t server_seq_num;

public:
    NeuroStack(const std::string& iface) : interface_name(iface) {
        sock_fd = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL));
        if (sock_fd < 0) { perror("Socket failed"); exit(1); }

        struct ifreq ifr;
        memset(&ifr, 0, sizeof(ifr));
        strncpy(ifr.ifr_name, interface_name.c_str(), IFNAMSIZ - 1);
        
        if (ioctl(sock_fd, SIOCGIFINDEX, &ifr) < 0) { perror("ioctl index failed"); exit(1); }
        if_index = ifr.ifr_ifindex; 

        if (ioctl(sock_fd, SIOCGIFHWADDR, &ifr) < 0) { perror("ioctl mac failed"); exit(1); }
        memcpy(src_mac, ifr.ifr_hwaddr.sa_data, 6);

        if (ioctl(sock_fd, SIOCGIFADDR, &ifr) < 0) { perror("ioctl ip failed"); exit(1); }
        src_ip = ((struct sockaddr_in*)&ifr.ifr_addr)->sin_addr.s_addr;

        struct sockaddr_ll sll;
        memset(&sll, 0, sizeof(sll));
        sll.sll_family = AF_PACKET;
        sll.sll_ifindex = if_index;
        sll.sll_protocol = htons(ETH_P_ALL);
        if (bind(sock_fd, (struct sockaddr*)&sll, sizeof(sll)) < 0) { perror("Bind failed"); exit(1); }

        // Initialize our Sequence Number (Random start)
        my_seq_num = 1000;
        
        std::cout << "[*] Stack initialized. My IP: " << inet_ntoa(*(struct in_addr*)&src_ip) << std::endl;
    }

    // Generic TCP Packet Sender
    void send_tcp_packet(const std::string& dest_ip_str, int dest_port, uint8_t flags, uint32_t seq, uint32_t ack) {
        char packet[BUFFER_SIZE];
        memset(packet, 0, BUFFER_SIZE);

        struct ethhdr* eth = (struct ethhdr*)packet;
        struct iphdr* ip = (struct iphdr*)(packet + sizeof(struct ethhdr));
        struct tcphdr* tcp = (struct tcphdr*)(packet + sizeof(struct ethhdr) + sizeof(struct iphdr));

        // 1. Ethernet Header
        memcpy(eth->h_dest, DEST_MAC, 6);
        memcpy(eth->h_source, src_mac, 6);
        eth->h_proto = htons(ETH_P_IP);

        // 2. IP Header
        ip->ihl = 5; ip->version = 4; ip->tos = 0;
        ip->tot_len = htons(sizeof(struct iphdr) + sizeof(struct tcphdr));
        ip->id = htons(54321); ip->frag_off = 0; ip->ttl = 64;
        ip->protocol = IPPROTO_TCP;
        ip->saddr = src_ip;
        ip->daddr = inet_addr(dest_ip_str.c_str());
        ip->check = calculate_checksum((unsigned short*)ip, sizeof(struct iphdr));

        // 3. TCP Header
        tcp->source = htons(12345);
        tcp->dest = htons(dest_port);
        tcp->seq = htonl(seq);
        tcp->ack_seq = htonl(ack); // Crucial for Step 3
        tcp->doff = 5;
        
        // Flags: 0x02 = SYN, 0x10 = ACK, 0x12 = SYN+ACK
        tcp->syn = (flags & 0x02) ? 1 : 0;
        tcp->ack = (flags & 0x10) ? 1 : 0;
        
        tcp->window = htons(5840);
        tcp->check = 0;

        // 4. TCP Checksum (Pseudo-Header required)
        char pseudo_packet[BUFFER_SIZE];
        struct PseudoHeader* psh = (struct PseudoHeader*)pseudo_packet;
        psh->src_ip = src_ip;
        psh->dest_ip = inet_addr(dest_ip_str.c_str());
        psh->reserved = 0;
        psh->protocol = IPPROTO_TCP;
        psh->tcp_len = htons(sizeof(struct tcphdr));
        memcpy(pseudo_packet + sizeof(struct PseudoHeader), tcp, sizeof(struct tcphdr));
        tcp->check = calculate_checksum((unsigned short*)pseudo_packet, sizeof(struct PseudoHeader) + sizeof(struct tcphdr));

        // 5. Send to Wire
        struct sockaddr_ll socket_address;
        memset(&socket_address, 0, sizeof(socket_address));
        socket_address.sll_family = AF_PACKET;
        socket_address.sll_ifindex = if_index;
        socket_address.sll_halen = ETH_ALEN;
        memcpy(socket_address.sll_addr, DEST_MAC, 6);

        if (sendto(sock_fd, packet, sizeof(struct ethhdr) + sizeof(struct iphdr) + sizeof(struct tcphdr), 
                   0, (struct sockaddr*)&socket_address, sizeof(socket_address)) < 0) {
            perror("Send failed");
        }
    }

    // === THE SMART HANDSHAKE ===
    void perform_handshake(const std::string& target_ip, int port) {
        
        // ---------------------------------------------------------
        // 1. AI PREDICTION CHECK (The "Pre-Cog" Layer)
        // ---------------------------------------------------------
        std::ifstream infile("next_prediction.txt");
        int predicted_latency = 0;
        if (infile.good()) {
            infile >> predicted_latency;
        }
        infile.close();

        std::cout << "[NEURO] AI Predicted Next Latency: " << predicted_latency << " us" << std::endl;

        // Decision Threshold: If prediction > 40ms (40000us), we consider it CONGESTION.
        if (predicted_latency > 40000) {
            std::cout << "!!! CONGESTION DETECTED !!!" << std::endl;
            std::cout << "!!! SMART-STACK BACKING OFF FOR 2 SECONDS !!!" << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(2));
            std::cout << "[NEURO] Resuming operations..." << std::endl;
        } else {
            std::cout << "[NEURO] Network Condition: GREEN. Proceeding..." << std::endl;
        }
        // ---------------------------------------------------------

        // [Step 1] Send SYN
        auto start_time = std::chrono::high_resolution_clock::now();

        std::cout << "[1/3] Sending SYN..." << std::endl;
        send_tcp_packet(target_ip, port, 0x02, my_seq_num, 0);

        // [Step 2] Wait for SYN-ACK
        std::vector<unsigned char> buffer(BUFFER_SIZE);
        struct sockaddr_ll src_addr;
        socklen_t addr_len = sizeof(src_addr);

        while (true) {
            int size = recvfrom(sock_fd, buffer.data(), BUFFER_SIZE, 0, (struct sockaddr*)&src_addr, &addr_len);
            if (size < 0) continue;

            struct ethhdr* eth = (struct ethhdr*)buffer.data();
            if (ntohs(eth->h_proto) != ETH_P_IP) continue;
            struct iphdr* ip = (struct iphdr*)(buffer.data() + sizeof(struct ethhdr));
            if (ip->protocol != IPPROTO_TCP) continue;
            struct tcphdr* tcp = (struct tcphdr*)(buffer.data() + sizeof(struct ethhdr) + (ip->ihl*4));

            if (ntohs(tcp->dest) == 12345 && tcp->syn && tcp->ack) {
                // STOP THE CLOCK!
                auto end_time = std::chrono::high_resolution_clock::now();
                auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time).count();

                server_seq_num = ntohl(tcp->seq);
                std::cout << "      Received SYN-ACK in " << duration << " microseconds." << std::endl;
                
                // [Step 3] Send Final ACK
                send_tcp_packet(target_ip, port, 0x10, my_seq_num + 1, server_seq_num + 1);
                std::cout << "[SUCCESS] Connection ESTABLISHED!" << std::endl;

                // [Step 4] Log Data for AI Training
                std::ofstream log_file;
                log_file.open("latency_data.csv", std::ios_base::app); // Append mode
                log_file << target_ip << "," << duration << "\n";
                log_file.close();
                std::cout << "[DATA] Logged RTT to latency_data.csv" << std::endl;

                break;
            }
        }
    }
    
    ~NeuroStack() { close(sock_fd); }
};

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: sudo " << argv[0] << " <interface_name>" << std::endl;
        return 1;
    }

    NeuroStack stack(argv[1]);
    
    // Connect to Google Public DNS (8.8.8.8) on Port 53
    stack.perform_handshake("172.28.80.1", 80);

    return 0;
}