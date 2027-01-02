#include "ip.hpp"
#include <iomanip>

// Subnet configuration structure
struct SubnetConf
{
    IPv4 network;
    IPv4 first_host;
    IPv4 last_host;
    IPv4 broadcast;
};

std::vector<SubnetConf> divide_into_subnets(IP_Conf ic, size_t new_cird);

int main(int argc, const char *argv[])
{
    if (argc != 3)
    {
        std::cout << "Usage: ip_calc <ip> <CIRD>" << std::endl;
        return 1;
    }
    auto ic = IP_Conf(argv[1]);

    int new_cird = std::stoi(argv[2]);
    int count_of_subnets = ic.get_subnets_count(new_cird);
    int count_of_hosts = ic.get_subnet_host_count(new_cird) - 2;

    // Printing calculation data
    std::cout << "Network: " << ic.get_network_addr() << std::endl;
    std::cout << "New subnet mask: \\" << new_cird << std::endl;
    std::cout << "-------------------------------" << std::endl;
    std::cout << "Count of subnets: " << count_of_subnets << std::endl;
    std::cout << "Count of hosts: " << count_of_hosts << std::endl;
    std::cout << "-------------------------------" << std::endl;

    // Printing table
    std::cout << std::left 
              << std::setw(15) << "Subnet" 
              << std::setw(15) << "First host"
              << std::setw(15) << "Last host"
              << std::setw(15) << "Broadcast" 
              << std::endl;

    auto subnets = divide_into_subnets(ic, new_cird);
    
    // Printing subnet table
    for (auto subnet : subnets)
    {
        std::cout << std::left 
                  << std::setw(15) << subnet.network
                  << std::setw(15) << subnet.first_host
                  << std::setw(15) << subnet.last_host
                  << std::setw(15) << subnet.broadcast 
                  << std::endl;
    }
}

std::vector<SubnetConf> divide_into_subnets(IP_Conf ic, size_t new_cird)
{    
    // Buffer variable
    SubnetConf subnet;
 
    std::vector<SubnetConf> subnets;
    
    // Total host count in subnet
    int subnets_count = ic.get_subnets_count(new_cird);
    int count_of_hosts = ic.get_subnet_host_count(new_cird);

    for (int i = 0; i < subnets_count; i++)
    {
        subnet.network = ic.get_network_addr().get_ip() + (count_of_hosts * i);
        subnet.first_host = ic.get_min_host_addr() + (count_of_hosts * i);
        subnet.last_host = ic.get_max_host_addr() - ((count_of_hosts) * (subnets_count - i - 1));
        subnet.broadcast = ic.get_broadcast_addr() - ((count_of_hosts) * (subnets_count - i - 1));
        subnets.push_back(subnet);
    }
    return subnets;
}