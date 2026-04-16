#include <iostream>
#include <queue>
#include <map>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>


using namespace std;
// order entity 
struct Order {
    int order_id;
    int trader_id;       //Who placed this order?
    bool is_buy; // true for buy, false for sell
    double price;
    int quantity;
    long long timestamp; // for time priority
    string ticker; // ADD THIS — what asset is being traded
};

class Trade{
public:
    int trade_id;
    int buyer_id;
    int seller_id;
    double price;
    int quantity;
    long long timestamp; // when the trade was executed
    // Constructor — initializer list is faster than assignment inside body
    // It constructs members directly instead of default-constructing then assigning
    Trade(int tid, int bid, int sid, double p, int q, long long t)
        : trade_id(tid), buyer_id(bid), seller_id(sid),
          price(p), quantity(q), timestamp(t) {}
    // const — this method promises not to modify any member variables
    void print() const {
        cout << "[TRADE #" << trade_id << "] "
             << quantity << " units @ $" << price
             << " | Buyer: " << buyer_id
             << " | Seller: " << seller_id << "\n";
    }
};

// ==========================================
// Portfolio — tracks one trader's holdings and P&L
// ==========================================
class Portfolio {
public:
    int trader_id;
    double cash_balance;

    // ticker → quantity owned
    map<string, int> holdings;

    // ticker → weighted average purchase price
    map<string, double> avg_buy_price;

    // profit locked in from completed sells
    double realized_pnl = 0.0;

    // Constructor
    Portfolio(int id, double cash)
        : trader_id(id), cash_balance(cash) {}
            // Give a trader initial holdings before trading begins
        // Models the fact that sellers must own shares before selling
        void seed_holding(const string& ticker, int qty, double avg_price) {
            holdings[ticker] = qty;
            avg_buy_price[ticker] = avg_price;
        }
    // Called when this trader's buy order gets matched
    void buy(const string& ticker, int qty, double price) {

        // Recalculate weighted average price
        // Formula: new_avg = (old_holdings * old_avg + new_qty * new_price) / total_qty
        double old_avg = avg_buy_price[ticker]; // 0.0 if first purchase
        int old_qty = holdings[ticker];         // 0 if first purchase

        holdings[ticker] += qty;
        avg_buy_price[ticker] = ((old_qty * old_avg) + (qty * price))
                                / holdings[ticker];

        // Deduct cash spent
        cash_balance -= qty * price;

        cout << "[PORTFOLIO] Trader #" << trader_id
             << " bought " << qty << " " << ticker
             << " @ $" << price
             << " | Avg cost: $" << avg_buy_price[ticker]
             << " | Cash left: $" << cash_balance << "\n";
    }

    // Called when this trader's sell order gets matched
    void sell(const string& ticker, int qty, double price) {

        // P&L on this trade = (sell price - avg buy price) * qty
        double pnl = (price - avg_buy_price[ticker]) * qty;
        realized_pnl += pnl;

        holdings[ticker] -= qty;

        // Add cash received from sale
        cash_balance += qty * price;

        cout << "[PORTFOLIO] Trader #" << trader_id
             << " sold " << qty << " " << ticker
             << " @ $" << price
             << " | Trade P&L: $" << pnl
             << " | Total Realized P&L: $" << realized_pnl << "\n";
    }

    // Print full portfolio snapshot
    void print() const {
        cout << "\n===== PORTFOLIO: Trader #" << trader_id << " =====\n";
        cout << "Cash Balance : $" << cash_balance << "\n";
        cout << "Realized P&L : $" << realized_pnl << "\n";
        cout << "Holdings:\n";
        if (holdings.empty()) {
            cout << "  (none)\n";
        }
        // const ref — no copying
        for (const auto& [ticker, qty] : holdings) {
            cout << "  " << ticker
                 << " → " << qty << " units"
                 << " | Avg cost: $" << avg_buy_price.at(ticker) << "\n";
        }
        cout << "==========================================\n";
    }
};


class orderBook {
private:
    // bids (buys) - sorted highest price first 
    map<double, queue<Order>, greater<double>> bids;
    // asks (sells) - sorted lowest price first
    map<double, queue<Order>> asks;
    // Persistent log of every executed trade this session
    vector<Trade> trade_log;

