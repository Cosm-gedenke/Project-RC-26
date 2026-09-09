#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
/**
constructs the urip to be properly interfacable for UDP and TCP connections
auxilary, don't call this directly for any reason
*/
int setup_urip(struct sockaddr_in* urip) {
  urip->sin_family = AF_INET; // internet address family
  urip->sin_addr.s_addr = htonl(INADDR_ANY); // attach to all interfaces, 0.0.0.0 FIXME might need to change this, technically unsafe.
  return 0;
}

/** opens a port and binds to it for utilization by an app/client server
keep in mind this does MUST be kept track of to be unbinded at the end
*/
int open_port_udp(struct sockaddr_in urip, int debug) {
  if (debug == 1) {
    printf("opening UDP socket");
  }

  int sock;
  setup_urip(&urip);

  if((sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
      printf("failed to open socket on port: %d\n consider activating debug mode or switching ports", htonl(urip.sin_port));
  }

  int opt = 1;

  // only on debug mode, sometimes the socket can linger if not properly disposed off
  if (debug == 1) {
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
  }
  
  if(bind(sock, (struct sockaddr * ) &urip, sizeof(urip)) < 0) {
      printf(" failed to bind to port %d, this shouldn't have happened", htonl(urip.sin_port));
  }
    
    return sock;
    
 
}
