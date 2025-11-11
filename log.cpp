#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <ctime>
#include <filesystem>
#include "utils.h"
using namespace std;
namespace fs = std::filesystem;

// Structure to store commit information
struct CommitInfo {
    string sha;          // Commit hash
    string tree;         // Tree hash
    string parent;       // Parent commit hash
    string author;       // Author name
    time_t timestamp;    // Commit timestamp
    string message;      // Commit message
};

// Helper function to read entire file content
string readFileContent(const string& filepath) {
    ifstream file(filepath);
    if (!file.is_open()) {
        return "";
    }
    
    string content;
    string line;
    while (getline(file, line)) {
        content += line + "\n";
    }
    
    file.close();
    return content;
}

// Helper function to split a string by delimiter
vector<string> splitString(const string& str, char delimiter) {
    vector<string> tokens;
    string token;
    size_t start = 0;
    size_t end = str.find(delimiter);
    
    while (end != string::npos) {
        token = str.substr(start, end - start);
        if (!token.empty()) {
            tokens.push_back(token);
        }
        start = end + 1;
        end = str.find(delimiter, start);
    }
    
    token = str.substr(start);
    if (!token.empty()) {
        tokens.push_back(token);
    }
    
    return tokens;
}

// Function to parse commit content and extract information
CommitInfo parseCommitContent(const string& commitSha, const string& content) {
    CommitInfo info;
    info.sha = commitSha;
    // cout<<"Content is:"<<content<<endl;
    vector<string> lines = splitString(content, '\n');
    bool messageStarted = false;
    string message;
    
    // Skip first line ("object is commit")
    for (size_t i = 1; i < lines.size(); i++) {
        const string& line = lines[i];
        
        if (line.empty()) {
            messageStarted = true;
            continue;
        }
        
        if (messageStarted) {
            message += line + "\n";
            continue;
        }
        
        // Parse metadata lines (key-value pairs)
        size_t spacePos = line.find(' ');
        if (spacePos != string::npos) {
            string key = line.substr(0, spacePos);
            string value = line.substr(spacePos + 1);
            
            if (key == "tree") {
                info.tree = value;
            } else if (key == "parent") {
                info.parent = value;
            } else if (key == "author") {
                info.author = value;
            } else if (key == "timestamp") {
                info.timestamp = stoll(value);
            }
        }
    }
    
    // Remove trailing newline from message if present
    if (!message.empty() && message.back() == '\n') {
        message.pop_back();
    }
    // info.message = message;
    
    return info;
}

// Function to read commit data
string readCommitObject(const string& commitSha) {
    // First try to read using the utility function
    string data = catFileForlog(commitSha, "-p");
    // cout<<"String Data"<<data<<endl;
    // If that fails, try direct file reading
    if (data.empty()) {
        string commitPath = ".mygit/objects/" + commitSha.substr(0, 2) + "/" + commitSha.substr(2);
        if (fs::exists(commitPath)) {
            data = readFileContent(commitPath);
        }
    }
    
    return data;
}

// Function to format timestamp into readable string
string formatTimestamp(time_t timestamp) {
    char buffer[30];
    struct tm* timeinfo = localtime(&timestamp);
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", timeinfo);
    return string(buffer);
}

// Function to get current commit from HEAD file
string getCurrentCommit() {
    string headPath = ".mygit/HEAD";
    if (!fs::exists(headPath)) {
        return "";
    }
    
    // Read HEAD file directly
    ifstream headFile(headPath);
    if (!headFile.is_open()) {
        return "";
    }
    
    string commitHash;
    getline(headFile, commitHash);
    headFile.close();
    
    return commitHash;
}

// Function to display the commit log
void displayCommitLog() {
    // Check if repository exists
    if (!fs::exists(".mygit")) {
        cout << "Error: Not a mygit repository\n";
        return;
    }
    
    // Get starting commit
    string currentCommit = getCurrentCommit();
    if (currentCommit.empty()) {
        cout << "No commits yet\n";
        return;
    }
    
    // Walk through commit history
    string commitSha = currentCommit;
    bool isFirstCommit = true;
    
    while (!commitSha.empty()) {
        // Read commit data
        string commitContent = readCommitObject(commitSha);
        if (commitContent.empty()) {
            cout << "Error: Could not read commit " << commitSha << endl;
            break;
        }
        
        // Parse commit information
        CommitInfo commit = parseCommitContent(commitSha, commitContent);
        
        // Add blank line between commits (except for first commit)
        if (!isFirstCommit) {
            cout << "\n";
        }
        isFirstCommit = false;
        
        // Display commit information
        cout << "Commit: " << commit.sha << endl;
        if (!commit.parent.empty()) {
            cout << "Parent: " << commit.parent << endl;
        }
        cout << "Author: " << commit.author << endl;
        cout << "Date:   " << formatTimestamp(commit.timestamp) << endl;
        // cout << "Message: " << commit.message << endl;
        // Move to parent commit
        commitSha = commit.parent;
    }
}

// Main function to handle log command
void logCommand() {
    displayCommitLog();
}