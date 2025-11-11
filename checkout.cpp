#include <bits/stdc++.h>
#include <filesystem>
#include <sys/stat.h>    // For file stats
#include "utils.h"
using namespace std;
namespace fs = std::filesystem;

// Structure to represent a commit object
struct CommitObject {
    string treeHash;
    string parentHash;
    string author;
    string timestamp;
    string message;
};

// Structure for index entry
struct IndexEntry {
    string mode;
    string sha1;
    string mtime;
    string size;
    string path;
};

// Structure to represent a tree entry
struct CheckoutTreeEntry {
    string mode;
    string type;
    string sha1;
    string name;
};

// Helper to collect all file paths from tree recursively
void collectFilesFromTree(const string& treeHash, const string& basePath, set<string>& files) {
    string treeContent = catFileForlog(treeHash, "-p");
    istringstream iss(treeContent);
    string line;
    
    getline(iss, line); // Skip "object is tree" line
    while (getline(iss, line)) {
        if (line.empty()) continue;
        
        CheckoutTreeEntry entry;
        istringstream lineStream(line);
        lineStream >> entry.mode >> entry.type >> entry.sha1 >> entry.name;
        
        string fullPath = basePath.empty() ? entry.name : basePath + "/" + entry.name;
        
        if (entry.type == "blob") {
            files.insert(fullPath);
        } else if (entry.type == "tree") {
            collectFilesFromTree(entry.sha1, fullPath, files);
        }
    }
}

// Retrieves a commit object based on the hash provided
CommitObject getCommitObject(const string& commitHash) {
    CommitObject commitData;
    string path = getFilePath(commitHash);
    if (!fs::exists(path)) {
        throw runtime_error("Commit not found: " + commitHash);
    }

    // Read and decompress the commit file
    string content = catFileForlog(commitHash, "-p");
    istringstream stream(content);
    string line;

    while (getline(stream, line) && !line.empty()) {
        if (line.substr(0, 5) == "tree ") {
            commitData.treeHash = line.substr(5);
        } else if (line.substr(0, 7) == "parent ") {
            commitData.parentHash= line.substr(7);
        } else if (line.substr(0, 7) == "author ") {
            commitData.author = line.substr(7);
        } else if (line.substr(0, 10) == "timestamp ") {
            commitData.timestamp = line.substr(10);
        }
    }

    // Extract commit message
    string messageContent;
    while (getline(stream, line)) {
        messageContent += line + "\n";
    }
    commitData.message = messageContent;

    return commitData;
}

// Function to check for uncommitted changes
bool hasUncommittedChanges() {
    string indexPath = ".mygit/index";
    if (!fs::exists(indexPath)) {
        return false;  // No index means no tracked files
    }
    
    // Get files from current HEAD commit (if exists)
    set<string> headFiles;
    string headPath = ".mygit/HEAD";
    if (fs::exists(headPath)) {
        ifstream headFile(headPath);
        string commitHash;
        getline(headFile, commitHash);
        
        if (!commitHash.empty() && commitHash.length() == 40) {
            try {
                CommitObject commit = getCommitObject(commitHash);
                collectFilesFromTree(commit.treeHash, "", headFiles);
            } catch (...) {
                // If HEAD commit doesn't exist, treat as empty (first commit scenario)
            }
        }
    }
    
    // Check index entries
    ifstream indexFile(indexPath);
    string line;
    bool hasChanges = false;
    
    while (getline(indexFile, line)) {
        vector<string> tokens = splitLine(line);
        if (tokens.size() >= 5) {
            string path = tokens[4];
            string indexHash = tokens[1];
            
            // Check 1: File in index but NOT in HEAD = staged addition
            if (headFiles.find(path) == headFiles.end()) {
                cerr << "  New file (staged): " << path << endl;
                hasChanges = true;
                continue;
            }
            
            // Check 2: File modified in working directory
            if (fs::exists(path)) {
                string currentHash = calculateSHA1(path);
                if (currentHash != indexHash) {
                    cerr << "  Modified: " << path << endl;
                    hasChanges = true;
                }
            } else {
                // Check 3: File deleted from working directory
                cerr << "  Deleted: " << path << endl;
                hasChanges = true;
            }
        }
    }
    
    return hasChanges;
}


// Parse tree content into entries
vector<CheckoutTreeEntry> parseTreeContent(const string& content) {
    vector<CheckoutTreeEntry> entries;
    istringstream iss(content);
    string line;
    
    getline(iss, line); // Skip "object is tree" line
    while (getline(iss, line)) {
        if (line.empty()) continue;
        
        CheckoutTreeEntry entry;
        istringstream lineStream(line);
        lineStream >> entry.mode >> entry.type >> entry.sha1 >> entry.name;
        entries.push_back(entry);
    }
    
    return entries;
}

// Function to safely create or update a file
void writeFileContent(const string& path, const string& content) {
    // Create parent directories if they don't exist
    fs::path filePath(path);
    if (filePath.has_parent_path()) {
        fs::create_directories(filePath.parent_path());
    }
    
    // Write file content
    ofstream file(path, ios::binary);
    if (!file) {
        throw runtime_error("Failed to create file: " + path);
    }
    file.write(content.data(), content.size());
}

