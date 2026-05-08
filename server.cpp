#include<iostream>
#include <libc.h>
#include <netdb.h>
#include <sys/socket.h>
#include <signal.h>

using namespace std;

void sigchld_handler(int s){
    (void)s;
    int er = errno;
    while(waitpid(-1, NULL, WNOHANG));
    errno = er;
}

void *get_in_addr(sockaddr_storage *s){
    if(s->ss_family==AF_INET6){
        return &(((struct sockaddr_in6 *)&s)->sin6_addr);
    }
    return &(((struct sockaddr_in *)&s)->sin_addr);
    
}

int main(){
    struct addrinfo *hints, *p, *servinfo;
    struct sigaction sa;
    memset(&hints, 0, sizeof hints);
    memset(&sa, 0, sizeof sa);
    hints->ai_addrlen = INET_ADDRSTRLEN;
    hints->ai_family = AF_INET;
    hints->ai_socktype = SOCK_STREAM;

    int status;
    if((status = getaddrinfo("127.0.0.1", "3000", hints, &servinfo))==-1){
        cerr<<"getaddrinfo: "<<gai_strerror(status);
        exit(1); 
    }

    int sockfd, newfd;
    int yes = 1;
    for(p = servinfo; p!=NULL; p=p->ai_next){
        if((sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol))==-1){
            cerr<<"sockfd\n";
            continue;
        }
        if((setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int)))==-1){
            close(sockfd);
            cerr<<"setsockfd\n";
            continue;
        }
        if(::bind(sockfd, p->ai_addr, p->ai_addrlen)==-1){
            close(sockfd);
            cerr<<"bind\n";
            continue;
        }
        break;
    }

    freeaddrinfo(servinfo);
    if(p==NULL){
        cerr<<"server failed to bind\n";
        exit(1);
    }

    if(listen(sockfd, 10)==-1){
        cerr<<"listen\n";
        exit(1);
    }

    sa.sa_handler = sigchld_handler;
    sigemptyset(&sa.sa_mask);   
    sa.sa_flags = SA_RESTART;
    if((sigaction(SIGCHLD,&sa, NULL))==-1){
        cerr<<"sigaction\n";
        exit(1);
    }
    cout<<"server is waiting for connections..."<<'\n';
    struct sockaddr_storage their_addr;
    socklen_t sin_size = sizeof their_addr;
    char client_ip[INET6_ADDRSTRLEN];

    while(1){
       if((newfd = accept(sockfd, (struct sockaddr *)get_in_addr(&their_addr), &sin_size))==-1){
            cerr<<"newfd\n";
            continue;
       }

       inet_ntop(newfd, &their_addr, client_ip, sizeof their_addr);
       cout<<"client is connected with: "<<client_ip<<"\n";
       if(!fork()){
        close(sockfd);
            if(send(newfd, "hello\n", (size_t)6, 0)==-1){
                cerr<<"failed to send msg\n";
            }
            close(newfd);
            exit(0);
       }
       close(newfd);
       
    }


    



}