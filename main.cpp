#include <iostream>
#include <filesystem>
#include <string>
#include <openssl/sha.h>
#include <fstream>
#include <zlib.h>
#include <vector>
#include<bits/stdc++.h>
#include "utils.h"

using namespace std;
namespace fs = std::filesystem; 

struct IndexEntry {
    string mode;           // File mode (100644 for regular file)
    string sha1;           // SHA-1 hash of the file content
    string path;           // File path
    time_t mtime;         // Last modified time
    size_t size;           // File size
};

//GET FILR NAME FOR lsFile Command
vector<std::string> fileToken(const string& data) {
    std::vector<std::string> filenames;
    std::string line;
    size_t start = 0;
    size_t end = data.find('\n');

    while (end != std::string::npos) {
        line = data.substr(start, end - start);
        size_t lastSpace = line.rfind(' ');

        if (lastSpace != std::string::npos) {
            std::string filename = line.substr(lastSpace + 1);
            filenames.push_back(filename);
        }

        start = end + 1;
        end = data.find('\n', start);
    }

    if (start < data.length()) {
        line = data.substr(start);
        size_t lastSpace = line.rfind(' ');
        if (lastSpace != std::string::npos) {
            std::string filename = line.substr(lastSpace + 1);
            filenames.push_back(filename);
        }
    }

    return filenames;
}


//lsFile command
void lsFile(const string& sha1, const string& flag="Default") {
    string objectFilePath = getFilePath(sha1);
    FILE* file = fopen(objectFilePath.c_str(), "rb");
    // cout<<objectFilePath<<endl;
    if (!file) {
        cout << "File does not exist.\n";
        return;
    }

    // Initialize zlib stream
    z_stream strm;
    strm.zalloc = Z_NULL;   //pointer to function shows allocate memory for the zlib internal state,Z_NULL means that zlib will use the default memory allocation functions
    strm.zfree = Z_NULL;  //pointer to a function used to free memory allocated by zalloc,NULL means use default function
    strm.opaque = Z_NULL;  // pointer to user-defined data that can be used in custom allocation functions,Z_NULL here since default functions are used
    strm.avail_in = 0;   //number of input bytes available for decompression
    strm.next_in = Z_NULL;  //pointer to the input data

    if (inflateInit(&strm) != Z_OK) {    //initialize Z-stream 
        cerr << "Failed to initialize decompression\n";
        fclose(file);
        return;
    }

    // Buffer sizes
    const size_t chunkSize = 16384; // 16KB chunks for reading
    vector<Bytef> inBuffer(chunkSize);   //read from compressed file
    vector<Bytef> outBuffer(chunkSize);   //zlib produce during decomposition
    string header;
    bool headerFound = false;
    std::string content;

    // Read and decompress in chunks
    int ret;   //variable to store output of inflat operation.
    do {
        strm.avail_in = fread(inBuffer.data(), 1, chunkSize, file);    //avail_in is store number of input bytes available for decompression
        
        if (ferror(file)) {    //check condition is there any error occure during the last file operation, if yes then terminate
            inflateEnd(&strm);
            fclose(file);
            cerr << "Error reading file\n";
            return;
        }

        if (strm.avail_in == 0) {            //means 0 byte are available
            break;
        }

        strm.next_in = inBuffer.data();           //pointer where i want to initialize?

        // Decompress chunks until input is exhausted
        do {
            strm.avail_out = chunkSize;        //16 KB
            strm.next_out = outBuffer.data();    //output buffer

            ret = inflate(&strm, Z_NO_FLUSH);  //this will take input from strm.next_in and store output in strm.next_out., Z_NO_FLUSH means no need to flush previous data
            //                         input data is not in proper formate      //not enough memory
            if (ret == Z_NEED_DICT || ret == Z_DATA_ERROR || ret == Z_MEM_ERROR) {  //This indicates that the decompression operation requires a dictionary to proceed, but none was provided. This situation typically arises with certain compression formats that rely on a predefined dictionary for decompression.
                inflateEnd(&strm);
                fclose(file);
                cerr << "Decompression failed\n";
                return;
            }

            size_t have = chunkSize - strm.avail_out;    //how many byte data produced in last call,, how many byte are remaining in output buffer
            string chunk = string(reinterpret_cast<char*>(outBuffer.data()), have);  //contain string of last buffer.

            if (!headerFound) {  //as of now we dont get header line
                size_t newlinePos = chunk.find('\n');
                if (newlinePos != string::npos) {
                    header = chunk.substr(0, newlinePos + 1);
                    content += chunk.substr(newlinePos + 1);
                    headerFound = true;
                } else {
                    header += chunk;
                }
                // cout<<header<<endl;
            } else {
                if (header.find("tree") == string::npos) {
                    cout<<"Object is not tree object"<<endl;
                    return;
                }
                content += chunk;
            }

        } while (strm.avail_out == 0);

    } while (ret != Z_STREAM_END);


    //we got header and file content.
    inflateEnd(&strm);
    fclose(file);


    vector<string> fileName=fileToken(content);
    if(flag=="Default"){
        cout<<content<<endl;
    }
    if(flag=="--name-only"){
      for(auto it:fileName){
         cout<<it<<endl;
      }
    } 
}