// Recursively restore tree contents
void restoreTree(const string& treeHash, const string& basePath = "") {
    
    string treeContent=catFileForlog(treeHash, "-p");
    vector<CheckoutTreeEntry> entries = parseTreeContent(treeContent);
    
    for (const auto& entry : entries) {
        string fullPath = basePath.empty() ? entry.name : basePath + "/" + entry.name;
        
        if (entry.type == "blob") {
            // Read blob content
            string blobContent=catFileForlog(entry.sha1, "-p");
            
            // Create or update file
            writeFileContent(fullPath, blobContent);
            
            // Set file permissions
            fs::permissions(fullPath, 
                fs::perms::owner_read | fs::perms::owner_write |
                fs::perms::group_read | fs::perms::others_read);
        } 
        else if (entry.type == "tree") {
            // Create directory if it doesn't exist
            fs::create_directories(fullPath);
            // Recursively restore subtree
            restoreTree(entry.sha1, fullPath);
        }
    }
}

// Helper function to recursively build index from tree
void buildIndexFromTree(const string& treeHash, const string& basePath, vector<IndexEntry>& index) {
    string treeContent = catFileForlog(treeHash, "-p");
    vector<CheckoutTreeEntry> entries = parseTreeContent(treeContent);
    
    for (const auto& entry : entries) {
        string fullPath = basePath.empty() ? entry.name : basePath + "/" + entry.name;
        
        if (entry.type == "blob") {
            // Create index entry for this file
            IndexEntry idxEntry;
            idxEntry.mode = entry.mode;
            idxEntry.sha1 = entry.sha1;
            idxEntry.path = fullPath;
            
            // Get file stats if file exists
            struct stat st;
            if (stat(fullPath.c_str(), &st) == 0) {
                idxEntry.mtime = to_string(st.st_mtime);
                idxEntry.size = to_string(st.st_size);
            } else {
                idxEntry.mtime = "0";
                idxEntry.size = "0";
            }
            
            index.push_back(idxEntry);
        } else if (entry.type == "tree") {
            // Recursively process subdirectory
            buildIndexFromTree(entry.sha1, fullPath, index);
        }
    }
}

// Function to update index from commit's tree
void updateIndexFromTree(const string& treeHash) {
    vector<IndexEntry> newIndex;  //enter every new entery in new index
    
    // Build index from tree
    buildIndexFromTree(treeHash, "", newIndex);
    
    // Write new index file
    ofstream indexFile(".mygit/index", ios::trunc);
    if (!indexFile) {
        throw runtime_error("Failed to update index file");
    }
    
    for (const auto& entry : newIndex) {
        indexFile << entry.mode << " " << entry.sha1 << " " 
                  << entry.mtime << " " << entry.size << " " 
                  << entry.path << "\n";
    }
    
    indexFile.close();
}


// Main checkout function
bool checkoutCommit(const string& commitHash) {
    try {
        // Validate commit hash
        if (commitHash.length() != 40) {
            throw runtime_error("Invalid commit hash format");
        }

        // Check for uncommitted changes before proceeding
        cout << "Checking for uncommitted changes..." << endl;
        if (hasUncommittedChanges()) {
            throw runtime_error("Error: You have uncommitted changes.\nPlease commit or stash them before switching commits.");
        }

        // Read commit object
        CommitObject commit = getCommitObject(commitHash);
        
        // Clean working directory
        // Define patterns to skip
        vector<string> skipPatterns = {".mygit", ".cpp", "Makefile", "README.md", ".o", ".h", "bhautik","mygit"};
        
        for (const auto& entry : fs::directory_iterator(".")) {  //basically this start from root and if folder path not contain any skip pattern then it remove file
            string path = entry.path().string();
            bool shouldSkip = false;
            
            // Check if the path matches any of the skip patterns
            for (const string& pattern : skipPatterns) {
                if (path.find(pattern) != std::string::npos) {
                    shouldSkip = true;
                    break;
                }
            }
            
            // Skip the file if it matches any pattern
            if (shouldSkip) {
                continue;
            }

            // Delete everything else
            if (path != "./.mygit" && path.find(".mygit") == std::string::npos) {
                fs::remove_all(path);
            }
        }
        
        // Restore tree from commit
        restoreTree(commit.treeHash);
        
        // Update index to match new commit's tree
        cout << "Updating index..." << endl;
        updateIndexFromTree(commit.treeHash);
        
        // Update HEAD
        ofstream headFile(".mygit/HEAD");
        headFile << commitHash;
        
        return true;
    } 
    catch (const exception& e) {
        cerr << "Checkout failed: " << e.what() << endl;
        return false;
    }
}

// Function to be called from main
void handleCheckout(const string& commitHash) {
    if (!fs::exists(".mygit")) {
        cerr << "Error: .mygit folder not found. Please run './mygit init' first." << endl;
        return;
    }
    
    if (checkoutCommit(commitHash)) {
        cout << "Switched to commit " << commitHash << endl;
    }
}