    // Auto-incrementing ID for each new trade
    int next_trade_id = 1;
    // trader_id → pointer to their portfolio
    // pointer because we want to modify the actual portfolio, not a copy
    map<int, Portfolio*> portfolios; // ADD THIS
public:
    //core engine function
    // Registers a trader's portfolio with the exchange
    // Raw pointer is fine here — portfolio lifetime is managed in main()
    void register_portfolio(Portfolio* p) {
    portfolios[p->trader_id] = p;
    }
    void add_order(Order new_order);
    void match();
    void print_trade_log() const {
    cout << "\n========== TRADE LOG ==========\n";

    // const ref — avoids copying each Trade object just to print it
    for (const Trade& t : trade_log) t.print();
    
    if (trade_log.empty()) cout << "No trades executed.\n";
    cout << "================================\n";
    }
// Visualizes the current state of the order book
    void print_book() const {
        cout << "\n============= LOB =============\n";
        cout << "         ASKS (Sellers)        \n";
        
        // Reverse iterate asks to show highest ask at the top, lowest (best) ask at the bottom
        for (auto it = asks.rbegin(); it != asks.rend(); ++it) { 
            cout << "  $" << it->first << " | " << it->second.size() 
                 << " order(s) | Front Qty: " << it->second.front().quantity << "\n";
        }
        
        cout << "-------------------------------\n";
        cout << "         BIDS (Buyers)         \n";
        
        // Bids are already sorted highest to lowest, so we iterate normally
        for (auto it = bids.begin(); it != bids.end(); ++it) {
            cout << "  $" << it->first << " | " << it->second.size() 
                 << " order(s) | Front Qty: " << it->second.front().quantity << "\n";
        }
        cout << "===============================\n\n";
    }
    // const because saving doesn't change the engine's state
    void save_trades_to_csv(const string& filename) const; 
    // Modifies state by loading old trades into memory
    void load_trades_from_csv(const string& filename);
};
void orderBook::add_order(Order new_order) {
    // Just like a Python dictionary, if the key (price) doesn't exist, C++ creates it.
    // If it does exist, we just push the order to the back of the queue.
    if (new_order.is_buy) {
        bids[new_order.price].push(new_order);
    } else {
        asks[new_order.price].push(new_order);
    }
    match(); // Try to match immediately after adding a new order
    
};
void orderBook::match(){
    //keep matching as long as both side have orders
    while (!bids.empty() && !asks.empty()){
        //bids is sorted highest price first, asks is sorted lowest price first
        // so .begin() always gives us the best price on each side — O(1)
        auto best_bid_iter = bids.begin();
        auto best_ask_iter = asks.begin();

        //->first gets the key of map entry , which is price
        double best_bid_price = best_bid_iter->first;
        double best_ask_price = best_ask_iter->first;
        // Core exchange rule: trade only happens when buyer meets seller's price
        // If spread is open, no match possible — wait for new orders
        if (best_bid_price < best_ask_price) {
            break; // No match possible
        }
        // ->second gets the value (the queue). & makes these references, not copies
        // Without &, we'd modify a copy and the real book would stay unchanged
        queue<Order>& bid_queue = best_bid_iter->second;
        queue<Order>& ask_queue = best_ask_iter->second;
        // .front() peeks at the earliest-arriving order at this price level
        // & again — we need to actually reduce this order's quantity, not a copy's
        Order& top_bid = bid_queue.front();
        Order& top_ask = ask_queue.front();
        // Trade volume is bottlenecked by whoever wants less
        int trade_qty = min(top_bid.quantity, top_ask.quantity);
        // Build a Trade record and push it to the log
        // Build a Trade record and push it to the log
        Trade t(next_trade_id++, top_bid.order_id, top_ask.order_id,
                best_ask_price, trade_qty, top_bid.timestamp);
        t.print();
        trade_log.push_back(t);

        // Auto-update portfolios if registered with the exchange
        // count() checks if key exists in map — avoids creating empty entries
        if (portfolios.count(top_bid.trader_id)) {
            portfolios[top_bid.trader_id]->buy(top_bid.ticker, trade_qty, best_ask_price);
        }
        if (portfolios.count(top_ask.trader_id)) {
            portfolios[top_ask.trader_id]->sell(top_ask.ticker, trade_qty, best_ask_price);
        }

        // Deduct filled volume — modifies actual orders in map via references
        top_bid.quantity -= trade_qty;
        top_ask.quantity -= trade_qty;
        // Only remove an order from the queue if it's completely filled
        // Partial fills stay at the front, waiting for the next match
        if (top_bid.quantity == 0) bid_queue.pop();
        if (top_ask.quantity == 0) ask_queue.pop();
        
        // If a price level has no orders left, erase it from the map
        // Passing the iterator is O(1) — faster than passing the key which needs a lookup
        if (bid_queue.empty()) bids.erase(best_bid_iter);
        if (ask_queue.empty()) asks.erase(best_ask_iter);
    }

    };
    // ==========================================
// File I/O: State Persistence Methods
// ==========================================

