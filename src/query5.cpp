#include "query5.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <thread>
#include <mutex>
#include <algorithm>

static std::mutex result_mutex;


static std::vector<std::string> split(const std::string& line) {
    std::vector<std::string> tokens;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, '|')) {
        tokens.push_back(item);
    }
    if (!tokens.empty() && tokens.back().empty()) tokens.pop_back();
    return tokens;
}

// Function to parse command line arguments
bool parseArgs(int argc, char* argv[], std::string& r_name, std::string& start_date, std::string& end_date, int& num_threads, std::string& table_path, std::string& result_path) {
    // TODO: Implement command line argument parsing
    // Example: --r_name ASIA --start_date 1994-01-01 --end_date 1995-01-01 --threads 4 --table_path /path/to/tables --result_path /path/to/results
     for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];

        if (arg == "--r_name") r_name = argv[++i];
        else if (arg == "--start_date") start_date = argv[++i];
        else if (arg == "--end_date") end_date = argv[++i];
        else if (arg == "--threads") num_threads = std::stoi(argv[++i]);
        else if (arg == "--table_path") table_path = argv[++i];
        else if (arg == "--result_path") result_path = argv[++i];
    }

    return !(r_name.empty() || start_date.empty() || end_date.empty()
             || table_path.empty() || result_path.empty() || num_threads <= 0);

    return false;
}

// Function to read TPCH data from the specified paths
bool readTPCHData(const std::string& table_path, std::vector<std::map<std::string, std::string>>& customer_data, std::vector<std::map<std::string, std::string>>& orders_data, std::vector<std::map<std::string, std::string>>& lineitem_data, std::vector<std::map<std::string, std::string>>& supplier_data, std::vector<std::map<std::string, std::string>>& nation_data, std::vector<std::map<std::string, std::string>>& region_data) {
    // TODO: Implement reading TPCH data from files
    struct TableInfo {
        std::string file;
        std::vector<std::map<std::string, std::string>>* container;
        std::vector<std::string> columns;
    };

    std::vector<TableInfo> tables = {
        {table_path + "/customer.tbl", &customer_data, {"c_custkey","c_name","c_address","c_nationkey","c_phone","c_acctbal","c_mktsegment","c_comment"}},
        {table_path + "/orders.tbl", &orders_data, {"o_orderkey","o_custkey","o_orderstatus","o_totalprice","o_orderdate","o_orderpriority","o_clerk","o_shippriority","o_comment"}},
        {table_path + "/lineitem.tbl", &lineitem_data, {"l_orderkey","l_partkey","l_suppkey","l_linenumber","l_quantity","l_extendedprice","l_discount","l_tax","l_returnflag","l_linestatus","l_shipdate","l_commitdate","l_receiptdate","l_shipinstruct","l_shipmode","l_comment"}},
        {table_path + "/supplier.tbl", &supplier_data, {"s_suppkey","s_name","s_address","s_nationkey","s_phone","s_acctbal","s_comment"}},
        {table_path + "/nation.tbl", &nation_data, {"n_nationkey","n_name","n_regionkey","n_comment"}},
        {table_path + "/region.tbl", &region_data, {"r_regionkey","r_name","r_comment"}}
    };

    for (auto &t : tables) {
        std::ifstream infile(t.file);
        if (!infile.is_open()) {
            std::cerr << "Failed to open file: " << t.file << std::endl;
            return false;
        }

        std::string line;
        while (std::getline(infile, line)) {
            auto tokens = split(line);
            if (tokens.size() != t.columns.size()) {
                std::cerr << "Column mismatch in file: " << t.file << std::endl;
                return false;
            }
            std::map<std::string, std::string> row;
            for (size_t i = 0; i < tokens.size(); ++i) {
                row[t.columns[i]] = tokens[i];
            }
            t.container->push_back(row);
        }
        infile.close();
        std::cout << t.container->size() << " rows read from " << t.file << std::endl;
    }

    return true;
}

// Function to execute TPCH Query 5 using multithreading
bool executeQuery5(const std::string& r_name, const std::string& start_date, const std::string& end_date, int num_threads, const std::vector<std::map<std::string, std::string>>& customer_data, const std::vector<std::map<std::string, std::string>>& orders_data, const std::vector<std::map<std::string, std::string>>& lineitem_data, const std::vector<std::map<std::string, std::string>>& supplier_data, const std::vector<std::map<std::string, std::string>>& nation_data, const std::vector<std::map<std::string, std::string>>& region_data, std::map<std::string, double>& results) {
    // TODO: Implement TPCH Query 5 using multithreading
    std::map<std::string, std::string> region_map;
    for (const auto& r : region_data) {
        if (r.at("r_name") == r_name) {
            region_map[r.at("r_regionkey")] = r.at("r_name");
        }
    }

    std::map<std::string, std::string> nation_region;
    std::map<std::string, std::string> nation_name;
    for (const auto& n : nation_data) {
        if (region_map.count(n.at("n_regionkey"))) {
            nation_region[n.at("n_nationkey")] = n.at("n_regionkey");
            nation_name[n.at("n_nationkey")] = n.at("n_name");
        }
    }

     std::map<std::string, std::string> supplier_nation;
    for (const auto& s : supplier_data) {
        supplier_nation[s.at("s_suppkey")] = s.at("s_nationkey");
    }

    // custkey -> nationkey
    std::map<std::string, std::string> customer_nation;
    for (const auto& c : customer_data) {
        customer_nation[c.at("c_custkey")] = c.at("c_nationkey");
    }

    // orderkey -> custkey (date filter)
    std::map<std::string, std::string> order_customer;
    for (const auto& o : orders_data) {
        if (o.at("o_orderdate") >= start_date &&
            o.at("o_orderdate") < end_date) {
            order_customer[o.at("o_orderkey")] = o.at("o_custkey");
        }
    }

    auto worker = [&](size_t start, size_t end) {
        std::map<std::string, double> local_result;

        for (size_t i = start; i < end; i++) {
            const auto& l = lineitem_data[i];

            auto o_it = order_customer.find(l.at("l_orderkey"));
            if (o_it == order_customer.end()) continue;

            auto s_it = supplier_nation.find(l.at("l_suppkey"));
            if (s_it == supplier_nation.end()) continue;

            auto c_it = customer_nation.find(o_it->second);
            if (c_it == customer_nation.end()) continue;

            if (s_it->second != c_it->second) continue;
            if (!nation_region.count(s_it->second)) continue;

            double price = std::stod(l.at("l_extendedprice"));
            double discount = std::stod(l.at("l_discount"));

            local_result[nation_name[s_it->second]] +=
                price * (1.0 - discount);
        }

        std::lock_guard<std::mutex> lock(result_mutex);
        for (const auto& r : local_result) {
            results[r.first] += r.second;
        }
    };

    std::vector<std::thread> threads;
    size_t chunk = lineitem_data.size() / num_threads;

    for (int i = 0; i < num_threads; i++) {
        size_t start = i * chunk;
        size_t end = (i == num_threads - 1)
                         ? lineitem_data.size()
                         : start + chunk;
        threads.emplace_back(worker, start, end);
    }

    for (auto& t : threads) t.join();

    return true;
}

// Function to output results to the specified path
bool outputResults(const std::string& result_path, const std::map<std::string, double>& results) {
    // TODO: Implement outputting results to a file
    std::ofstream out(result_path + "/query5_result.txt");
    if (!out.is_open()) return false;

    for (auto& r : results)
        out << r.first << "|" << r.second << "\n";

    return true;
} 