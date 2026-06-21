// commit_builder.h
//
//  "commit" objects -adds WHO, WHEN, WHY

#ifndef COMMIT_BUILDER_H
#define COMMIT_BUILDER_H

#include <string>
#include <ctime>
#include "object_store.h"

class CommitBuilder {
public:
    explicit CommitBuilder(ObjectStore& store) : store_(store) {}

    // Builds a commit object. `parentHash` should be an empty string for
    std::string commit(const std::string& treeHash,
                        const std::string& parentHash,
                        const std::string& authorName,
                        const std::string& authorEmail,
                        const std::string& message) {
        std::string timestamp = currentTimestamp();

        std::string content = "tree " + treeHash + "\n";

        // Only include a parent line if there IS a parent. This mirrors
        if (!parentHash.empty()) {
            content += "parent " + parentHash + "\n";
        }

        std::string authorLine = authorName + " <" + authorEmail + "> " + timestamp;
        content += "author " + authorLine + "\n";
        content += "committer " + authorLine + "\n";
        content += "\n";        // blank line separates metadata from message
        content += message + "\n";

        return store_.writeObject("commit", content);
    }

private:
    // Produces "<unix-timestamp> <timezone-offset>"
    static std::string currentTimestamp() {
        std::time_t now = std::time(nullptr);
        return std::to_string(now) + " +0000";
    }

    ObjectStore& store_;
};

#endif // COMMIT_BUILDER_H