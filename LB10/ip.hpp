#include <algorithm>
#include <bitset>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <array>

// IP parsing delimeter
constexpr char IP_DELIMITER = '.';

// Class that can represent IP and IPv4 Mask 
class IPv4
{
private:
    // 4 element array that represent each 8 byte parts of IP 
    std::array<std::uint8_t, 4> ip;
public:

    // Constructors
    IPv4() = default;
    IPv4(const std::uint8_t ip_addr[4]) { this->set(ip_addr); } // By default array
    IPv4(const std::array<std::uint8_t, 4> addr) { set(addr); } // By std::array object
    IPv4(const std::string ip)     { this->set(parse(ip).ip); } // By string

    // C array setter
    void set(const std::uint8_t new_ip[4])
    {
        for (int i = 0; i < 4; i++) ip[i] = new_ip[i];
    }

    // std::array setter
    void set(const std::array<std::uint8_t, 4> new_ip) { ip = new_ip; }

    // uint32_t representantion
    const std::uint32_t binary() const
    {
        std::uint32_t bin = 0;
        for (int i = 0; i < 4; i++)
        {
            // Adding parts with specific shifts 
            bin += (std::uint32_t) this->ip[i] << (32 - (i+1)*8); 
        }
        return bin;
    }

    std::string string() const
    {
        return std::to_string(this->ip[0]) + '.' 
             + std::to_string(this->ip[1]) + '.'
             + std::to_string(this->ip[2]) + '.'
             + std::to_string(this->ip[3]);
    }

    // operator[] overloads
    uint8_t& operator[](int i) { return ip[i]; }
    const uint8_t operator[](int i) const { return ip[i]; }

    // Static parsing method
    static IPv4 parse(std::string arg)
    {
        std::vector<std::string> splited;

        std::size_t last; // last index
        std::size_t pos;  // Current pos

        // Split by '.' delimiter
        while ((pos = arg.find(IP_DELIMITER)) != std::string::npos)
        {
            splited.push_back(arg.substr(0, pos));
            arg.erase(0, pos + 1);
        }

        // If arg already empty then given IP is invalid
        if (arg.empty() and splited.size() != 3)
            throw std::invalid_argument("Invalid IP");

        splited.push_back(arg);

        // Convert parsed values into byte int and store them in IPv4 obj
        std::array<std::uint8_t, 4> parsed_ip;
        for (int i = 0; i < 4; i++)
        {
            int octet = std::stoi(splited[i]);
            if (octet < 0 or octet > 255)
                throw std::invalid_argument("Invalid IP octet");
            parsed_ip[i] = static_cast<std::uint8_t>(octet);
        }

        return IPv4(parsed_ip);
    }

    // static uint32_t conversion 
    static std::uint32_t to_binary(const IPv4 &o)
    {
        std::uint32_t bin = 0;
        for (int i = 0; i < 4; i++)
        {
            bin += (std::uint32_t) o.ip[i] << (32 - (i+1)*8); 
        }
        return bin;
    }
    
    // static uint32_t to IPv4
    static IPv4 from_binary(const std::uint32_t o)
    {
        std::array<std::uint8_t, 4> ip;
        ip[0] = o >> 24;
        ip[1] = o >> 16;
        ip[2] = o >> 8;
        ip[3] = o;
        return IPv4(ip);
    }

    // Arithmetic overloading
    // Adding another IPv4 object(idk in which scenario it will be useful)
    IPv4 operator+ (const IPv4 &other)
    {
        // Convert into number
        auto first = this->binary();
        auto second = other.binary();

        // Add and return IPv4 representation
        return IPv4::from_binary(first + second);
    }
    
    // Adding number to IPv4
    IPv4 operator+ (const std::uint32_t &other)
    {
       auto first = this->binary();
       
       return IPv4::from_binary(first + other);
    }

    // Substracting
    IPv4 operator- (const IPv4 &other)
    {
       auto first = this->binary();
       auto second = other.binary();
       
       return IPv4::from_binary(first - second);
    }
    
    IPv4 operator- (const std::uint32_t &other)
    {
       auto first = this->binary();
       
       return IPv4::from_binary(first - other);
    }

};

// Print operator<< overload
std::ostream &operator<<(std::ostream &out, const IPv4 &ip)
{
    return out << ip.string();
}

