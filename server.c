#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <signal.h>
#include <sys/select.h>


#define PATH "/tmp/myunixsocket"
#define MAX_CLIENTS 5
#define BACKLOG MAX_CLIENTS*2
#define BUF 256



int server_fd;


void sig(int num){
	if(num==SIGINT){
		close(server_fd);
		unlink(PATH);
		printf("\nterminating gracefully\n");
		exit(0);
	}
}



int main(){

	unlink(PATH);

	server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
	if(server_fd==-1){
		printf("error making the server\n");
		unlink(PATH);
		return 1;
	}
	
	printf("server made\n");
	
	signal(SIGINT, sig);
	
	struct sockaddr_un server_addr;
	
	memset(&server_addr, 0, sizeof(server_addr));
	server_addr.sun_family=AF_UNIX;
	strncpy(server_addr.sun_path, PATH, sizeof(server_addr.sun_path)-1);
	
	int bind_ret = bind(server_fd, (struct sockaddr*)&server_addr, sizeof(struct sockaddr_un));
	if(bind_ret == -1){
		printf("error in bind\n");
		close(server_fd);
		unlink(PATH);
		printf("closed and unlinked\n");
		return 2;
	}
	
	printf("bind done\n");
	
	int listen_ret = listen(server_fd, BACKLOG);
	if(listen_ret == -1){
		printf("error while listening\n");
		close(server_fd);
		unlink(PATH);
		printf("closed and unlinked\n");
		return 3;
	}
	
	printf("listening for incoming connections\n");
	
	int client_fd = accept(server_fd, NULL, NULL);	// ask
	if(client_fd == -1){
		printf("error connecting to client\n");
		close(server_fd);
		unlink(PATH);
		printf("closed and unlinked\n");
		return 4;
	}
	
	printf("client accepted\nready to receive data\n");
	
	fd_set readfds;
	
	int max = STDIN_FILENO > client_fd ? STDIN_FILENO : client_fd;
	
	
	while(1){
	
		FD_ZERO(&readfds);
		FD_SET(STDIN_FILENO, &readfds);
		FD_SET(client_fd, &readfds);
		
		int select_ret = select(max+1, &readfds, NULL, NULL, NULL);
		if(select_ret == -1){		// 0 is for timeout
			perror("error");
			continue;
		}
	
		
		if(FD_ISSET(client_fd,&readfds)){
		
			char buf[BUF]={0};	
			
			int bytes_read = recv(client_fd, buf, BUF, 0);
			if(bytes_read==-1){
				printf("error while receiving data\n");
				continue;
			}
			if(bytes_read==0){
				printf("unconditional termination of client\n");
				break;
			}
			
			buf[bytes_read]='\0';
			
			
			printf("msg rcvd: %s\n", buf);
			
			if(strcmp(buf,"close")==0){
				printf("close requested\n");
				break;
			}
		}
		
		if(FD_ISSET(STDIN_FILENO,&readfds)){
			
			char* string = NULL;
			size_t size=0;
			ssize_t bytes_read = getline(&string, &size, stdin);
			
			if(bytes_read<0){
				printf("error reading from stdin\n");
				continue;
			}
			
			string[strcspn(string,"\n")]='\0';
			
			int bytes_sent=send(client_fd, string, strlen(string), 0);
			if(bytes_sent<0){
				printf("some error while sending data to client\n");
				continue;
			}
			
			printf("sent\n");
			
			if(strcmp(string, "close")==0){
				printf("close detected\n");
				free(string);
				string=NULL;
				break;
			}
			
			free(string);
			string=NULL;
		
		}
	
	}
	
	close(client_fd);
	close(server_fd);
	unlink(PATH);
	printf("closed and unlinked\n");
	
	
	

	return 0;
}





