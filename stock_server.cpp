/*
 * st_stock_server.cpp
 * - a single-threaded stream socket server for a stock market simulation
 * 
 */

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include "Market.h"
#include <pthread.h>
#include <sstream>

#define MYPORT 4538	// the port users will be connecting to
#define BACKLOG 10	 // how many pending connections queue will hold
#define MAXDATASIZE 80 // max number of bytes server can get at once 

int dayNumber = 0; // default to day 0

Market* mark; // global pointer to Market
pthread_mutex_t marketlock;

/* function prototype for the process that handles the connection */
void* handle_connection(void* ptr_to_fd);

/* function prototypes for functions for type of code that clients can send */
void request_listing(int new_fd);
void request_buy(int new_fd, char* buf);
void request_limit_buy(int new_fd, char* buf);
void request_sell(int new_fd, char* buf);
void request_limit_sell(int new_fd, char* buf);
void request_exit(int new_fd);
void server_shutdown(int new_fd);

int main(int argc, char* argv[]) {

    if (argc > 1) {
        dayNumber = atoi(argv[1]);
    }

    string filename = "stocks" + to_string(dayNumber) + ".txt";
    mark = new Market(filename);

    int sockfd, new_fd;
    struct sockaddr_in my_addr;
    struct sockaddr_in their_addr;
    socklen_t sin_size;
    int yes = 1;
    pthread_t t;
	
	// create a socket and receive the associated file descriptor
    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        perror("socket");
        exit(1);
    }

	// set socket options for that socket
    if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int)) == -1) {
        perror("setsockopt");
        exit(1);
    }

	// construct the data structure with address info for this server
    my_addr.sin_family = AF_INET;
    my_addr.sin_port = htons(MYPORT);
    my_addr.sin_addr.s_addr = INADDR_ANY;
    memset(my_addr.sin_zero, '\0', sizeof my_addr.sin_zero);

    // associate the above address info with this socket
	 if (bind(sockfd, (struct sockaddr*)&my_addr, sizeof my_addr) == -1) {
        perror("bind");
        exit(1);
    }

	// indicate that this socket will listen for connections
	// with up to BACKLOG number of connection requests allowed to queue up
    if (listen(sockfd, BACKLOG) == -1) {
        perror("listen");
        exit(1);
    }

    pthread_mutex_init(&marketlock, NULL);

	// main accept() loop
    while (1) {
        sin_size = sizeof their_addr;
        if ((new_fd = accept(sockfd, (struct sockaddr*)&their_addr, &sin_size)) == -1) {
            perror("accept");
            continue;
        }

        printf("server: got connection from %s\n", inet_ntoa(their_addr.sin_addr));

        int* arg_pointer = (int*)malloc(sizeof(int));
        *arg_pointer = new_fd;

      // hand off the new_fd to handle_connection, which does the work of 
      // communicating with a client
      //handle_connection(new_fd);
		  if (pthread_create(&t, NULL, handle_connection, arg_pointer) != 0) {
            perror("pthread create");
            free(arg_pointer);
            continue;
        }
    }

    return 0;
}

void* handle_connection(void* ptr_to_fd) {
    int numbytes;
    char buf[MAXDATASIZE];

// receive a string from the client
    int fd = *((int*)ptr_to_fd);
    free(ptr_to_fd);

    while ((numbytes = recv(fd, buf, MAXDATASIZE - 1, 0)) > 0) {
        buf[numbytes] = '\0';
      // use the first character of the response to determine which
      // function to invoke
        switch (buf[0]) {
            case 'L':
                request_listing(fd);
                printf("Listing served\n");
                break;
            case 'B':
                request_buy(fd, buf);
                printf("Buy request served\n");
                break;
            case 'S':
                request_sell(fd, buf);
                printf("Sell request served\n");
                break;
            case 'b':
                request_limit_buy(fd, buf);
                printf("Limit buy request served\n");
                break;
            case 's':
                request_limit_sell(fd, buf);
                printf("Limit sell request served\n");
                break;
            case 'X':
                request_exit(fd);
                printf("Client exit request served\n");
                break;
            case 'Z':
                printf("Received server shutdown request\n");
                server_shutdown(fd);
                break;
        }
    }

    close(fd);
    return NULL;
}

// process requestion to send a listing of all the stock info in the market obje
// can come from admin_console or stock_client
void request_listing(int new_fd) {
    pthread_mutex_lock(&marketlock);
    string listing = mark->getStocks();
    if (send(new_fd, listing.c_str(), listing.length(), 0) == -1)
        perror("list processing");
    pthread_mutex_unlock(&marketlock);
}

