// main.cpp
//
// The command-line entry point for mini-git.
// Supports: init, hash-object, cat-file, add, commit, log

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include "repository.h"
#include "object_store.h"
#include "index.h"
#include "tree_builder.h"
#include "commit_builder.h"

static std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Could not open file: " + path);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

static void cmdInit() {
    Repository::init(".");
}

static void cmdHashObject(const std::string& filePath, bool write) {
    std::string content = readFile(filePath);
    if (write) {
        std::string gitDir = Repository::findGitDir();
        ObjectStore store(gitDir);
        std::cout << store.writeObject("blob", content) << "\n";
    } else {
        std::string header = "blob " + std::to_string(content.size()) + '\0';
        std::cout << SHA1::hash(header + content) << "\n";
    }
}

static void cmdCatFile(const std::string& hash) {
    std::string gitDir = Repository::findGitDir();
    ObjectStore store(gitDir);
    auto data = store.readObject(hash);
    std::cout << data.content;
}

// --- Stage a file ---
static void cmdAdd(const std::string& filePath) {
    std::string gitDir = Repository::findGitDir();
    ObjectStore store(gitDir);
    Index index(gitDir);

    std::string content = readFile(filePath);
    std::string hash = store.writeObject("blob", content);

    index.add(filePath, hash);
    std::cout << "Staged " << filePath << " (" << hash << ")\n";
}

// --- Helpers for reading/writing the current branch's commit hash ---

static std::string getCurrentBranchRef(const std::string& gitDir) {
    std::ifstream head(gitDir + "/HEAD");
    std::string line;
    std::getline(head, line);
    std::string prefix = "ref: ";
    return line.substr(prefix.size()); // -> "refs/heads/main"
}

static std::string getCurrentCommitHash(const std::string& gitDir) {
    std::string ref = getCurrentBranchRef(gitDir);
    std::ifstream branchFile(gitDir + "/" + ref);
    if (!branchFile) return "";

    std::string hash;
    branchFile >> hash;
    return hash;
}

static void setCurrentCommitHash(const std::string& gitDir, const std::string& hash) {
    std::string ref = getCurrentBranchRef(gitDir);
    std::ofstream branchFile(gitDir + "/" + ref);
    branchFile << hash << "\n";
}

// --- Commit everything currently staged ---
static void cmdCommit(const std::string& message) {
    std::string gitDir = Repository::findGitDir();
    ObjectStore store(gitDir);
    Index index(gitDir);

    if (index.empty()) {
        std::cout << "Nothing staged to commit. Use 'minigit add <file>' first.\n";
        return;
    }

    std::string treeContent;
    for (const auto& [filename, hash] : index.entries()) {
        treeContent += "100644 " + filename + '\0' + hash;
    }
    std::string treeHash = store.writeObject("tree", treeContent);

    std::string parentHash = getCurrentCommitHash(gitDir);

    CommitBuilder commitBuilder(store);
    std::string commitHash = commitBuilder.commit(
        treeHash, parentHash, "Akshay Kapoor", "akshaykapur837@gmail.com", message
    );

    setCurrentCommitHash(gitDir, commitHash);
    index.clear();

    std::cout << "Committed as " << commitHash << "\n";
    if (!parentHash.empty()) {
        std::cout << "Parent: " << parentHash << "\n";
    }
}

// --- Walk the commit chain and print history, most recent first ---
static void cmdLog() {
    std::string gitDir = Repository::findGitDir();
    ObjectStore store(gitDir);

    std::string currentHash = getCurrentCommitHash(gitDir);
    if (currentHash.empty()) {
        std::cout << "No commits yet.\n";
        return;
    }

    while (!currentHash.empty()) {
        auto data = store.readObject(currentHash);
        std::string content = data.content;

        std::istringstream iss(content);
        std::string line;
        std::string parentHash, authorLine, message;
        bool inMessage = false;
        std::ostringstream msgStream;

        while (std::getline(iss, line)) {
            if (inMessage) {
                msgStream << line << "\n";
            } else if (line.rfind("parent ", 0) == 0) {
                parentHash = line.substr(7);
            } else if (line.rfind("author ", 0) == 0) {
                authorLine = line.substr(7);
            } else if (line.empty()) {
                inMessage = true;
            }
        }
        message = msgStream.str();

        std::cout << "commit " << currentHash << "\n";
        std::cout << "Author: " << authorLine << "\n";
        std::cout << "\n    " << message << "\n";

        currentHash = parentHash;
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: minigit <command> [args]\n";
        return 1;
    }

    std::string command = argv[1];

    try {
        if (command == "init") {
            cmdInit();
        } else if (command == "hash-object") {
            bool write = false;
            std::string file;
            for (int i = 2; i < argc; ++i) {
                std::string arg = argv[i];
                if (arg == "-w") write = true;
                else file = arg;
            }
            if (file.empty()) {
                std::cerr << "Usage: minigit hash-object [-w] <file>\n";
                return 1;
            }
            cmdHashObject(file, write);
        } else if (command == "cat-file") {
            if (argc < 3) {
                std::cerr << "Usage: minigit cat-file <hash>\n";
                return 1;
            }
            cmdCatFile(argv[2]);
        } else if (command == "add") {
            if (argc < 3) {
                std::cerr << "Usage: minigit add <file>\n";
                return 1;
            }
            cmdAdd(argv[2]);
        } else if (command == "commit") {
            std::string message;
            for (int i = 2; i < argc; ++i) {
                if (std::string(argv[i]) == "-m" && i + 1 < argc) {
                    message = argv[i + 1];
                }
            }
            if (message.empty()) {
                std::cerr << "Usage: minigit commit -m \"message\"\n";
                return 1;
            }
            cmdCommit(message);
        } else if (command == "log") {
            cmdLog();
        } else {
            std::cerr << "Unknown command: " << command << "\n";
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}