#ifndef PERSISTENCE_H
#define PERSISTENCE_H

#include <string>
#include <unordered_map>
#include <fstream>
#include <sstream>
#include <mutex>
#include "encryption.h"

/**
 * Persistent storage module for Echo Vault
 * Handles saving and loading data to/from JSON files with encryption
 */
class Persistence {
private:
	static constexpr const char* kDataFile = "vault_data.json";
	static constexpr const char* kBackupFile = "vault_data.backup.json";
	
public:
	/**
	 * Load data from disk into the provided map
	 * Thread-safe: caller should use mutex
	 * @param data The unordered_map to populate
	 * @param dataMutex Mutex for thread safety
	 * @return true if loaded successfully, false otherwise
	 */
	static bool load(std::unordered_map<std::string, std::string>& data, 
					std::mutex& dataMutex) {
		std::lock_guard<std::mutex> lock(dataMutex);
		
		std::ifstream file(kDataFile);
		if (!file.is_open()) {
			// File doesn't exist yet - this is normal on first run
			return true;
		}
		
		try {
			std::string line;
			while (std::getline(file, line)) {
				// Parse JSON line: {"key":"encryptedValue"}
				size_t keyStart = line.find("\"");
				if (keyStart == std::string::npos) continue;
				
				size_t keyEnd = line.find("\"", keyStart + 1);
				if (keyEnd == std::string::npos) continue;
				
				std::string key = line.substr(keyStart + 1, keyEnd - keyStart - 1);
				
				size_t valStart = line.find("\"", keyEnd + 1);
				if (valStart == std::string::npos) continue;
				
				size_t valEnd = line.find("\"", valStart + 1);
				if (valEnd == std::string::npos) continue;
				
				std::string encryptedValue = line.substr(valStart + 1, valEnd - valStart - 1);
				std::string value = Encryption::decrypt(encryptedValue);
				
				data[key] = value;
			}
			
			file.close();
			return true;
		} catch (const std::exception& e) {
			std::cerr << "Error loading data: " << e.what() << std::endl;
			return false;
		}
	}
	
	/**
	 * Save data to disk with encryption
	 * Thread-safe: must be called while holding mutex
	 * @param data The unordered_map to save
	 * @return true if saved successfully, false otherwise
	 */
	static bool save(const std::unordered_map<std::string, std::string>& data) {
		try {
			// Write to backup file first for safety
			std::ofstream backup(kBackupFile);
			if (!backup.is_open()) {
				std::cerr << "Failed to open backup file" << std::endl;
				return false;
			}
			
			// Create JSON lines format
			for (const auto& pair : data) {
				std::string encryptedValue = Encryption::encrypt(pair.second);
				backup << "{\"" << pair.first << "\":\"" << encryptedValue << "\"}\n";
			}
			backup.close();
			
			// If backup successful, rename it to main file
			if (std::rename(kBackupFile, kDataFile) == 0) {
				return true;
			} else {
				std::cerr << "Failed to rename backup file" << std::endl;
				return false;
			}
		} catch (const std::exception& e) {
			std::cerr << "Error saving data: " << e.what() << std::endl;
			return false;
		}
	}
	
	/**
	 * Get the path to the data file
	 * @return Path to vault_data.json
	 */
	static std::string getDataFilePath() {
		return kDataFile;
	}
	
	/**
	 * Check if data file exists
	 * @return true if vault_data.json exists
	 */
	static bool exists() {
		std::ifstream file(kDataFile);
		return file.good();
	}
};

#endif // PERSISTENCE_H
