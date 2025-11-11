#ifndef UTILS_H
#define UTILS_H

#include <string>
#include<vector>
void initRepo();  // Added initRepo declaration
void catFile(const std::string& sha1, const std::string& flag);  // Added catFile declaration
std::string catFileForlog(const std::string& sha1, const std::string& flag);
void handle_add_Command(const std::vector<std::string>& paths);
std::string getFolderPath(std::string sha1);
std::string getFilePath(std::string sha1);
std::string calculateSHA1(std::string filePath);
std::string calculateSHA1ForData(std::string filePath);
void storeToObject(const std::string& sha1, const std::string& file, const std::string& type = "blob"); 
std::string createCommit(const std::string& treeHash, const std::string& message);
void storeToTreeObject(const std::string& sha1, const std::string& data, const std::string& type = "blob");
std::string writeTree(const std::string& currentPath);
std::string commitChanges(std::vector<std::string>& args);
std::vector<std::string> tokenize(std::string& str);
std::vector<std::string> splitLine(const std::string& line);
void logCommand();
void handleCheckout(const std::string& commitHash);

#endif