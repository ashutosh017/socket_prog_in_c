#include <iostream>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <signal.h>
#include <sys/wait.h>

using namespace std;

#define nline '\n'
#define MY_PORT "3000"
#define BACKLOG 10

void *get_in_addr(struct sockaddr *sa){
    if(sa->sa_family == AF_INET){
		return &(((struct sockaddr_in*)sa)->sin_addr);
    }
    return &(((struct sockaddr_in6 *)sa)->sin6_addr);
}

void sigchld_handler(int s)
{
	(void)s; // quiet unused variable warning

	// waitpid() might overwrite errno, so we save and restore it:
	int saved_errno = errno;

	while(waitpid(-1, NULL, WNOHANG) > 0);

	errno = saved_errno;
}

int main()
{
    struct sigaction sa;
    struct addrinfo hints, *serverinfo, *p;
    struct sockaddr_storage their_addr;
    memset(&hints, 0, sizeof hints);
  	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE; // use my IP

    char s[INET6_ADDRSTRLEN];

    int rv, sockfd, newfd;
    int yes = 1;
    socklen_t sin_size;
    if ((rv = getaddrinfo(NULL, "3000", &hints, &serverinfo)) != 0)
    {
        cerr << "getaddrinfo: " << gai_strerror(rv) << nline;
        return 1;
    }

    for (p = serverinfo; serverinfo != NULL; p = p->ai_next)
    {
        if ((sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) == -1)
        {
            cerr << "socket error: " << gai_strerror(sockfd) << nline;
           continue;
        }

        if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int)) == -1)
        {
            close(sockfd);
            cerr << "sockopt error: " << gai_strerror(sockfd) << nline;
            exit(1);
        }

        if(::bind(sockfd, p->ai_addr, p->ai_addrlen)==-1){
            close(sockfd);
            cerr<<"socket: bind"<<nline;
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
        cerr<<"listen\n";
        exit(1);
    }

	sa.sa_handler = sigchld_handler;
	sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;

    if(sigaction(SIGCHLD, &sa, NULL)==-1){
        cerr<<"sigaction\n";
        exit(1);
    }

    cout<<"server is waiting for connections..."<<nline;


    while (1)
    {
        sin_size = sizeof their_addr;
        newfd = accept(sockfd, (struct sockaddr *)&their_addr, &sin_size);
        if(newfd == -1){
            cerr<<"newfd\n";
            continue;
        }
        inet_ntop(their_addr.ss_family, get_in_addr((struct sockaddr *)&their_addr), s, sizeof s);

        cout<<"server connect from: "<<s<<nline;
        if(!fork()){
            close(sockfd);
            char msg[] = "hello world\n";
            if(send(newfd, msg, sizeof msg,0 )==-1){
                cerr<<"send\n";
            }
            close(newfd);
            exit(0);
        }
        close(newfd);
    }

    return 0;
}