int main(int argc, char* argv[]) {

    if (string(argv[1]) == "init" && argc == 2) {
        initRepo();
    }

    else if(string(argv[1]) == "hash-object" && (argc ==3 || argc==4)){

        if (!fs::exists(".mygit")) {
        cerr << "Error: .mygit folder not found. Please run './mygit init' first.\n";
        return 1;
        }
                
        else if(string(argv[2])==string("-w")){   //print hash and store object
               if (filesystem::exists(argv[3])){
                    string sha1=calculateSHA1(string(argv[3]));
                    storeToObject(sha1,string(argv[3]));
                    cout<<sha1<<endl;
                    }
                    else{
                        cout << "File does not exist.\n";
                    }
                }     
        else{  //print hash

               if (filesystem::exists(argv[2])){
                    string sha1=calculateSHA1(string(argv[2]));
                    cout<<sha1<<endl;
                    }

                    else{
                        cout << "File does not exist.\n";
                    }

            }             
        }

    else if(string(argv[1]) == "cat-file" && argc==4){
        if (!fs::exists(".mygit")) {
        cout << "Error: .mygit folder not found. Please run './mygit init' first.\n";
        return 1;
        }
        else{
                string filePath=getFilePath(string(argv[3]));
                if (filesystem::exists(filePath)){
                    catFile(string(argv[3]),string(argv[2]));
                }
                else{
                    cout<<"File not Exist"<<endl;
                }
        }
    }

    else if(string(argv[1])=="write-tree" && argc==2){
        if (!fs::exists(".mygit")) {
        cout << "Error: .mygit folder not found. Please run './mygit init' first.\n";
        return 1;
        }
       else {
            fs::path currentPath = fs::current_path();
            string treeHash = writeTree(currentPath);   //create tree
            cout << treeHash << endl;
        }
    }

   else if((string(argv[1]) == "ls-tree") && (argc==4 || argc==3)){
        if (!fs::exists(".mygit")) {
            cerr << "Error: .mygit folder not found. Please run './mygit init' first.\n";
            return 1;
        }
        else{
                if(argc==4){
                   lsFile(argv[3],argv[2]);
                }
                else if(argc==3){
                    string filePath=getFilePath(string(argv[2]));
                    if (filesystem::exists(filePath)){
                        lsFile(string(argv[2]));
                    }
                    else{
                        cout<<"File not Exist"<<endl;
                    }
                }
            }
    }

    else if (string(argv[1]) == "add") {
        if (!fs::exists(".mygit")) {
            cout << "Error: .mygit folder not found. Please run './mygit init' first.\n";
            return 1;
        }
        if (argc < 3) {
            cout << "Usage: mygit add <file/folder>\n";
            return 1;
        }
        vector<string> paths;
        //Get all folder name.
        for (int i = 2; i < argc; i++) {
            paths.push_back(argv[i]);
        }
        handle_add_Command(paths);    //pass all file/folder name
    }

    else if(string(argv[1]) == "commit") {
        if (!fs::exists(".mygit")) {
            cerr << "Error: .mygit folder not found. Please run './mygit init' first.\n";
            return 1;
        }
        
        vector<string> commitArgs;
        string commitHash;

        if(argc>2){
            for (int i = 2; i < argc; i++) {
            commitArgs.push_back(argv[i]);
            }      
            commitHash = commitChanges(commitArgs);
        }
        else{
            commitHash=commitChanges(commitArgs);
        }
        
        if (!commitHash.empty()) {
            cout <<commitHash  <<endl<<"Committed successfully\n";
        }
    }

    else if (string(argv[1]) == "log") {
       if (!fs::exists(".mygit")) {
            cerr << "Error: .mygit folder not found. Please run './mygit init' first.\n";
            return 1;
        }
        logCommand();
    }
    
    else if(string(argv[1])=="checkout") {
    if (argc != 3) {
        cout << "Usage: ./mygit checkout <commit-hash>" << endl;
        return 1;
    }
    handleCheckout(argv[2]);
    }
    
    else {
       cout << "Usage: Enter proper command\n";
    }
    return 0;
} 
