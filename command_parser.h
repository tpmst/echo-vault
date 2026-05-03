#ifndef COMMAND_PARSER_H
#define COMMAND_PARSER_H

#include <string>
#include <sstream>
#include <unordered_map>
#include <vector>
#include <mutex>
#include "encryption.h"
#include "persistence.h"

// Forward declarations
extern std::unordered_map<std::string, std::string> data;
extern std::mutex data_mutex;

// Enumeration for command types
enum class CommandType {
	SET,
	GET,
	DELETE,
	LIST,
	HELP,
	SAVE,
	UNKNOWN
};

// Structure to hold parsed command
struct Command {
	CommandType type;
	std::string key;
	std::string value;
	std::string errorMessage;
	bool isValid;

	Command() : type(CommandType::UNKNOWN), isValid(false) {}
};

class CommandParser {
public:
	/**
	 * Parse a command string into a Command structure
	 * @param input Raw command string from client
	 * @return Parsed Command structure
	 */
	static Command parse(const std::string& input) {
		Command cmd;
		std::istringstream iss(input);
		std::string cmdStr;
		iss >> cmdStr;

		// Convert to uppercase for case-insensitive comparison
		for (auto& c : cmdStr) {
			c = std::toupper(c);
		}

		if (cmdStr == "SET") {
			cmd.type = CommandType::SET;
			iss >> cmd.key;
			std::getline(iss, cmd.value);
			
			// Remove leading space from getline
			if (!cmd.value.empty() && cmd.value[0] == ' ') {
				cmd.value = cmd.value.substr(1);
			}
			
			if (cmd.key.empty() || cmd.value.empty()) {
				cmd.isValid = false;
				cmd.errorMessage = "SET requires key and value";
			} else {
				cmd.isValid = true;
			}
		}
		else if (cmdStr == "GET") {
			cmd.type = CommandType::GET;
			iss >> cmd.key;
			
			if (cmd.key.empty()) {
				cmd.isValid = false;
				cmd.errorMessage = "GET requires a key";
			} else {
				cmd.isValid = true;
			}
		}
		else if (cmdStr == "DELETE") {
			cmd.type = CommandType::DELETE;
			iss >> cmd.key;
			
			if (cmd.key.empty()) {
				cmd.isValid = false;
				cmd.errorMessage = "DELETE requires a key";
			} else {
				cmd.isValid = true;
			}
		}
		else if (cmdStr == "LIST") {
			cmd.type = CommandType::LIST;
			cmd.isValid = true;
		}
		else if (cmdStr == "HELP") {
			cmd.type = CommandType::HELP;
			cmd.isValid = true;
		}
		else if (cmdStr == "SAVE") {
			cmd.type = CommandType::SAVE;
			cmd.isValid = true;
		}
		else {
			cmd.type = CommandType::UNKNOWN;
			cmd.isValid = false;
			cmd.errorMessage = "Unknown command: " + cmdStr;
		}

		return cmd;
	}

	/**
	 * Execute a parsed command and return the result
	 * @param cmd The parsed command to execute
	 * @return Response string to send back to client
	 */
	static std::string execute(const Command& cmd) {
		if (!cmd.isValid) {
			return "ERROR: " + cmd.errorMessage + "\n";
		}

		switch (cmd.type) {
			case CommandType::SET:
				return executeSet(cmd.key, cmd.value);
			case CommandType::GET:
				return executeGet(cmd.key);
			case CommandType::DELETE:
				return executeDelete(cmd.key);
			case CommandType::LIST:
				return executeList();
			case CommandType::HELP:
				return executeHelp();
			case CommandType::SAVE:
				return executeSave();
			default:
				return "ERROR: Unknown command\n";
		}
	}

	/**
	 * Process a raw command string: parse and execute
	 * @param input Raw command string
	 * @return Response string
	 */
	static std::string process(const std::string& input) {
		Command cmd = parse(input);
		return execute(cmd);
	}

private:
	static std::string executeSet(const std::string& key, const std::string& value) {
		// Store encrypted value (encryption happens internally)
		data[key] = Encryption::encrypt(value);
		
		// Persist to disk (caller ensures mutex is locked)
		if (Persistence::save(data)) {
			return "OK: Key '" + key + "' set and persisted\n";
		} else {
			return "WARN: Key '" + key + "' set but persistence failed\n";
		}
	}

	static std::string executeGet(const std::string& key) {
		auto it = data.find(key);
		if (it != data.end()) {
			// Decrypt value before returning
			std::string decryptedValue = Encryption::decrypt(it->second);
			return "OK: " + decryptedValue + "\n";
		} else {
			return "ERROR: Key '" + key + "' not found\n";
		}
	}

	static std::string executeDelete(const std::string& key) {
		auto it = data.find(key);
		if (it != data.end()) {
			data.erase(it);
			
			// Persist to disk
			if (Persistence::save(data)) {
				return "OK: Key '" + key + "' deleted and persisted\n";
			} else {
				return "WARN: Key '" + key + "' deleted but persistence failed\n";
			}
		} else {
			return "ERROR: Key '" + key + "' not found\n";
		}
	}

	static std::string executeList() {
		if (data.empty()) {
			return "OK: Store is empty\n";
		}
		std::string result = "OK: Current keys (" + std::to_string(data.size()) + "):\n";
		for (const auto& pair : data) {
			// Decrypt value for display
			std::string decryptedValue = Encryption::decrypt(pair.second);
			result += "  " + pair.first + " = " + decryptedValue + "\n";
		}
		return result;
	}

	static std::string executeHelp() {
		return std::string(
			"Echo Vault Commands:\n"
			"  SET <key> <value>  - Set a key-value pair (encrypted, auto-saved)\n"
			"  GET <key>          - Get value for a key (decrypted)\n"
			"  DELETE <key>       - Delete a key (auto-saved)\n"
			"  LIST               - List all keys and values (decrypted)\n"
			"  SAVE               - Manually save data to disk\n"
			"  HELP               - Show this help message\n"
		);
	}

	static std::string executeSave() {
		if (Persistence::save(data)) {
			return "OK: Data saved to disk\n";
		} else {
			return "ERROR: Failed to save data to disk\n";
		}
	}
};

#endif // COMMAND_PARSER_H
