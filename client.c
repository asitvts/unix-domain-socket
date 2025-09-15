#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <signal.h>
#include <sys/select.h>

#define PATH "/tmp/myunixsocket"
#define BUF 256


int client_fd;

void sig(int num){
	if(num==SIGINT){
		printf("\nterminating gracefully\n");
		exit(0);
	}
}



int main(){
	
	client_fd = socket(AF_UNIX, SOCK_STREAM, 0);
	if(client_fd == -1){
		perror("error ");
		return 1;
	}
	
	printf("socket made\n");

	signal(SIGINT, sig);
	
	
	struct sockaddr_un server_addr;
	
	memset(&server_addr, 0, sizeof(server_addr));
	server_addr.sun_family=AF_UNIX;
	strncpy(server_addr.sun_path, PATH, sizeof(server_addr.sun_path)-1);
	
	int connect_ret = connect(client_fd, (struct sockaddr*)&server_addr, sizeof(struct sockaddr_un));
	if(connect_ret == -1){
		printf("error connecting\n");
		close(client_fd);
		return 2;
	}
	
	printf("connection made\n");
	
	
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
		
		if(FD_ISSET(STDIN_FILENO, &readfds)){
		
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
				printf("some error while sending data to server\n");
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
		if(FD_ISSET(client_fd, &readfds)){
		
			char buf[BUF]={0};	
			
			int bytes_read = recv(client_fd, buf, BUF, 0);
			if(bytes_read==-1){
				printf("error while receiving data\n");
				continue;
			}
			if(bytes_read==0){
				printf("unconditional termination of server\n");
				break;
			}
			
			buf[bytes_read]='\0';
			
			
			printf("msg rcvd: %s\n", buf);
			
			if(strcmp(buf,"close")==0){
				printf("close requested\n");
				break;
			}
		
		}
	
		
		
	}
	
	close(client_fd);
	printf("client closed\n");


	return 0;
}





