#include <string>
#include <unordered_map>
#include <random>
#include <fstream>
#include <array>
#include <chrono>
#include <format>
#include <iomanip>

// Log entry struct
struct LogEntry
{
    std::string ip;
    std::string timestamp;
    std::string method;
    std::string url;
    std::string protocol;
    int status_code = 0;
    int response_time_ms = 0;
};

// Class that represent log statistic data
class LogStatistics
{
private:
    uint entry_counter = 0;
    uint serr_counter = 0;
    uint total_response_t = 0;
    std::unordered_map<std::string, int> ip_table;
    std::unordered_map<std::string, int> url_table;
    size_t checksum = 0;

public:
    
    // Adding new entry
    void add(LogEntry entry, size_t h)
    {
        entry_counter++;
        if (entry.status_code >= 500)
            serr_counter++;
        total_response_t += entry.response_time_ms;
        ip_table[entry.ip] += 1;
        url_table[entry.url] += 1;
        
        // Combining hashes
        checksum ^= h;  
    }

    uint entry_count() { return entry_counter; }            // Get entry count
    uint server_err_count() { return serr_counter; }        // Get server error count
    uint total_response_time() { return total_response_t; } // Get total response time
    size_t get_checksum() {return checksum; }               // Get checksum of statistics data

    std::unordered_map<std::string, int> get_ip_freq() { return ip_table; }     // Get IP frequency table
    std::unordered_map<std::string, int> get_url_freq() { return url_table; }   // Get URL frequency table

    // Caluculate server average response time
    double get_avg_response_time()
    {
        if (entry_counter == 0) return 0.0;
        return (double) total_response_t / entry_counter;
    }

    // Merging current statistics obj with other one
    void merge(LogStatistics other)
    {
        this->entry_counter += other.entry_counter;
        this->serr_counter += other.serr_counter;
        this->total_response_t += other.total_response_t;

        // Merging tables
        this->ip_table.merge(other.ip_table);
        this->url_table.merge(other.url_table);

        for (auto k : other.ip_table)
        {
            this->ip_table[k.first] += k.second;
        }
        for (auto k : other.url_table)
        {
            this->url_table[k.first] += k.second;
        }

        // Combine checksums
        this->checksum ^= other.checksum;
    }

    /*
    // Merge two statistics obj and return new one(idk works it or not btw)
    static LogStatistics merge(LogStatistics &source, LogStatistics &other)
    {
        LogStatistics merged;
        merged.entry_counter = other.entry_counter + source.entry_counter;
        merged.serr_counter = other.serr_counter + source.serr_counter;
        merged.total_response_t = other.total_response_t + source.total_response_t;

        // Table merging
        merged.ip_table = source.ip_table;
        merged.url_table = source.url_table;

        for (auto k : other.ip_table)
        {
            merged.ip_table[k.first] += k.second;
        }
        for (auto k : other.url_table)
        {
            merged.url_table[k.first] += k.second;
        }

        merged.checksum = source.checksum;
        merged.checksum ^= other.checksum;
        return merged;
    }
*/
    
    // == operator overloading
    constexpr bool operator== (const LogStatistics& other) const
    {
        return  (entry_counter == other.entry_counter) and
                (serr_counter == other.serr_counter) and
                (total_response_t == other.total_response_t) and
                (ip_table == other.ip_table) and
                (url_table == other.url_table) and
                (checksum == other.checksum);
    }
};

