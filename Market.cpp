#include "Market.h"

using namespace std;


Market::Market(){};

Market::Market(string fname){
	FILE *input;
   char *line = NULL;
   size_t len = 0;
   ssize_t nread;

   char *name;
   char *sym;
   double price;
   int quantity;

	/* save file name to Market object */
	this->marketname = fname;

	/* open file of stock info */
   input = fopen(fname.c_str(), "r");
   if (input == NULL) {
      perror("fopen");
      exit(1);
   }

   /* while the file is not empty */
   while ((nread = getline(&line, &len, input)) != -1) {
      sym = strtok(line, ",\n");
      while (sym != NULL){
         name = strtok(NULL, ",\n");
         price = atof(strtok(NULL, ",\n"));
         quantity = atoi(strtok(NULL, ",\n"));
         Stock *s = new Stock(name, sym, quantity, price);
         StockMap.insert(pair<string, Stock>(sym, *s));
         sym = strtok(NULL, ",\n");
      }
   }
   fclose(input);
};


void Market::addStock(Stock s){
	StockMap.insert(pair <string, Stock> (s.getSymbol(), s));
	return;
};

void Market::removeStock(string sym){
	StockMap.erase(sym);
	return;
};

Stock & Market::getStockBySymbol(string sym){
 	map <string, Stock>::iterator it;
   it = StockMap.find(sym.c_str());
	return it->second;
};

double Market::getPriceBySymbol(string sym){
 	map <string, Stock>::iterator it;
   it = StockMap.find(sym.c_str());
	return it->second.getPrice();
};

string Market::getStocks(){
	string response;
	map <string, Stock>::iterator it;
   for (it = StockMap.begin(); it != StockMap.end(); ++it){
      response.append(it->second.getString());
   }
    return response;
}

double Market::getValueOfMarket(){
	double total = 0.0;

	map <string, Stock>::iterator it;
   for (it = StockMap.begin(); it != StockMap.end(); ++it){
      total += it->second.getPrice() * it->second.getNumShares();
   }
	return total;
};

void Market::showStock(string sym){
 	map <string, Stock>::iterator it;
   it = StockMap.find(sym.c_str());
	cout << it->second << endl;
};

void Market::showStocks(){
	map <string, Stock>::iterator it;
   for (it = StockMap.begin(); it != StockMap.end(); ++it){
		cout << it->second << endl;
	}
};

ostream& operator<<(ostream& os, Market m){
	map <string, Stock>::iterator it;
   for (it = m.StockMap.begin(); it != m.StockMap.end(); ++it){
		os << it->second << endl;
	}
	return os;	
};



void Market::writeStockFile(string filename){

	cout << "writeStockFile: fname is " << filename << endl;

	// create an output file stream
   ofstream outfile(filename, ios::out);

   // check that we can open it
   if (!outfile){
        cerr << "Could not open file " << filename << endl;
        exit(EXIT_FAILURE);
   }
	
	map <string, Stock>::iterator it;
   for (it = StockMap.begin(); it != StockMap.end(); ++it){
		outfile << it->second.getSymbol() << ","
				  << it->second.getName() << ","
				  << it->second.getPrice() << ","
				  << it->second.getNumShares() << endl;
	}

   outfile.close();
}
