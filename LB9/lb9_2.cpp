#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "server_log.hpp"
#include "threadpool.hpp"

// Benchmark data struct
struct BenchmarkResult
{
    std::string configuration;
    double time_ms;
    double speedup;
    std::string validation;
};

// Prototypes
void print_log_summary(LogStatistics& ls, size_t);
void print_benchmark_table(const std::vector<BenchmarkResult>& results);
void print_top(const std::vector<std::pair<std::string, int>>& toplist, size_t top_limit);
void start_benchmark(const std::string& filename);

LogStatistics process_logs(const std::string& batch);
LogStatistics process_logs_with_stream(std::istream& is);
LogStatistics multiple_threads(const std::string& filename, int thread_num);
LogStatistics single_thread(const std::string& filename);

std::vector<std::pair<std::string, int>> get_top_freq(const std::unordered_map<std::string, int>&, size_t);
std::vector<std::string> make_log_batches(const std::string &filename, int batch_size);

int main(int argc, char *argv[])
{    
    // Arguments processing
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
    catch (const std::out_of_range &e)
    {
        std::cerr << "Argument out of range: " << e.what() << std::endl;
        return -1;
    }

    std::cout << "Generated " << argv[2] << " log entries into " << argv[1] << "\n\n";

    start_benchmark(argv[1]);
    return 0;
}

// Start point of benchmarking
void start_benchmark(const std::string& filename)
{
    std::vector<BenchmarkResult> results;

    // Single thread benchmark
    auto start = std::chrono::steady_clock::now();
    LogStatistics single_ls = single_thread(filename);
    auto end = std::chrono::steady_clock::now();
    double single_time_ms = std::chrono::duration<double, std::milli>(end - start).count();

    results.push_back({"Single-thread (1)", single_time_ms, 1.0, "Baseline"});

    // Thread benchmarking
    const std::vector<int> thread_configs = {2, 4, 12};
    for (int threads : thread_configs)
    {
        start = std::chrono::steady_clock::now();
        LogStatistics multi_ls = multiple_threads(filename, threads);
        end = std::chrono::steady_clock::now();
        double time_ms = std::chrono::duration<double, std::milli>(end - start).count();

        // Speed up calculation and validation mark
        double speedup = (time_ms > 0.0) ? (single_time_ms / time_ms) : 0.0;
        std::string validation;
        
        if (multi_ls.entry_count() != single_ls.entry_count() || multi_ls.get_checksum() != single_ls.get_checksum())
            validation = "Mismatch";
        else if (time_ms < single_time_ms) validation = "Faster";
        else validation = "Not faster";

        results.push_back({
            "Multi-thread (" + std::to_string(threads) + ")",
            time_ms,
            speedup,
            validation
        });
    }

    // Printing results
    print_log_summary(single_ls, 3);
    std::cout << '\n';
    print_benchmark_table(results);
}

// Single thread analysis
LogStatistics single_thread(const std::string& filename)
{
    std::ifstream file(filename);
    if (!file)
    {
        std::cerr << "Unable to open file: " << filename << std::endl;
        return LogStatistics{};
    }
    return process_logs_with_stream(file);
}

// Multiple thread analysis
LogStatistics multiple_threads(const std::string& filename, int thread_num)
{
    ThreadPool pool(thread_num);
    std::vector<std::future<LogStatistics>> futures;
    
    // Form batches for task
    auto batches = make_log_batches(filename, 5000);
    futures.reserve(batches.size());
    for (auto& b : batches)
        futures.push_back(pool.submit(process_logs, std::move(b)));

    pool.shutdown();

    // Merging results from all threads 
    LogStatistics ls;
    for (size_t i = 0; i < futures.size(); i++)
    {
        ls.merge(futures[i].get());
    }
    return ls;
}

// Divide file into batches
std::vector<std::string> make_log_batches(const std::string &filename, int batch_size)
{
    // Batches vector
    std::vector<std::string> batches;
    std::ifstream file(filename);
    if (!file)
    {
        std::cerr << "Unable to open file: " << filename << std::endl;
        return batches;
    }

    // Writing lines to buffer and batch forming
    std::string buffer;
    while (file)
    {
        std::string btch;
        for (int i = 0; i < batch_size && std::getline(file, buffer); i++)
        {
            btch += buffer;
            btch += '\n';
        }
        if (!btch.empty())
            batches.push_back(std::move(btch));
    }
    return batches;
}

