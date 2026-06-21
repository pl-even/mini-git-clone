// tree_builder.h
//
//   Format for Tree:
//   tree <size>\0<mode> <name>\0<20 raw bytes of hash><mode> <name>\0<20 raw bytes of hash>...
//


#ifndef TREE_BUILDER_H
#define TREE_BUILDER_H

#include <string>
#include <vector>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include "object_store.h"

namespace fs = std::filesystem;

class TreeBuilder {
public:
    explicit TreeBuilder(ObjectStore& store) : store_(store) {}

    // Builds a tree object for the given directory and returns its hash.
    // `skipDirs` lets us ignore things like ".minigit" itself.
    std::string buildTree(const std::string& dirPath, const std::vector<std::string>& skipDirs) {
        struct Entry {
            std::string mode;
            std::string name;
            std::string hash; // stored as hex for now (simpler than real Git's binary form)
        };

        std::vector<Entry> entries;

        //  walk the directory's immediate children 
        for (const auto& dirEntry : fs::directory_iterator(dirPath)) {
            std::string name = dirEntry.path().filename().string();

            // Skip .minigit itself and any other ignored folders.
            if (std::find(skipDirs.begin(), skipDirs.end(), name) != skipDirs.end()) {
                continue;
            }

            if (dirEntry.is_directory()) {
                // Recursive case: build the subtree first, then record it
                std::string subtreeHash = buildTree(dirEntry.path().string(), skipDirs);
                entries.push_back({"040000", name, subtreeHash});
            } else if (dirEntry.is_regular_file()) {
                std::string content = readFile(dirEntry.path().string());
                std::string blobHash = store_.writeObject("blob", content);
                entries.push_back({"100644", name, blobHash});
            }
        }

        // sort entries by name. This is essential - it guarantees
        std::sort(entries.begin(), entries.end(),
                  [](const Entry& a, const Entry& b) { return a.name < b.name; });

        // assemble the tree's content string.
        // Format per entry: "<mode> <name>\0<hash-as-hex-for-simplicity>"
        std::string content;
        for (const auto& e : entries) {
            content += e.mode + " " + e.name + '\0' + e.hash;
        }

        // store it as a "tree" object, same mechanism as blobs.
        return store_.writeObject("tree", content);
    }

private:
    static std::string readFile(const std::string& path) {
        std::ifstream in(path, std::ios::binary);
        std::ostringstream ss;
        ss << in.rdbuf();
        return ss.str();
    }

    ObjectStore& store_;
};

#endif // TREE_BUILDER_H