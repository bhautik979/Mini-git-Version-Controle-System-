#include<bits/stdc++.h>
#include <filesystem>
#include "utils.h"
using namespace std;
namespace fs = std::filesystem; 

// Structure for a tree entry
struct TreeEntry {
    string mode; // e.g., "100644" for file, "40000" for directory
    string name; // Name of the file or directory
    string sha1; // SHA-1 hash of the object
    string type;
};

//write tree command
string writeTree(const string& currentPath) {
    vector<TreeEntry> entries;

    // Iterate through the contents of the current directory
    for (const auto& entry : fs::directory_iterator(currentPath)) {
        TreeEntry treeEntry;
        treeEntry.name = entry.path().filename().string();
        vector<string> ignore={
            ".mygit"
        };
        // if(treeEntry.name==".mygit" || treeEntry.name== ""){
        //     continue;
        // }
        for(auto it:ignore){
            if(treeEntry.name.find(it)!=std::string::npos){
                continue;
            }
        }
        if (entry.is_directory()) {
            // If it's a directory, recursively call writeTree and get the SHA-1
            string subTreeHash = writeTree(entry.path());
            treeEntry.mode = "040000"; // Directory mode
            treeEntry.sha1 = subTreeHash;
            treeEntry.type="tree";
        } else if (entry.is_regular_file()) {
            // If it's a file, calculate its SHA-1 and prepare the entry
            string sha1 = calculateSHA1(entry.path().string());
            storeToObject(sha1, entry.path().string());
            treeEntry.mode = "100644"; // File mode
            treeEntry.sha1 = sha1;
            treeEntry.type="blob";
        }
        entries.push_back(treeEntry);
    }

    // Create the tree object representation
    string treeData;
    for (const auto& entry : entries) {
        treeData += entry.mode + " "+ entry.type+" "+ entry.sha1+" "+ entry.name + "\n";
    }

    // Calculate SHA-1 for the tree data
    //here you have to create folder
    // cout<<"Tree data:"<<treeData<<endl;
    treeData="object is tree \n"+treeData;
    string treeHash = calculateSHA1ForData(treeData);

    // cout<<"Last"<<endl;
    storeToTreeObject(treeHash, treeData, "tree"); // Store the tree object
    // cout<<"stored"<<endl;

    return treeHash; // Return the SHA-1 of the tree
}
