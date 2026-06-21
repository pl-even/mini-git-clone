// index.h
//
// The staging area 

#ifndef INDEX_H
#define INDEX_H

#include <string>
#include <map>
#include <fstream>
#include <sstream>
#include <iostream>

class Index {
public:
    explicit Index(const std::string& gitDir) : indexPath_(gitDir + "/index") {
        load();
    }

    // Stages a file: records that `filename` should map to `blobHash`.
    void add(const std::string& filename, const std::string& blobHash) {
        entries_[filename] = blobHash;
        save();
    }

    // Removes a file from staging (not used yet, but useful later for
    // something like "minigit reset" or "minigit rm --cached").
    void remove(const std::string& filename) {
        entries_.erase(filename);
        save();
    }

    // Returns everything currently staged - this is what `commit` will
    // turn into a tree object.
    const std::map<std::string, std::string>& entries() const {
        return entries_;
    }

    // Clears the staging area 
    void clear() {
        entries_.clear();
        save();
    }

    bool empty() const {
        return entries_.empty();
    }

private:
    // Loads the index file from disk into entries_. If the file doesn't
    // exist yet , just start
    // with an empty staging area - that's not an error.
    void load() {
        std::ifstream in(indexPath_);
        if (!in) return; // no index file yet - nothing to load

        std::string line;
        while (std::getline(in, line)) {
            if (line.empty()) continue;
            std::istringstream iss(line);
            std::string hash, filename;
            iss >> hash >> filename;
            entries_[filename] = hash;
        }
    }

    // Writes entries_ back out to disk
    void save() {
        std::ofstream out(indexPath_, std::ios::trunc);
        for (const auto& [filename, hash] : entries_) {
            out << hash << " " << filename << "\n";
        }
    }

    std::string indexPath_;
    std::map<std::string, std::string> entries_;
};

#endif // INDEX_H