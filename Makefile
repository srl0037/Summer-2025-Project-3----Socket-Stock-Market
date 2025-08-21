all:	stock_client admin_console stock_server

#st_stock_server:	st_stock_server.cpp Stock.h Stock.cpp Market.h Market.cpp
#	g++ -ggdb -o st_stock_server st_stock_server.cpp Stock.cpp Market.cpp 

stock_client:	stock_client.cpp Stock.h Stock.cpp Account.h Account.cpp 
	g++ -Wall -o stock_client stock_client.cpp Stock.cpp Account.cpp -lnsl

admin_console:	admin_console.cpp Stock.h Stock.cpp Account.h Account.cpp 
	g++ -Wall -o admin_console admin_console.cpp Stock.cpp Account.cpp -lnsl

stock_server:	stock_server.cpp Stock.h Stock.cpp Market.h Market.cpp 
	g++ -Wall -pthread -o stock_server stock_server.cpp Stock.cpp Market.cpp 

clean:
	rm stock_client admin_console stock_server



