#include<iostream>
#include <zlib.h>
#include <string>
#include <vector>
#include "utils.h"
using namespace std;
void catFile(const string& sha1, const string& flag) {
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
    string content;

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
            } else {
                content += chunk;
            }

        } while (strm.avail_out == 0);

    } while (ret != Z_STREAM_END);


    //we got header and file content.
    inflateEnd(&strm);
    fclose(file);

    // Process based on flag
    if (flag == "-p") {
        // cout << header; // Print header
        cout << content; // Print content
    } else if (flag == "-t") {
        // Extract type from header (assuming header format "object is <type>")
        size_t typeStart = header.find("is ") + 3;
        size_t typeEnd = header.find('\n', typeStart);
        cout << header.substr(typeStart, typeEnd - typeStart) << endl;
    } else if (flag == "-s") {
        // Print size of content
        cout << content.size() << endl;
    } else {
        cout << "Invalid flag. Use -p, -t, or -s\n";
    }
}


string catFileForlog(const string& sha1, const string& flag) {
    string objectFilePath = getFilePath(sha1);
    FILE* file = fopen(objectFilePath.c_str(), "rb");
    // cout<<objectFilePath<<endl;
    if (!file) {
        cout << "File does not exist.\n";
        return "";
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
        return "";
    }

    // Buffer sizes
    const size_t chunkSize = 16384; // 16KB chunks for reading
    vector<Bytef> inBuffer(chunkSize);   //read from compressed file
    vector<Bytef> outBuffer(chunkSize);   //zlib produce during decomposition
    string header;
    bool headerFound = false;
    string content;

    // Read and decompress in chunks
    int ret;   //variable to store output of inflat operation.
    do {
        strm.avail_in = fread(inBuffer.data(), 1, chunkSize, file);    //avail_in is store number of input bytes available for decompression
        
        if (ferror(file)) {    //check condition is there any error occure during the last file operation, if yes then terminate
            inflateEnd(&strm);
            fclose(file);
            cerr << "Error reading file\n";
            return "";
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
                return"";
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
            } else {
                content += chunk;
            }

        } while (strm.avail_out == 0);

    } while (ret != Z_STREAM_END);


    //we got header and file content.
    inflateEnd(&strm);
    fclose(file);

    // Process based on flag
    if (flag == "-p") {
        // cout << header; // Print header
        return content; // Print content
    } 
    return "";
}
