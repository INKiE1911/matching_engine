# Limit Order Book (LOB) Matching Engine

A high-performance C++ implementation of a financial exchange matching engine. This system utilizes a Price-Time Priority algorithm to match buy and sell orders in a simulated trading environment.

## Technical Architecture

The engine is designed around core exchange principles, emphasizing efficient data retrieval and state persistence.

### Data Structures and Logic
* **Price-Time Priority:** Orders are matched based on the best price first. Within the same price level, orders are prioritized by their arrival timestamp (FIFO).
* **Order Nesting:** Utilizes `std::map` to organize price levels, providing O(log n) lookup and insertion times, ensuring the book remains sorted.
* **Efficient Matching:** Employs `std::queue` within each price level to maintain strict time priority for incoming orders.
* **Trader State Management:** Tracks individual trader balances and asset holdings, updating them atomically upon trade execution.

### Key Features
* **Full Trade Life Cycle:** Handles order entry, matching, and trade execution.
* **Persistent Logging:** Includes a state-dumping mechanism that persists the entire trade history to a CSV format upon system shutdown, ensuring data integrity for post-trade analysis.
* **Memory Optimization:** Uses C++ initializer lists for Trade and Order entities to avoid unnecessary default construction overhead.

## Repository Structure

* `matching_engine.cpp`: The primary source code containing the LOB logic, matching algorithms, and trade logging systems.
* `trade_history.csv`: A sample output file demonstrating the persistence of executed trades.

## Building and Running

To compile the engine using the GCC compiler:

```bash
g++ -O3 matching_engine.cpp -o matching_engine
./matching_engine

Future Roadmap
Implementation of a FIX (Financial Information eXchange) protocol parser.

Transition to a multi-threaded architecture with lock-free queues to minimize latency.

Integration of a WebSocket frontend for real-time order book visualization.

Technical Contact
Amartya Gawali B.Tech Engineering Physics,ep23bt010@iitdh.ac.in, IIT Dharwad