// Thread task - batch processing
LogStatistics process_logs(const std::string &batch)
{
    LogStatistics ls;

    std::stringstream sstr(batch);  // Stringstream from batch
    std::string entry;              // Entry buffer
    std::hash<std::string> h;       // Hash entry

    while (std::getline(sstr, entry))
    {
        // Parsing log entry into LogEntry object
        auto data = parse_log_line(entry, ' ');
        ls.add(data, h(entry));
    }
    return ls;
}

// Reads from stream object (idk why it exists)
LogStatistics process_logs_with_stream(std::istream& is)
{    
    LogStatistics ls;
    std::string entry;
    std::hash<std::string> h;

    while (std::getline(is, entry))
    {
        auto data = parse_log_line(entry, ' ');
        ls.add(data, h(entry));
    }
    return ls;
}

// Getting top-sorted vector from frequency table
std::vector<std::pair<std::string, int>> get_top_freq(const std::unordered_map<std::string, int>& freq_t, size_t limit)
{
    // Convert unordered map into ordered pairs vector
    std::vector<std::pair<std::string, int>> top_t(freq_t.begin(), freq_t.end());

    // If map has less buckets than limit variable 
    size_t top_limit = std::min<size_t>(limit, top_t.size());

    // Sorting by pair.second
    std::partial_sort(top_t.begin(), top_t.begin() + top_limit, top_t.end(),
                      [](const auto& a, const auto& b)
                      {
                          return a.second != b.second ? a.second > b.second : a.first < b.first;
                      });
    return top_t;
}

// Printing top list
void print_top(const std::vector<std::pair<std::string, int>>& toplist, size_t top_limit)
{
    // Get correct limit
    top_limit = std::min<size_t>(top_limit, toplist.size());
    
    // If there is nothing to print out
    if (top_limit == 0)
        std::cout << "  (none)\n";
    else
    {
        for (size_t i = 0; i < top_limit; ++i)
        {
            std::cout << "  " << (i + 1) << ". " << toplist[i].first
                      << " (" << toplist[i].second << ")\n";
        }
    }
}

// Printing analysis summary
void print_log_summary(LogStatistics& ls, size_t top_limit)
{
    // Saved it as variable becouse it used here multiple times
    uint entries = ls.entry_count();    
    
    // Calculating average response time with 0 case processing
    double avg_time_ms = entries > 0
                             ? static_cast<double>(ls.total_response_time()) / entries
                             : 0.0;
    
    auto top_ips = get_top_freq(ls.get_ip_freq(), top_limit);
    auto top_urls = get_top_freq(ls.get_url_freq(), top_limit);

    // Output
    std::cout << "=== Log Statistics Summary ===\n";
    std::cout << "Log entry count     : " << ls.entry_count() << '\n';
    std::cout << "Server-side errors  : " << ls.server_err_count() << '\n';
    std::cout << std::fixed << std::setprecision(2)
              << "Average answer time : " << avg_time_ms << " ms\n";
    std::cout << "Calculated checksum : " << ls.get_checksum() << '\n';

    std::cout << "Top-3 IP addresses by frequency:\n";
    print_top(top_ips, top_limit);

    std::cout << "Top-3 URLs by frequency:\n";
    print_top(top_urls, top_limit);
}

// Print formated benchmark summary
void print_benchmark_table(const std::vector<BenchmarkResult>& results)
{
    std::cout << "=== Benchmark: Single-thread vs Multi-thread ===\n";
    std::cout << std::left
              << std::setw(22) << "thread_configuration"
              << std::right
              << std::setw(12) << "time(ms)"
              << std::setw(12) << "speedup"
              << "  "
              << std::left
              << std::setw(14) << "validation" << '\n';
    std::cout << std::string(62, '-') << '\n';

    for (const auto& r : results)
    {
        std::ostringstream speedup_ss;
        speedup_ss << std::fixed << std::setprecision(2) << r.speedup << 'x';

        std::cout << std::left
                  << std::setw(22) << r.configuration
                  << std::right
                  << std::setw(12) << std::fixed << std::setprecision(2) << r.time_ms
                  << std::setw(12) << speedup_ss.str()
                  << "  "
                  << std::left
                  << std::setw(14) << r.validation << '\n';
    }
}