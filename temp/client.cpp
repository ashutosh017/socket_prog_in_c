#include <iostream>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <signal.h>
using namespace std;

#define nline '\n'
#define PORT "3000"
#define BACKLOG 10

void *get_in_addr(struct sockaddr *s){
    if(s->sa_family==AF_INET){
        return &((struct sockaddr_in *)s)->sin_addr;
    }
    return &((struct sockaddr_in6 *)s)->sin6_addr;
}


int main(int argc, char *argv[]){
    struct addrinfo hints, *serverinfo, *p;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC;
    hints.ai_flags = AI_PASSIVE;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_addrlen = INET_ADDRSTRLEN;

    int status;

    if(argc!=2){
        cerr<<"usage: client hostname"<<nline;
        exit(1);
    }

    if((status = getaddrinfo(argv[1], "3000", &hints, &serverinfo))!=0){
        cerr<<"getaddrinfo: "<<gai_strerror(status)<<nline;
        return 1;
    };
    int sockfd, newfd;
    char buff[INET6_ADDRSTRLEN];
    for(p=serverinfo; p!=NULL; p=p->ai_next){
        if((sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol))==-1){
            cerr<<"client: socket "<<nline;
            continue;
        }

        inet_ntop(p->ai_family, get_in_addr((struct sockaddr *)&p->ai_addr), buff, sizeof buff );
        cout<<"client attempting to conect to: "<<buff<<nline;

        if(connect(sockfd, p->ai_addr, p->ai_addrlen)==-1){
            cerr<<"clinet: connect"<<nline;
            continue;
        }
        break;
    }

    if(p==NULL){
        cerr<<"client: failed to conect"<<nline;
        exit(1);
    }

    cout<<"client conncted to: "<<buff<<nline;

    freeaddrinfo(serverinfo);
    char msg[100];

    int numbytes;
    if((numbytes = recv(sockfd, msg, 99, 0))==-1){
        cerr<<"recv"<<nline;
        exit(1); 
    }

    msg[numbytes] = '\0';

    cout<<"client received: "<<msg<<nline;

    close(sockfd);

    return 0;    

}

