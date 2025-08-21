/*
 * admin_console.cpp --
 * a stream socket client for a stock market simulation
 * can display, exit and cleanly shut down the server
 */

#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include "Account.h"

// the port client will be connecting to 
#define PORT 4538
// max number of bytes we can get at once 
#define MAXDATASIZE 5000 

// function prototypes for menu display
int show_menu();
// and for function corresponding to menu choices
void requestListing(int sockfd);
void requestExit(int sockfd);
void server_shutdown(int sockfd);

/*
 * the main method:
 * 1 - parses ot the command line parameters (hostname and accountname)
 * 2 - establishes a stream socket connection with the server
 * 3 - creates an Account object (invokes the Account constructor with
 *     the provided accountname as a parameter)
 * 4 - provides a main control loop that invokes show_menu and 
 *     then calls the appropriate method based on the response received.
 */
int main(int argc, char *argv[])
{
	int sockfd;  
	struct hostent *he;
	struct sockaddr_in their_addr; // connector's address information 
	int response;
	char dummy;

	/* get the command line parameters: host and account name */	
	if (argc != 2) {
	    fprintf(stderr,"usage: stock_client hostname \n");
	    exit(1);
	}

	/* get the host info */
	if ((he=gethostbyname(argv[1])) == NULL) {  
	    perror("gethostbyname");
	    exit(1);
	}

	/* create a socket */
	if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
	    perror("socket");
	    exit(1);
	}

	/* set up the address info */
	their_addr.sin_family = AF_INET;    // host byte order 
	their_addr.sin_port = htons(PORT);  // short, network byte order 
	their_addr.sin_addr = *((struct in_addr *)he->h_addr);
	memset(their_addr.sin_zero, '\0', sizeof their_addr.sin_zero);

	/* connect to the stock_server */
	if (connect(sockfd, (struct sockaddr *)&their_addr, sizeof their_addr) == -1)   {
	    perror("connect");
	    exit(1);
	}

	response = show_menu();

	while ((response > 0) && (response <= 3)){
		switch(response){
			case 1: 
				requestListing(sockfd);
				cout <<  "Press any key to continue " << endl;
				cin >> dummy;
				break;

			case 2: 
				cout <<  "Admin Console exiting ... " << endl;
				requestExit(sockfd);
				exit(0);
				break;			//never reached 

			case 3: 
				server_shutdown(sockfd);
				cout <<  "Server shutdown and console exiting ... " << endl;
				exit(0);
				break;

			default:
				printf("Bad input \n");
				
		}
		response = show_menu();
	}

	return 0;
}


/*
 * requestListing sends an "L" to the server 
 * and receives a buffer containing the current stock
 * listing in response.  It then displays the listing 
 */ 
void requestListing(int sockfd){
	int numbytes;
	char buf[MAXDATASIZE];

	/* send Listing request code (L) to server */
	if (send(sockfd, "L\n", 3, 0) == -1)
		perror("send L");

	/* wait for response */
	if ((numbytes=recv(sockfd, buf, MAXDATASIZE-1, 0)) == -1) {
	    perror("recv");
	    exit(1);
	}

	/* dislay response */
	buf[numbytes] = '\0';
	printf("\n    **** Market Stock Listing ***     \n");
	printf("%s\n",buf);
	return;
}


/*
 * requestExit informs the server that the client is disconnecting
 * and closes the sockfd from the client side 
 */
void requestExit(int sockfd){
	int numbytes;
	char buf[MAXDATASIZE];

	// send exit request code (X) to server 
	if (send(sockfd, "X\n", 4, 0) == -1)
		perror("send X");
	//  receive a confirmation from the server
	if ((numbytes=recv(sockfd, buf, MAXDATASIZE-1, 0)) == -1) {
	    perror("recv");
	    exit(1);
	}
	buf[numbytes] = '\0';
	printf("Received: %s",buf);
	// close the socket through which client has been communicating with server
	close(sockfd);
	
	return;
}

/*
 * requestExit informs the server that the client is disconnecting
 * and closes the sockfd from the client side 
 */
void server_shutdown(int sockfd){
	int numbytes;
	char buf[MAXDATASIZE];

	// send shutdown request code (Z) to server 
	if (send(sockfd, "Z\n", 4, 0) == -1)
		perror("send Z");
	//  receive a confirmation from the server
	if ((numbytes=recv(sockfd, buf, MAXDATASIZE-1, 0)) == -1) {
	    perror("recv");
	    exit(1);
	}
	buf[numbytes] = '\0';
	printf("Received: %s",buf);
	// close the socket through which client has been communicating with server
	close(sockfd);
	
	return;
}



/*
 * show_menu() displays a simple text-based menu
 * and returns the user's response 
 */
int show_menu(){
   int resp;

	printf(" ******************************************************* \n");
	printf(" *               Administrative console                * \n");
	printf(" ******************************************************* \n");
	printf("Enter the number of a desired action, or 0 to save & exit\n");
	printf(" ******************************************************* \n");
	printf("  1 - Request listing \n");
	printf("  2 - Admin client exit  \n");
	printf("  3 - Server shutdown \n");
	printf(" *******************************************************  \n");
	printf(" Choice: ");
	scanf("%d", &resp);
	return resp;
}




