#include<bits/stdc++.h>
#include<filesystem>
#include "utils.h"
#include <sys/stat.h>    // Add this for struct stat
#include <sys/types.h>   // Add this for time_t and off_t
#include <sstream>       // Add this for istringstream
using namespace std;
namespace fs = std::filesystem; 

struct IndexEntry {
    string mode;
    string sha1;
    string mtime;
    string size;
    string path;
};

// Function to read index file
vector<IndexEntry> readIndex() {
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
            entry.path = tokens[4];  // Path might contain spaces, so we handle it separately
            
            entries.push_back(entry);
        }
    }
    
    return entries;
}


//write index file
void writeIndex(const vector<IndexEntry>& entries) {
    string indexPath = ".mygit/index";
    ofstream file(indexPath, ios::trunc); // Open in truncate mode , which clear the previous file content
    
    for (const auto& entry : entries) {   //add one by one entery
        file << entry.mode << " " << entry.sha1 << " "<< entry.mtime << " "<< entry.size << " "<< entry.path << "\n";
    }
}

// clear index file
void clearIndex() {
    string indexPath = ".mygit/index";
    ofstream file(indexPath, ios::trunc); // This will clear the file
    file.close();
}

// Function to add a single file to index
void addFileToIndex(const string& path, vector<IndexEntry>& entries) {
    fs::path filePath(path);
    if (!fs::exists(filePath) || !fs::is_regular_file(filePath)) {
        return;
    }
    if(path.find(".mygit")!=string::npos || path.find("mygit")!= string::npos){
            return;
        }
    // Get file stats
    struct stat st;
    stat(path.c_str(), &st);

    // Calculate SHA-1 of file content
    string sha1 = calculateSHA1(path);
    
    // Store the file in objects
    storeToObject(sha1, path);

    // Create new index entry
    IndexEntry newEntry;
    newEntry.mode = "100644";  // Regular file mode
    newEntry.sha1 = sha1;
    newEntry.path = path;

    newEntry.mtime = to_string(st.st_mtime);
    newEntry.size = to_string(st.st_size);

    // Update or add the entry
    bool found = false;
    for (auto& entry : entries) {   //this handle if old file exist then it just update one entery.
        if (entry.path == path) {
            entry = newEntry;
            found = true;
            break;
        }
    }
    
    if (!found) {
        entries.push_back(newEntry);
    }
}

void addDirectoryToIndex(const fs::path& dirPath, vector<IndexEntry>& entries) {  //"home/folder/test.txt" & vector of index entery
    // Using recursive_directory_iterator with options to handle permission errors.
    fs::recursive_directory_iterator dirIt(dirPath, fs::directory_options::skip_permission_denied);   //skip those file whose permission is denied.
    
    for (const auto& entry : dirIt) {   //this is iterator
        // Get the relative path from the current directory.
        fs::path relativePath = fs::relative(entry.path(), fs::current_path());
        string pathStr = relativePath.string();
        if(pathStr.find(".mygit")!=string::npos || pathStr.find("mygit")!= string::npos){ //skip .mygit folder
            continue;
        }

        // Skip .mygit folder and its contents.
        if (pathStr.find(".mygit") != string::npos) {
            if (entry.is_directory()) {
                dirIt.disable_recursion_pending(); // Skip recursing into .mygit directory.
            }
            continue;
        }
        
        // Only add regular files.
        if (fs::is_regular_file(entry)) {
            addFileToIndex(pathStr, entries);
        }
    }
}


// Modified main add function
void handle_add_Command(const vector<string>& paths) {  //"home/folder/test.txt" pass this
    if (!fs::exists(".mygit")) {
        cout << "Error: .mygit folder not found. Please run 'mygit init' first.\n";
        return;
    }

    // Read existing index entries to preserve previous staged files
    vector<IndexEntry> entries = readIndex();

    if (paths.size() == 1 && paths[0] == ".") {
        // Add all files in current directory
        addDirectoryToIndex(".", entries);
    } else {
        // Add specific files/directories
        for (const string& path : paths) {
            if (fs::is_directory(path)) {
                addDirectoryToIndex(path, entries);
            } else {
                addFileToIndex(path, entries);   
            }
        }
    }

    // Write new index
    writeIndex(entries);
}



//Input Type	Example	Behavior	Result
// Directory	"home"      	Iterates recursively, adds all files as "home/file.txt"	✅ Works
// Nested Dir	"home/hello"	Iterates recursively, adds as "home/hello/file.txt"	✅ Works
// File Path	"home/test.txt"	NOT called - goes to addFileToIndex instead	⚠️ N/A
// Current Dir	"."	            Iterates all files, adds with relative paths	✅ Works
// Wrong Path	"test.txt"      (when in home)	NOT called - addFileToIndex fails silently	❌ Fails
