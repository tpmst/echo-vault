// Echo Vault - Multi-threaded TCP server with key-value store
// Features: Encryption, Persistence, Thread Safety
// Protocol: SET key value, GET key, DELETE key, LIST, HELP, SAVE

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <unordered_map>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include "command_parser.h"
#include "persistence.h"
#include "encryption.h"

// Global data store (shared across all threads)
std::unordered_map<std::string, std::string> data;
std::mutex data_mutex;  // Protects access to data store

// Handle a single client connection
void handleClient(int client_fd, const char* client_ip, int client_port) {
	char buffer[512] = {};
	ssize_t bytes_read = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
	
	if (bytes_read > 0) {
		buffer[bytes_read] = '\0';
		std::string command(buffer);
		
		// Remove trailing newline if present
		if (!command.empty() && command.back() == '\n') {
			command.pop_back();
		}
		
		// Parse and execute command
		std::string response;
		{
			// Lock mutex during data access
			std::lock_guard<std::mutex> lock(data_mutex);
			response = CommandParser::process(command);
		}
		
		// Send response
		send(client_fd, response.c_str(), response.length(), 0);
		
		// Log command execution
		std::cout << "[" << client_ip << ":" << client_port << "] Command: " << command << std::endl;
	}
	
	close(client_fd);
}

int main() {
	constexpr int kPort = 8080;
	std::vector<std::thread> client_threads;

	// Load data from disk on startup
	std::cout << "Loading persistent data..." << std::endl;
	if (Persistence::load(data, data_mutex)) {
		std::cout << "✓ Data loaded successfully (" << data.size() << " items)" << std::endl;
	} else {
		std::cout << "✗ Failed to load data" << std::endl;
		return 1;
	}

	int server_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (server_fd < 0) {
		std::cerr << "socket failed: " << std::strerror(errno) << '\n';
		return 1;
	}

	int opt = 1;
	if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
		std::cerr << "setsockopt failed: " << std::strerror(errno) << '\n';
		close(server_fd);
		return 1;
	}

	sockaddr_in addr{};
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = INADDR_ANY;
	addr.sin_port = htons(kPort);

	if (bind(server_fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
		std::cerr << "bind failed: " << std::strerror(errno) << '\n';
		close(server_fd);
		return 1;
	}

	if (listen(server_fd, SOMAXCONN) < 0) {
		std::cerr << "listen failed: " << std::strerror(errno) << '\n';
		close(server_fd);
		return 1;
	}

	std::cout << "╔═══════════════════════════════════════════════════╗" << std::endl;
	std::cout << "║         Echo Vault - Multi-Client Server         ║" << std::endl;
	std::cout << "║       Listening on TCP port " << kPort << "                  ║" << std::endl;
	std::cout << "║  ✓ Thread-Safe | ✓ Encrypted | ✓ Persistent    ║" << std::endl;
	std::cout << "║  Commands: SET, GET, DELETE, LIST, SAVE, HELP   ║" << std::endl;
	std::cout << "╚═══════════════════════════════════════════════════╝" << std::endl;

	while (true) {
		sockaddr_in client_addr{};
		socklen_t client_len = sizeof(client_addr);
		int client_fd = accept(server_fd, reinterpret_cast<sockaddr*>(&client_addr), &client_len);
		if (client_fd < 0) {
			std::cerr << "accept failed: " << std::strerror(errno) << '\n';
			continue;
		}

		char client_ip[INET_ADDRSTRLEN] = {};
		inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, sizeof(client_ip));
		int client_port = ntohs(client_addr.sin_port);
		
		std::cout << "\n[" << client_ip << ":" << client_port << "] New connection accepted" << std::endl;

		// Create a new thread for each client
		client_threads.emplace_back([client_fd, client_ip, client_port]() {
			std::string ip_str(client_ip);
			handleClient(client_fd, ip_str.c_str(), client_port);
		});

		// Clean up finished threads (detach is simpler for this use case)
		for (auto& thread : client_threads) {
			if (thread.joinable()) {
				thread.detach();
			}
		}
		client_threads.clear();
	}

	close(server_fd);
	return 0;
}