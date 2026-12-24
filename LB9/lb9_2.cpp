#include <iostream>
#include <stdexcept>
#include <string>
#include <fstream>
#include <sstream>
#include "server_log.hpp"
#include "threadpool.hpp"
#include <bits/stdc++.h>

LogStatistics process_logs(const std::string&filename);
LogStatistics process_logs_with_stream(std::istream& is);
std::vector<std::string> make_log_batches(const std::string &filename, int batch_size);
void quick_summary(LogStatistics& ls);
LogStatistics multiple_threads(const std::string& filename, int thread_num);
LogStatistics main_thread(const std::string filename);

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

    // ThreadPool pool;
    // std::vector<std::future<LogStatistics>> futures;
    // auto batches = make_log_batches(argv[1], 5000);
    // for (auto b : batches)
    //     futures.push_back(pool.submit(process_logs, b));

    // pool.shutdown();

    // LogStatistics ls;
    // for (int i = 0; i < futures.size(); i++)
    // {
    //     ls.merge(futures[i].get());
    //     // auto l = futures[i].get();
    //     // std::cout << "Entries: " << l.entry_count() << " Server errors: " << l.server_err_count() << " Total response time(ms): " << l.total_response_time() << std::endl;
    // }
    // std::cout << "Entries: " << ls.entry_count() << " Server errors: " << ls.server_err_count() << " Total response time(ms): " << ls.total_response_time() << " Checksum: " << ls.get_checksum() <<std::endl;
    main_thread(argv[1]);
    multiple_threads(argv[1], 2);
    multiple_threads(argv[1], 4);
    multiple_threads(argv[1], 6);
    return 0;
}

LogStatistics main_thread(const std::string filename)
{
    std::ifstream file(filename);
    LogStatistics ls = process_logs_with_stream(file);
    
    quick_summary(ls);
    return ls;
}

LogStatistics multiple_threads(const std::string& filename, int thread_num)
{
    ThreadPool pool(thread_num);
    std::vector<std::future<LogStatistics>> futures;
    auto batches = make_log_batches(filename, 5000);
    for (auto b : batches)
        futures.push_back(pool.submit(process_logs, b));

    pool.shutdown();

    LogStatistics ls;
    for (int i = 0; i < futures.size(); i++)
    {
        ls.merge(futures[i].get());
    }
    quick_summary(ls);
    return ls;
}

std::vector<std::string> make_log_batches(const std::string &filename, int batch_size)
{
    std::vector<std::string> batches;
    std::ifstream file(filename);
    if (!file)
    {
        std::cerr << "Unable to open file";
        return batches;
    }

    std::string buffer;
    while(!file.eof())
    {
        std::string b;
        for (int i = 0; i < batch_size and std::getline(file, buffer); i++)
            b += buffer + "\n";
        batches.push_back(b);
    }
    return batches;
}

LogStatistics process_logs(const std::string &batch)
{
    LogStatistics ls;
    std::stringstream sstr(batch);   
    std::string entry;
    std::hash<std::string> h;

    //       0                  1           2              3                4      5   6
    // 76.59.159.193 [2026-12-24T17:44:02] POST /api/v2/recommendations HTTP/2.0" 403 86ms
    while (std::getline(sstr, entry))
    {
        auto data = parse_log_line(entry, ' ');
        ls.add(data, h(entry));
    }
    return ls;
}

LogStatistics process_logs_with_stream(std::istream& is)
{    
    LogStatistics ls;
    std::string entry;
    std::hash<std::string> h;

    //       0                  1           2              3                4      5   6
    // 76.59.159.193 [2026-12-24T17:44:02] POST /api/v2/recommendations HTTP/2.0" 403 86ms
    while (std::getline(is, entry))
    {
        auto data = parse_log_line(entry, ' ');
        ls.add(data, h(entry));
    }
    return ls;
}

void quick_summary(LogStatistics& ls)
{
    std::cout << "Entries: " << ls.entry_count() << " Server errors: " << ls.server_err_count() << " Total response time(ms): " << ls.total_response_time() << " Checksum: " << ls.get_checksum() <<std::endl;
}