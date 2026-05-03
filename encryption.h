#ifndef ENCRYPTION_H
#define ENCRYPTION_H

#include <string>
#include <cstdint>

/**
 * Simple XOR-based encryption for data protection
 * Note: This is suitable for basic obfuscation, not cryptographic security
 */
class Encryption {
private:
	// Encryption key - in production, this should be configurable
	static constexpr const char* kEncryptionKey = "EchoVault2026SecretKey";
	
public:
	/**
	 * Encrypt a string using XOR cipher
	 * @param plaintext The text to encrypt
	 * @return Encrypted string (hex-encoded)
	 */
	static std::string encrypt(const std::string& plaintext) {
		std::string encrypted;
		size_t keyLen = std::strlen(kEncryptionKey);
		
		for (size_t i = 0; i < plaintext.length(); ++i) {
			unsigned char byte = plaintext[i] ^ kEncryptionKey[i % keyLen];
			encrypted += toHexChar(byte >> 4);
			encrypted += toHexChar(byte & 0xF);
		}
		
		return encrypted;
	}
	
	/**
	 * Decrypt a string using XOR cipher
	 * @param ciphertext The encrypted string (hex-encoded)
	 * @return Decrypted string
	 */
	static std::string decrypt(const std::string& ciphertext) {
		std::string decrypted;
		size_t keyLen = std::strlen(kEncryptionKey);
		
		for (size_t i = 0; i < ciphertext.length(); i += 2) {
			unsigned char byte = (fromHexChar(ciphertext[i]) << 4) | 
								  fromHexChar(ciphertext[i + 1]);
			decrypted += static_cast<char>(byte ^ kEncryptionKey[(i / 2) % keyLen]);
		}
		
		return decrypted;
	}

private:
	static char toHexChar(unsigned char val) {
		return (val < 10) ? ('0' + val) : ('a' + val - 10);
	}
	
	static unsigned char fromHexChar(char c) {
		if (c >= '0' && c <= '9') return c - '0';
		if (c >= 'a' && c <= 'f') return c - 'a' + 10;
		if (c >= 'A' && c <= 'F') return c - 'A' + 10;
		return 0;
	}
};

#endif // ENCRYPTION_H
