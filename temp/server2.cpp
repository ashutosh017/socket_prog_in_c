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

void *get_sin_addr(struct sockaddr_storage *s){
    if(s->ss_family==AF_INET){
        return &((struct sockaddr_in*)s)->sin_addr;
    }
    return &((struct sockaddr_in6 *)s)->sin6_addr;

}

void sigchld_handler(int s){
    (void)s;
    int error = errno;
    while(waitpid(-1, NULL, WNOHANG)>0);
    errno = error;
}

int main()
{
    struct addrinfo hints, *serverinfo, *p;
    struct sockaddr_storage their_addr;
    struct sigaction sa;

    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_addrlen = INET_ADDRSTRLEN;
    hints.ai_flags = AI_PASSIVE;

    int rv, sockfd, yes = 1, newfd;

    if((rv = getaddrinfo(NULL, PORT, &hints, &serverinfo ))==-1){
        cerr<<"getaddrinfo error: "<<gai_strerror(rv)<<nline;
        return 1;
    }

    for(p=serverinfo; p!=NULL; p=p->ai_next){
        if((sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol))==-1){
            cerr<<"socket error: "<<gai_strerror(sockfd)<<nline;
            continue;
        }
        
        if(setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int))==-1){
            close(sockfd);
            cerr<<"setsockopt error"<<nline;
            continue; 
        };

        if(::bind(sockfd, p->ai_addr, p->ai_addrlen)==-1){
            close(sockfd);
            cerr<<"bind error"<<nline;
            continue;
        }
        break;

    }

    freeaddrinfo(serverinfo);

    if(p==NULL){
        cerr<<"server: failed to bind\n";
        exit(1);
    }

    if(listen(sockfd, BACKLOG)==-1){
        cerr<<"server: failed to listen\n";
        exit(1);
    }

    sa.sa_handler = sigchld_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    if(sigaction(SIGCHLD, &sa, NULL)==-1){
        cerr<<"sigaction"<<nline;
        exit(1);
    }

    cout<<"server is waiting for connections..."<<nline;

    socklen_t sin_size;
    char ip[INET6_ADDRSTRLEN];

    while(true){
        sin_size = sizeof their_addr;
        if((newfd = accept(sockfd, (struct sockaddr *)&their_addr, &sin_size))==-1){
            cerr<<"accept failed"<<nline;
            continue;
        }
        inet_ntop(their_addr.ss_family, get_sin_addr(&their_addr), ip, sizeof ip);
        cout<<"user is trying to connect with: "<<ip<<nline;

        if(!fork()){
            close(sockfd);
            char msg[] = "hello world\n";
            if(send(newfd,msg,sizeof msg,0)==-1){
                cerr<<"failed to send msg\n";
            }
            close(newfd);
            exit(0);
        }
        close(newfd);
    }
    
   
}
