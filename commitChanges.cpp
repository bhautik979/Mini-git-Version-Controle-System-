#include <ctime>
#include <iostream>
#include <string>
#include <sstream>
#include <filesystem>
#include <cstdlib>  
#include <fstream>
#include <map>
#include <algorithm>  // For sort and count
#include "utils.h"
using namespace std;
namespace fs = std::filesystem;

// Structure for index entry
struct IndexEntry {
    string mode;
    string sha1;
    string mtime;
    string size;
    string path;
};

// Structure for tree entry
struct TreeEntry {
    string mode;
    string type;
    string sha1;
    string name;
};

vector<IndexEntry> readIndexforCommit() {
    vector<IndexEntry> entries;
    string indexPath = ".mygit/index";
    
    if (!fs::exists(indexPath)) {
        return entries;
    }

    ifstream file(indexPath);
    string line;

    while (getline(file, line)) {
        vector<string> tokens = splitLine(line);
        if (tokens.size() >= 5) {
            IndexEntry entry;
            entry.mode = tokens[0];
            entry.sha1 = tokens[1];
            entry.mtime = tokens[2];
            entry.size = tokens[3];
            entry.path = tokens[4];
            entries.push_back(entry);
        }
    }
    return entries;
}

string createTreeForDirectory(const string& dirPath, const map<string, vector<TreeEntry>>& dirTree) {
    string treeContent = "object is tree\n";
    
    // Get entries for this directory
    auto it = dirTree.find(dirPath);
    if (it != dirTree.end()) {
        for (const auto& entry : it->second) {
            treeContent += entry.mode + " " + entry.type + " " + entry.sha1 + " " + entry.name + "\n";
        }
    }

    // Store and return hash
    // cout<<endl<<"Tree content"<<treeContent<<endl;
    string treeHash = calculateSHA1ForData(treeContent);
    storeToTreeObject(treeHash, treeContent, "tree");
    return treeHash;
}

string createTree(const string& dirPath,map<string, vector<TreeEntry>> dirTree) {
    string treeContent = "object is tree\n";
    vector<TreeEntry> dirEntries = dirTree[dirPath]; // Current directory entries

    // Process subdirectories within `dirPath`
    for (const auto& [path, entries] : dirTree) {
        if (path != dirPath && path.find(dirPath + "/") == 0) {
            size_t nextSlash = path.find('/', dirPath.length() + 1);
            if (nextSlash == string::npos || nextSlash == dirPath.length() + 1) {
                TreeEntry subDirEntry;
                subDirEntry.mode = "040000";
                subDirEntry.type = "tree";
                subDirEntry.sha1 = createTree(path,dirTree); // Recursive call for subdirectory
                subDirEntry.name = fs::path(path).filename().string();
                dirEntries.push_back(subDirEntry);
            }
        }
    }

    // Construct tree content from all entries
    for (const auto& entry : dirEntries) {
        treeContent += entry.mode + " " + entry.type + " " + entry.sha1 + " " + entry.name + "\n";
    }

    // Calculate SHA1 hash for the tree and store it
    string treeHash = calculateSHA1ForData(treeContent);
    storeToTreeObject(treeHash, treeContent, "tree");
    return treeHash;
}

