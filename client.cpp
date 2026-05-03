// Simple TCP client for Echo Vault key-value store
// Usage: ./client "SET key value" or ./client "GET key" or ./client "DELETE key"

#include <arpa/inet.h>
#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char* argv[]) {
	if (argc < 2) {
		std::cerr << "Usage: " << argv[0] << " \"<command>\"\n";
		std::cerr << "Commands: SET key value, GET key, DELETE key\n";
		return 1;
	}

	// Join all arguments as the command
	std::string command;
	for (int i = 1; i < argc; ++i) {
		if (i > 1) command += " ";
		command += argv[i];
	}
	command += "\n";

	constexpr int kPort = 8080;
	constexpr const char* kHost = "127.0.0.1";

	int sock = socket(AF_INET, SOCK_STREAM, 0);
	if (sock < 0) {
		std::cerr << "socket failed\n";
		return 1;
	}

	sockaddr_in addr{};
	addr.sin_family = AF_INET;
	addr.sin_port = htons(kPort);

	if (inet_pton(AF_INET, kHost, &addr.sin_addr) <= 0) {
		std::cerr << "inet_pton failed\n";
		close(sock);
		return 1;
	}

	if (connect(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
		std::cerr << "connect failed: Server not running on " << kHost << ":" << kPort << "\n";
		close(sock);
		return 1;
	}

	// Send command
	send(sock, command.c_str(), command.length(), 0);

	// Receive response
	char buffer[512] = {};
	ssize_t bytes_read = recv(sock, buffer, sizeof(buffer) - 1, 0);
	if (bytes_read > 0) {
		buffer[bytes_read] = '\0';
		std::cout << buffer;
	}

	close(sock);
	return 0;
}
