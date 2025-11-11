#include<filesystem>
#include<iostream>
using namespace std;
namespace fs = std::filesystem;
void initRepo() {

    // Check if the .mygit directory already exists
    if (fs::exists("mygitDir")) {   //check file exist or not in current working directory
        cout << "Repository already initialized.\n";
    } else {

        // Define the .mygit directory and its subdirectories
        string mygitDir = ".mygit";
        string branchesDir = mygitDir + "/Logs";  //HEAD contain data for all branches and: This file logs every movement of HEAD, no matter which branch you’re on, in logs/ref/heads:Each file logs the commit history of that specific branch
        string hooksDir = mygitDir + "/Hooks";
        string infoDir = mygitDir + "/Info";  //exclude folder locally say to whome ignore
        string objectsDir = mygitDir + "/Objects"; //store all objects(blobs,trees,commits)
        string refsDir = mygitDir + "/Refs"; //store pointer to commit object for all branches(local+remote)+tags

        // Create the .mygit directory and subdirectories
        fs::create_directory(mygitDir);
        fs::create_directory(branchesDir);
        fs::create_directory(hooksDir);
        fs::create_directory(infoDir);
        fs::create_directory(objectsDir);
        fs::create_directory(refsDir);

        cout << "Initialized empty repository in " << fs::absolute(mygitDir) << "\n";
    }
}