// process a buy request from the client
void request_buy(int new_fd, char* buf) {
    pthread_mutex_lock(&marketlock);
    string transaction, symbol;
    int quant;
    double balance;

    transaction = strtok(buf, " \n");
    symbol = strtok(NULL, " \n");
    quant = atoi(strtok(NULL, " \n"));
    balance = atof(strtok(NULL, " \n"));

    Stock& st = mark->getStockBySymbol(symbol);
    double cost = st.buyShares(quant, balance);
    double cps = cost / quant;

    bzero(buf, MAXDATASIZE);
    sprintf(buf, "%s,%s,%d,%f,%f\n", st.getName().c_str(), st.getSymbol().c_str(), quant, cps, cost);
    if (send(new_fd, buf, strlen(buf), 0) == -1)
        perror("buy processing");

    pthread_mutex_unlock(&marketlock);
}

// process a limit buy request from the client
void request_limit_buy(int new_fd, char* buf) {
    pthread_mutex_lock(&marketlock);
    string transaction, symbol;
    int quant;
    double limit_price, balance;

    transaction = strtok(buf, " \n");
    symbol = strtok(NULL, " \n");
    quant = atoi(strtok(NULL, " \n"));
    limit_price = atof(strtok(NULL, " \n"));
    balance = atof(strtok(NULL, " \n"));

    Stock& st = mark->getStockBySymbol(symbol);
    double cps = st.getPrice();
    double cost = (cps <= limit_price) ? st.buyShares(quant, balance) : 0.0;

    bzero(buf, MAXDATASIZE);
    sprintf(buf, "%s,%s,%d,%f,%f\n", st.getName().c_str(), st.getSymbol().c_str(), quant, cps, cost);
    if (send(new_fd, buf, strlen(buf), 0) == -1)
        perror("limit buy processing");

    pthread_mutex_unlock(&marketlock);
}

// process a sell request from the client
void request_sell(int new_fd, char* buf) {
    pthread_mutex_lock(&marketlock);
    string transaction, symbol;
    int quant;

    transaction = strtok(buf, " \n");
    symbol = strtok(NULL, " \n");
    quant = atoi(strtok(NULL, " \n"));

    Stock& st = mark->getStockBySymbol(symbol);
    double proceeds = st.sellShares(quant);
    double cps = proceeds / quant;

    bzero(buf, MAXDATASIZE);
    sprintf(buf, "%s,%d,%f,%f\n", st.getSymbol().c_str(), quant, cps, proceeds);
    if (send(new_fd, buf, strlen(buf), 0) == -1)
        perror("sell processing");

    pthread_mutex_unlock(&marketlock);
}

// process a limit sell request from the client
void request_limit_sell(int new_fd, char* buf) {
    pthread_mutex_lock(&marketlock);
    string transaction, symbol;
    int quant;
    double limit_price, cps, proceeds = 0.0;

    transaction = strtok(buf, " \n");
    symbol = strtok(NULL, " \n");
    quant = atoi(strtok(NULL, " \n"));
    limit_price = atof(strtok(NULL, " \n"));

    Stock& st = mark->getStockBySymbol(symbol);
    cps = st.getPrice();

    if (cps >= limit_price) {
        proceeds = st.sellShares(quant);
    }

    bzero(buf, MAXDATASIZE);
    sprintf(buf, "%s,%d,%f,%f\n", st.getSymbol().c_str(), quant, cps, proceeds);
    if (send(new_fd, buf, strlen(buf), 0) == -1)
        perror("sell processing");

    pthread_mutex_unlock(&marketlock);
}

// process a request from the client to terminate the connection
void request_exit(int new_fd) {
    if (send(new_fd, "Processing exit request \n", 26, 0) == -1)
        perror("exit processing");

    dayNumber++;
    string filename = "stocks" + to_string(dayNumber) + ".txt";

    pthread_mutex_lock(&marketlock);
    mark->writeStockFile(filename);
    pthread_mutex_unlock(&marketlock);

    close(new_fd);
    pthread_exit((void*)0);
}

// process a request from the administration console for the server
// to perform a clean shutdown
void server_shutdown(int new_fd) {
    printf("in server shutdown process\n");
    if (send(new_fd, "Processing shutdown request \n", 30, 0) == -1)
        perror("shutdown processing");

    dayNumber++;
    string filename = "stocks" + to_string(dayNumber) + ".txt";

    pthread_mutex_lock(&marketlock);
    mark->writeStockFile(filename);
    pthread_mutex_unlock(&marketlock);

    close(new_fd);
    exit(0);
}