// IPv4 configuration class with IP address and subnet mask
class IP_Conf
{
private:
    IPv4 ip;
    IPv4 mask;

public:
    // Constructors
    IP_Conf() = default;    
    IP_Conf(const IPv4 ip, int cird) { this->ip = ip;  this->mask = cird_to_mask(cird); }
    IP_Conf(const IPv4 ip, const IPv4 mask) { this->ip = ip;  this->mask = mask; }
    explicit IP_Conf(const std::string &arg)
    {
        *this = parse(arg);
    }


    IPv4 get_ip() const { return ip; }
    IPv4 get_mask() const { return mask; }
    void set_mask(IPv4 new_mask) { mask = new_mask; }

    void set_cird(size_t cird) { mask = cird_to_mask(cird); }
    std::size_t get_cird() const
    {
        return mask_to_cird(mask);
    }

    // Printing IP configuration
    static void print_ipv4(const std::uint8_t *ip, char end = '\n')
    {
        std::cout << static_cast<int>(ip[0]) << '.'
                  << static_cast<int>(ip[1]) << '.'
                  << static_cast<int>(ip[2]) << '.'
                  << static_cast<int>(ip[3]) << end;
    }

    // Convert CIRD into submask
    static IPv4 cird_to_mask(size_t cird)
    {
        if (cird > 32 || cird < 0)
        {
            throw std::invalid_argument("CIRDv4 cant be more then 32, or less than 0");
        }

        IPv4 new_mask;

        // Calculating number of bytes with all ones
        int full = cird / 8;

        // Set up all these bytes to 255 (eight ones)
        for (int i = 0; i < full; i++)
        {
            new_mask[i] = 255;
        }

        // Set 1s that are left
        for (int i = cird - full * 8; i > 0; i--)
        {
            new_mask[full] |= static_cast<std::uint8_t>(1u << (8 - i));
        }

        return new_mask;
    }

    // Get CIRD from IPv4 submask
    static std::size_t mask_to_cird(const IPv4& mask)
    {
        std::size_t counter = 0;
        for (int i = 0; i < 4; i++)
        {
            // Converting to bitset object and count 1`s by count()
            std::bitset<8> bs(mask[i]);
            counter += bs.count();
        }
        return counter;
    }

    // Parsing IP configuration with CIRD in it
    static IP_Conf parse(const std::string s)
    {
        // Parsing IP by IPv4::parse()
        IPv4 ip(s);

        // Searching for CIRD with '/' sign
        size_t last = s.find('/');
        
        // If not, then CIRD = 0
        int cird = 0;
        if (last != std::string::npos)
        {
            cird = std::stoi(s.substr(last + 1));
        }
        return IP_Conf(ip, cird);
    }

    // Get total host count
    long long get_total_host_count() const
    {
        return 1LL << (32 - mask_to_cird(mask));
    }

    // Get usable host count
    long long get_usable_host_count() const
    {
        return get_total_host_count() - 2;
    }

    // Get network address
    IP_Conf get_network_addr() const
    {
        IP_Conf result = *this;
        for (int i = 0; i < 4; i++)
        {
            // Logical bitwise AND 
            result.ip[i] = result.ip[i] & result.mask[i];
        }
        return result;
    }

    // Get broadcast address
    IPv4 get_broadcast_addr() const
    {
        IPv4 result = ip ;
        for (int i = 0; i < 4; i++)
        {
            // Logical bitwise OR with mask inverse
            result[i] = result[i] | static_cast<std::uint8_t>(~this->mask[i]);
        }
        return result;
    }

    // Get minimum host address
    IPv4 get_min_host_addr() const
    {
        auto result = get_network_addr().get_ip();
        result[3] += 1;
        return result;
    }

    // Get maximum host address
    IPv4 get_max_host_addr() const
    {
        IPv4 result = get_broadcast_addr();
        result[3] -= 1;
        return result;
    }

    // Get number of subnets with new mask
    long long get_subnets_count(size_t cird) const
    {
        IP_Conf new_ic = *this;
        new_ic.set_cird(cird);

        return get_total_host_count() / new_ic.get_total_host_count();
    }

    // Get number of hosts in subnet with new mask
    long long get_subnet_host_count(int cird) const
    {
        IP_Conf new_ic = *this;
        new_ic.set_cird(cird);

        return new_ic.get_total_host_count();
    }
};

// Output operator<< overload
std::ostream &operator<<(std::ostream &out, const IP_Conf &ic)
{
    return out << ic.get_ip().string() + '/' + std::to_string(ic.get_cird());
}