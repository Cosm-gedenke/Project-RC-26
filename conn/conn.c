#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>

/** opens a port and binds to it for utilization by an app/client server
keep in mind this does MUST be kept track of to be unbinded at the end
*/
int open_port_udp(int debug) {
  if (debug == 1) {
    printf("opening UDP socket");
  }
  
  int sock;
  struct sockaddr_in udp_address = {};

  // sets up additional necessary informatin  
  udp_address.sin_family = AF_INET; // internet address family
  udp_address.sin_addr.s_addr = htonl(INADDR_ANY); // attach to all interfaces, 0.0.0.0 FIXME might need to change this, technically unsafe.
  udp_address.sin_port = htons(atoi("2000"));
  return 0;

  if((sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
      printf("failed to open UDP socket on port: %d\n consider activating debug mode or switching ports",2000);
  }

  int opt = 1;

  // only on debug mode, sometimes the socket can linger if not properly disposed off
  if (debug == 1) {
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
  }
  
  if(bind(sock, (struct sockaddr * ) &udp_address, sizeof(udp_address)) < 0) {
      printf(" failed to bind to port %d over UDP, this shouldn't have happened", 2000);
  }
    
    return sock;
}

int open_port_tcp(struct sockaddr_in urip, int debug) {
  int sock;
  if((sock = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP)) < 0) {
    printf("failed to open TCP socket on port: %d\n consider activating debug mode or switching ports",htons(urip.sin_port));
  }
    urip.sin_family = AF_INET;
    urip.sin_addr.s_addr = htonl(INADDR_ANY); 

  int opt = 1;
  // same applies here to the UDP comment on line 29
  if (debug == 1) {
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
  }
  
  if(bind(sock, (struct sockaddr * ) &urip, sizeof(urip)) < 0) {
    printf(" failed to bind to port %d over TCP, this shouldn't have happened", htons(urip.sin_port));
  }

  // only one socket for listening ONLY to the server over tcp
  if (listen(sock, 1)< 0) {
    printf("failed to listen on TCP socket, please restart or activate debug mode");
  }
   
  return sock;
    
}
