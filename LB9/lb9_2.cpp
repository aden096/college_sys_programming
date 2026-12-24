#include <iostream>
#include <stdexcept>
#include <string>
#include <fstream>
#include "server_log.hpp"
#include "threadpool.h"

LogStatistics process_logs(const std::string &filename);

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        std::cout << "Usage: ./program <log_file_name> <number of logs>\n";
        return -1;
    }
    try
    {
        generate_server_logs(std::stoi(argv[2]), argv[1]);
    }
    catch (const std::invalid_argument &e)
    {
        std::cerr << "Invalid argument: " << e.what() << std::endl;
        return -1;
    }

    auto ls = process_logs(argv[1]);

    std::cout << "Entries: " << ls.entry_count() << " Server errors: " << ls.server_err_count() << " Total response time(ms): " << ls.total_response_time() << std::endl;
    return 0;
}

LogStatistics process_logs(const std::string &filename)
{
    LogStatistics ls;
    std::ifstream file(filename);
    if (!file)
    {
        std::cerr << "Unable to open file";
        return ls;
    }

    std::string entry;
    
    //       0                  1           2              3                4      5   6
    // 76.59.159.193 [2026-12-24T17:44:02] POST /api/v2/recommendations HTTP/2.0" 403 86ms
    while (std::getline(file, entry))
    {
        auto data = parse_log_line(entry, ' ');
        // print_log_entry(data);
        ls.add(data);
    }
    return ls;
}
