#ifndef MARKET_H
#define MARKET_H
#include <string>
#include <string.h>
#include <map>
#include <iostream>
#include <fstream>
#include "Stock.h"

using namespace std;

/*
 * class Market encapsulates a simulated stock market
 * using a map from stock symbols to Stock objects 
 * Starting stock info is read from a file by the constructor.
 * 
 */  
class Market {

friend ostream& operator<<(ostream& os, Market m);

public:
	Market();
	Market(string fname);

	void addStock(Stock s);
	void removeStock(string sym);

	Stock & getStockBySymbol(string sym);
	double getPriceBySymbol(string sym);

	string getStocks();
	double getValueOfMarket();

	void showStock(string sym);
	void showStocks();

	void writeStockFile(string filename);
	

private:
	map <string, Stock> StockMap;
	string marketname;
};

#endif