// Generating sample log file
void generate_server_logs(std::size_t request_count, const std::string &filename)
{
    std::ofstream out(filename);
    if (!out.is_open())
    {
        throw std::runtime_error("File open failed: " + filename);
    }

    // Randomization (found on stackoverflow btw)
    std::random_device rd;
    std::mt19937 gen(rd());

    // IPv4 distributions
    std::uniform_int_distribution<int> ip_edge(1, 254);
    std::uniform_int_distribution<int> ip_mid(0, 255);

    // Variants of 
    const std::array<std::string, 2> methods = {"GET", "POST"};
    const std::array<std::string, 3> protocols = {"HTTP/1.0", "HTTP/1.1", "HTTP/2.0"};
    const std::array<std::string, 2> api_versions = {"v1", "v2"};
    const std::array<std::string, 12> resources = {
        "products", "login", "recommendations", "users",
        "orders", "cart", "checkout", "reviews",
        "search", "profile", "payments", "notifications"};

    const std::array<int, 10> status_codes = {200, 201, 204, 301, 400, 401, 403, 404, 500, 503};

    // Distributions for picked variants
    std::uniform_int_distribution<std::size_t> method_dist(0, methods.size() - 1);
    std::uniform_int_distribution<std::size_t> proto_dist(0, protocols.size() - 1);
    std::uniform_int_distribution<std::size_t> ver_dist(0, api_versions.size() - 1);
    std::uniform_int_distribution<std::size_t> res_dist(0, resources.size() - 1);
    std::uniform_int_distribution<std::size_t> code_dist(0, status_codes.size() - 1);
    std::uniform_int_distribution<std::size_t> duration_dist(0, 1500); // Response time in ms

    auto now = std::chrono::system_clock::now();

    for (std::size_t i = 0; i < request_count; ++i)
    {
        // Random ip generate
        std::string ip = std::to_string(ip_edge(gen)) + "." +
                         std::to_string(ip_mid(gen)) + "." +
                         std::to_string(ip_mid(gen)) + "." +
                         std::to_string(ip_edge(gen));

        // Method, URL and HTTP-protocol
        const std::string &method = methods[method_dist(gen)];
        std::string url = "/api/" + api_versions[ver_dist(gen)] + "/" + resources[res_dist(gen)];
        const std::string &protocol = protocols[proto_dist(gen)];

        // Code and response time
        int status = status_codes[code_dist(gen)];
        double response_time_ms = duration_dist(gen);

        // Adding response time to start time(trying to make logs more realistic)
        now += std::chrono::milliseconds((int)response_time_ms);

        out << ip << " ["
            << std::setw(2) << std::format("{:%FT%H:%M:%OS}", now) << "] "
            << method << ' ' << url << ' ' << protocol << "\" "
            << status << ' '
            << response_time_ms << "ms\n";
    }
}

// Parsing string with log entry
LogEntry parse_log_line(std::string e, char delimeter)
{
    std::vector<std::string> parsed;
    int pos = 0;
    
    // Split into tokens
    while ((pos = e.find(delimeter)) != std::string::npos)
    {
        int delimeter_index = e.find(delimeter);
        parsed.push_back(e.substr(0, delimeter_index));
        e = e.erase(0, pos + 1);
    }

    // Try to make LogEntry
    LogEntry ls;
    try
    {
        ls.ip = parsed[0];
        ls.timestamp = parsed[1].substr(1, parsed[1].length()-2);
        ls.method = parsed[2];
        ls.url = parsed[3];
        ls.protocol = parsed[4].substr(0,parsed[4].length()-1);
        ls.status_code = stoi(parsed[5]);
        ls.response_time_ms = stoi(e);

    }
    // Fails if some field is missing
    catch(const std::exception& e)
    {
        return ls;
    }
    return ls;
    
}

// Simple print out LogEntry struct
void print_log_entry(LogEntry le)
{
    std::cout << le.ip << ' '
              << le.timestamp << ' '
              << le.method << ' '
              << le.url << ' '
              << le.protocol << ' '
              << le.status_code << ' '
              << le.response_time_ms << std::endl;
}

// Stream-based log processing (used for both file stream and string batches)
LogStatistics process_logs(std::istream& is)
{
    LogStatistics ls;
    std::string entry;              // Entry buffer
    std::hash<std::string> h;       // Hash entry

    while (std::getline(is, entry))
    {
        // Parsing log entry into LogEntry object
        auto data = parse_log_line(entry, ' ');
        ls.add(data, h(entry));
    }
    return ls;
}