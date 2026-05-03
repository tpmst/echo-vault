// Echo Vault - Key-Value Data Storage
// This module defines the data structure for the Echo Vault server
// Integration: Used by server.cpp for persistent key-value storage

#include <unordered_map>
#include <string>

// Global key-value store - used by server.cpp
// extern declaration allows access from other compilation units
extern std::unordered_map<std::string, std::string> data;

// Example initialization (can be expanded with persistent storage later)
inline void initializeData() {
    // Start with empty data store
    // In the future, this could load from disk
}