void orderBook::save_trades_to_csv(const string& filename) const {
    // ios::out tells C++ to open the file for writing (will overwrite existing file)
    ofstream file(filename, ios::out); 
    
    if (!file.is_open()) {
        cout << "[ERROR] Could not open " << filename << " for saving.\n";
        return;
    }
    
    // Write the CSV Header row
    file << "TradeID,BuyerID,SellerID,Price,Quantity,Timestamp\n";
    
    // Iterate through the persistent log and write each trade as a comma-separated line
    for (const Trade& t : trade_log) {
        file << t.trade_id << "," 
             << t.buyer_id << "," 
             << t.seller_id << ","
             << t.price << "," 
             << t.quantity << "," 
             << t.timestamp << "\n";
    }
    
    file.close(); // Always close file streams to free up OS resources
    cout << ">>> System State Saved: " << trade_log.size() << " trades written to " << filename << "\n";
}

void orderBook::load_trades_from_csv(const string& filename) {
    // ifstream opens the file strictly for reading
    ifstream file(filename); 
    
    if (!file.is_open()) {
        cout << "--- No existing trade log found at " << filename << ". Starting fresh. ---\n";
        return;
    }

    string line, word;
    getline(file, line); // Read and discard the first line (the Header row)

    int loaded_count = 0;
    int max_id = 0;

    // Read the file line-by-line until the end
    while (getline(file, line)) {
        stringstream ss(line); // Convert the string line into a stream for easy parsing
        string temp;
        int tid, bid, sid, qty;
        double p;
        long long ts;

        // Parse the comma-separated values one by one
        getline(ss, temp, ','); tid = stoi(temp);  // string to int
        getline(ss, temp, ','); bid = stoi(temp);
        getline(ss, temp, ','); sid = stoi(temp);
        getline(ss, temp, ','); p = stod(temp);    // string to double
        getline(ss, temp, ','); qty = stoi(temp);
        getline(ss, temp, ','); ts = stoll(temp);  // string to long long

        // Push the historical trade back into the engine's memory
        trade_log.push_back(Trade(tid, bid, sid, p, qty, ts));
        
        // CRITICAL: We must track the highest Trade ID loaded. 
        // If we don't, the engine will start assigning ID #1 to new trades, causing Primary Key collisions.
        if (tid > max_id) max_id = tid; 
        loaded_count++;
    }
    file.close();

    // Fast-forward the engine's internal ID counter so new trades pick up where the history left off
    if (max_id > 0) next_trade_id = max_id + 1; 

    cout << "--- System State Restored: " << loaded_count << " historical trades loaded. ---\n";
}
int main() {
    orderBook lob;
    long long time_now = 1;
    int next_order_id = 1;

    // ==========================================
    // THE LOAD: Restore State on Startup
    // ==========================================
    // Before the exchange even opens for trading, we read the hard drive.
    // If trade_history.csv exists, it populates the trade_log vector and 
    // fast-forwards the next_trade_id so we don't overwrite old data.
    cout << "Booting Siemens Exchange Engine...\n";
    lob.load_trades_from_csv("trade_history.csv");

    // Create a couple of traders
    Portfolio trader1(1, 10000.0);
    Portfolio trader2(2, 10000.0);
    trader1.seed_holding("AAPL", 50, 140.00); // Give Trader 1 some inventory to sell

    lob.register_portfolio(&trader1);
    lob.register_portfolio(&trader2);

    int choice;
    while (true) {
        cout << "\n---Exchange CLI ---\n";
        cout << "1. Place Order\n";
        cout << "2. View Order Book\n";
        cout << "3. View Portfolios\n";
        cout << "4. View Trade Log\n";
        cout << "5. Exit\n";
        cout << "Enter choice: ";
        
        if (!(cin >> choice)) {
            cout << "Invalid input. Exiting.\n";
            break;
        }

        if (choice == 1) {
            int t_id, qty;
            double price;
            char side;
            
            cout << "Trader ID (1 or 2): ";
            cin >> t_id;
            cout << "Buy or Sell (b/s): ";
            cin >> side;
            cout << "Price: $";
            cin >> price;
            cout << "Quantity: ";
            cin >> qty;

            bool is_buy = (side == 'b' || side == 'B');
            
            // Construct and add the order dynamically
            Order new_order = {next_order_id++, t_id, is_buy, price, qty, time_now++, "AAPL"};
            lob.add_order(new_order);
            
        } else if (choice == 2) {
            lob.print_book();
        } else if (choice == 3) {
            trader1.print();
            trader2.print();
        } else if (choice == 4) {
            lob.print_trade_log();
        } else if (choice == 5) {
            cout << "Shutting down exchange engine...\n";
            
            // ==========================================
            // THE SAVE: Persist State on Shutdown
            // ==========================================
            // Right before the while loop breaks and the program dies, 
            // we dump the entire memory of trade_log into the CSV file.
            lob.save_trades_to_csv("trade_history.csv"); 
            break;
            
        } else {
            cout << "Invalid choice.\n";
        }
    }

    return 0;
}