// Function to create tree from index entries
string createTreeFromIndex(const vector<IndexEntry>& entries) {
    // Map to store directory structure: <directory path, vector of entries>
    map<string, vector<TreeEntry>> dirTree;
    
    // First pass: organize files into their directories
    for (const auto& entry : entries) {
        fs::path filePath(entry.path);
        string dirPath = filePath.parent_path().string();  //get parent path
        
        TreeEntry treeEntry;
        treeEntry.mode = entry.mode;
        treeEntry.type = "blob";
        treeEntry.sha1 = entry.sha1;
        treeEntry.name = filePath.filename().string();  //get file name
        
        if (dirPath.empty()) {
            // Root directory files
            dirTree["."].push_back(treeEntry);  //tree entry means file entry
        } else {
            // Files in subdirectories
            dirTree[dirPath].push_back(treeEntry);
        }
    }

    //map contain key: file path and value:vector of files available in that directory.
    
    // Second pass: create trees for subdirectories and add them to parent directories
    
    // Sort directories by depth (deepest first) to process bottom-up
    vector<string> sortedDirs;
    for (const auto& [dirPath, _] : dirTree) {
        if (dirPath != ".") {
            sortedDirs.push_back(dirPath);
        }
    }
    
    // Sort by depth (count '/' characters) - deepest directories first
    sort(sortedDirs.begin(), sortedDirs.end(), [](const string& a, const string& b) {
        int depthA = count(a.begin(), a.end(), '/');
        int depthB = count(b.begin(), b.end(), '/');
        return depthA > depthB;  // Greater depth comes first
    });
    
    // Create trees from bottom up (deepest directories first)
    for (const string& dirPath : sortedDirs) {
        string treeHash = createTreeForDirectory(dirPath, dirTree);  //this create tree for given directory path and return tree object
            
            // Add this tree to its parent directory
            fs::path parentPath = fs::path(dirPath).parent_path();  //here find parent directory
            string parentDir = parentPath.string();
            if (parentDir.empty()) parentDir = ".";
            
            TreeEntry dirEntry;
            dirEntry.mode = "040000";
            dirEntry.type = "tree";
            dirEntry.sha1 = treeHash;
            dirEntry.name = fs::path(dirPath).filename().string();
            
            dirTree[parentDir].push_back(dirEntry);
    }
    
    // Finally, create and return root tree hash
    return createTreeForDirectory(".", dirTree);
}

struct Commit {
    string treeHash;
    string parentHash;
    string author;
    time_t timestamp;
    string message;
};

// Function to get previous commit hash from HEAD
string getPreviousCommit() {
    string headPath = ".mygit/HEAD";
    if (!fs::exists(headPath)) {
        return "";
    }
    
    ifstream headFile(headPath);
    string commitHash;
    getline(headFile, commitHash);
    return commitHash;
}


// Function to create commit object
string createCommit(const string& treeHash, const string& message) {
    Commit commit;  // Commit object to hold commit details
    commit.treeHash = treeHash;
    
    // Retrieve the parent hash from HEAD
    commit.parentHash = getPreviousCommit();
    
    // Get author information from environment or use a default value
    char* envUser = getenv("USER");
    commit.author = envUser ? string(envUser) : "unknown";
    
    // Set timestamp
    commit.timestamp = time(nullptr);
    
    // Assign commit message
    commit.message = message;
    
    // Construct commit content as a string
    string commitContent = "object is commit\n";
    commitContent += "tree " + commit.treeHash + "\n";
    if (!commit.parentHash.empty()) {
        commitContent += "parent " + commit.parentHash + "\n";
    }
    commitContent += "author " + commit.author + "\n";
    commitContent += "timestamp " + to_string(commit.timestamp) + "\n\n";
    commitContent += commit.message + "\n";
    
    // Calculate SHA1 for commit content
    string commitHash = calculateSHA1ForData(commitContent);
    
    // Store commit object in tree
    storeToTreeObject(commitHash, commitContent, "commit");
    
    // Update HEAD reference with new commit hash
    string headPath = ".mygit/HEAD";
    ofstream headFile(headPath);
    if (headFile.is_open()) {
        headFile << commitHash;
        headFile.close();
    }
    
    return commitHash;
}

// Main commit function
string  commitChanges(vector<string>& args) {
    // Check if Index exists
    if (!fs::exists(".mygit/index")) {
        cerr << "Error: Nothing to commit (create/copy files and use 'mygit add' to track)\n";
        return "";
    }
    
    // Read index entries
    vector<IndexEntry> indexEntries = readIndexforCommit();
    if (indexEntries.empty()) {
        cerr << "Error: No files added to commit\n";
        return "";
    }
    
    // Create tree from index entries
    string treeHash = createTreeFromIndex(indexEntries);
    
    string message;
    if (args.size() >= 2 && args[0] == "-m") {
        // Commit with message provided via -m
        message = args[1];
    } else {
        // Get commit message from editor
        message = "Default Commit";
    }   
    if (message.empty()) {
        cout << "Aborting commit due to empty commit message.\n";
        return "";
    }
    
    // Create commit object
    string commitHash = createCommit(treeHash, message);
    return commitHash;
}