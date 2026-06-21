// object_store.h

#ifndef OBJECT_STORE_H
#define OBJECT_STORE_H

#include <string>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <stdexcept>
#include "sha1.h"

namespace fs = std::filesystem;

class ObjectStore {
public:
    explicit ObjectStore(const std::string& gitDir) : gitDir_(gitDir) {}

    // Writes `content` as an object of the given `type` ("blob", "tree", or
    // "commit"). Returns the resulting SHA-1 hash, which is how this object
    // will be referred to everywhere else (trees, commits, refs).
    std::string writeObject(const std::string& type, const std::string& content) {
        // Build the Git-style header: "<type> <byte length>\0"
        std::string header = type + " " + std::to_string(content.size()) + '\0';
        std::string full = header + content;

        // The hash is computed over header+content together
        std::string hash = SHA1::hash(full);

        std::string dir = gitDir_ + "/objects/" + hash.substr(0, 2);
        std::string path = dir + "/" + hash.substr(2);

        fs::create_directories(dir);

        if (!fs::exists(path)) {
            std::ofstream out(path, std::ios::binary);
            out.write(full.data(), full.size());
        }

        return hash;
    }

    struct ObjectData {
        std::string type;
        std::string content;
    };

    ObjectData readObject(const std::string& hash) {
        std::string path = gitDir_ + "/objects/" + hash.substr(0, 2) + "/" + hash.substr(2);

        if (!fs::exists(path)) {
            throw std::runtime_error("Object not found: " + hash);
        }

        std::ifstream in(path, std::ios::binary);
        std::ostringstream ss;
        ss << in.rdbuf();
        std::string full = ss.str();

        // Parse header: "<type> <size>\0<content>"
        size_t spacePos = full.find(' ');
        size_t nullPos = full.find('\0');

        ObjectData data;
        data.type = full.substr(0, spacePos);
        data.content = full.substr(nullPos + 1);
        return data;
    }

private:
    std::string gitDir_;
};

#endif // OBJECT_STORE_H