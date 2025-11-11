#include "utils.h"
#include <openssl/sha.h>  // Include SHA from OpenSSL
#include<iostream>
#include<filesystem>
#include<string>
#include<vector>
#include<zlib.h>
using namespace std;
namespace fs = std::filesystem; 

string calculateSHA1(string filePath) {
    unsigned char hash[SHA_DIGEST_LENGTH];
    SHA_CTX sha1;
    SHA1_Init(&sha1);
    // Open the file in binary mode using fopen 
    FILE* file = fopen(filePath.c_str(), "rb");
    if (!file) {
        cout << "Failed to open file for SHA1 calculation: " << filePath << endl;
        return "";
    }

    // Buffer to read file data
    char buffer[8192];
    size_t bytesRead = 0;

    // Read the file in chunks and update the SHA1 hash
    while ((bytesRead = fread(buffer, 1, sizeof(buffer), file)) > 0) {
        SHA1_Update(&sha1, buffer, bytesRead);
    }

    // Close the file
    fclose(file);

    // Finalize the SHA1 hash
    SHA1_Final(hash, &sha1);

    // Convert the hash to hexadecimal string without using stringstream
    const char hex_chars[] = "0123456789abcdef";
    string sha1String(SHA_DIGEST_LENGTH * 2, '0');
    for (int i = 0; i < SHA_DIGEST_LENGTH; ++i) {
        sha1String[2 * i] = hex_chars[(hash[i] >> 4) & 0xF];    // Upper nibble
        sha1String[2 * i + 1] = hex_chars[hash[i] & 0xF];       // Lower nibble
    }

    return sha1String;
}


string calculateSHA1ForData(string data) {
    unsigned char hash[SHA_DIGEST_LENGTH];
    SHA_CTX sha1;
    SHA1_Init(&sha1);
    SHA1_Update(&sha1, data.data(), data.size());

    // Finalize the SHA1 hash
    SHA1_Final(hash, &sha1);

    // Convert the hash to hexadecimal string without using stringstream
    const char hex_chars[] = "0123456789abcdef";
    string sha1String(SHA_DIGEST_LENGTH * 2, '0');
    for (int i = 0; i < SHA_DIGEST_LENGTH; ++i) {
        sha1String[2 * i] = hex_chars[(hash[i] >> 4) & 0xF];    // Upper nibble
        sha1String[2 * i + 1] = hex_chars[hash[i] & 0xF];       // Lower nibble
    }

    return sha1String;
}


string getFolderPath(string sha1){
   return ".mygit/Objects/"+sha1.substr(0, 2);
}

string getFilePath(string sha1){
   return ".mygit/Objects/"+sha1.substr(0, 2)+"/"+sha1.substr(2);
}



//Store normal object
void storeToObject(const string& sha1, const string& file, const string& type) {
    // Define the .mygit/Objects directory and ensure it exists
    string objectsDir = ".mygit/Objects";
    if (!fs::exists(objectsDir)) {
        fs::create_directory(objectsDir);
    }

    // Separate SHA-1 hash into folder and file parts
    string subDirPath = getFolderPath(sha1);          // First two characters
    string objectFilePath = getFilePath(sha1);           // Remaining 38 characters

    // Create the subdirectory if it doesn't already exist
    // string subDirPath = objectsDir + "/" + folderName;
    if (!fs::exists(subDirPath)) {
        fs::create_directory(subDirPath);
    }

    // Create the full path for the object file
    // string objectFilePath = subDirPath + "/" + blobFileName;

    // Check if the object already exists
    if (fs::exists(objectFilePath)) {
        return;
    }

    // Open the source file
    FILE* srcFile = fopen(file.c_str(), "rb");
    if (!srcFile) {
        perror("Failed to open source file");
        return;
    }

    // Read file contents into buffer
    fseek(srcFile, 0, SEEK_END);
    size_t fileSize = ftell(srcFile);
    fseek(srcFile, 0, SEEK_SET);

    //create buffer to hold file data
    vector<char> buffer(fileSize);
    fread(buffer.data(), 1, fileSize, srcFile);
    fclose(srcFile);

    // Prepare data with header to distinguish object type
    string header = "object is " + type + "\n";
    buffer.insert(buffer.begin(), header.begin(), header.end());

    // Compress the buffer
    uLongf compressedSize = compressBound(buffer.size());
    vector<Bytef> compressedBuffer(compressedSize);
    int result = compress(compressedBuffer.data(), &compressedSize, reinterpret_cast<Bytef*>(buffer.data()), buffer.size());
    if (result != Z_OK) {
        cerr << "Compression failed." << endl;
        return;
    }
    compressedBuffer.resize(compressedSize);

    // Write compressed data to the object file
    FILE* destFile = fopen(objectFilePath.c_str(), "wb");
    if (!destFile) {
        cerr << "Failed to create object file: " << objectFilePath << endl;
        return;
    }
    fwrite(compressedBuffer.data(), 1, compressedBuffer.size(), destFile);
    fclose(destFile);
    
    // cout << file<<"Object stored successfully (compressed): " << objectFilePath << endl;
}


//Store Tree Object
void storeToTreeObject(const string& sha1, const string& data, const string& type) {
    // Define the .mygit/Objects directory and ensure it exists
    string objectsDir = ".mygit/Objects";
    if (!fs::exists(objectsDir)) {
        fs::create_directory(objectsDir);
    }

    // Separate SHA-1 hash into folder and file parts
    string subDirPath = getFolderPath(sha1);          // First two characters
    string objectFilePath = getFilePath(sha1);        // Remaining 38 characters

    // Create the subdirectory if it doesn't already exist
    if (!fs::exists(subDirPath)) {
        fs::create_directory(subDirPath);
    }

    // Check if the object already exists
    if (fs::exists(objectFilePath)) {
        // cout << "Object already exists: " << objectFilePath << endl;
        return;
    }

    // Prepare non-const buffer from data
    // data="object is " + type + "\n"+data;
    vector<Bytef> uncompressedBuffer(data.begin(), data.end());

    // Compress the buffer
    uLongf compressedSize = compressBound(uncompressedBuffer.size());
    vector<Bytef> compressedBuffer(compressedSize);
    int result = compress(compressedBuffer.data(), &compressedSize, uncompressedBuffer.data(), uncompressedBuffer.size());
    if (result != Z_OK) {
        cerr << "Compression failed." << endl;
        return;
    }
    compressedBuffer.resize(compressedSize);

    // Write compressed data to the object file
    FILE* destFile = fopen(objectFilePath.c_str(), "wb");
    if (!destFile) {
        cerr << "Failed to create object file: " << objectFilePath << endl;
        return;
    }
    fwrite(compressedBuffer.data(), 1, compressedBuffer.size(), destFile);
    fclose(destFile);
    
    // cout << "Object stored successfully (compressed): " << objectFilePath << endl;
}


vector<string> tokenize(string& str) {
    vector<string> tokens;
    string token;

    for (char ch : str) {
        if (ch == ' ') {
            if (!token.empty()) {
                tokens.push_back(token);  // Add the token to the vector
                token.clear();             // Clear the token for the next word
            }
        } else {
            token += ch;  // Append character to the current token
        }
    }

    if (!token.empty()) {  // Add the last token, if any
        tokens.push_back(token);
    }

    return tokens;
}



// Function to split line based on whitespace without using <cctype>
vector<string> splitLine(const string& line) {
    vector<string> tokens;
    string token;
    bool readingPath = false;

    for (char ch : line) {
        // Check for whitespace without <cctype>
        if ((ch == ' ' || ch == '\t') && !readingPath) {
            if (!token.empty()) {
                tokens.push_back(token);
                token.clear();
            }
        } else {
            token += ch;
            if (tokens.size() == 4) {  // Start reading path after first 4 tokens
                readingPath = true;
            }
        }
    }
    
    if (!token.empty()) {
        tokens.push_back(token);
    }
    
    return tokens;
}