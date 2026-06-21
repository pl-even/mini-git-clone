// repository.h
//   .minigit/
//     objects/       <- content-addressable object store
//     refs/
//       heads/       <- one file per branch, containing a commit hash
//     HEAD           <- a pointer to the *current* branch
//     index          <- the staging area (we'll build this in step 4)

#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <string>
#include <fstream>
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

class Repository {
public:
    static const std::string GIT_DIR_NAME;

    // Initializes a new repository in the current directory.
    static void init(const std::string& path = ".") {
        std::string gitDir = path + "/" + GIT_DIR_NAME;

        if (fs::exists(gitDir)) {
            std::cout << "Repository already exists at " << gitDir << "\n";
            return;
        }

        fs::create_directories(gitDir + "/objects");
        fs::create_directories(gitDir + "/refs/heads");

        // HEAD is a pointer to a *branch*, not directly to a commit.
        std::ofstream head(gitDir + "/HEAD");
        head << "ref: refs/heads/main\n";
        head.close();

        std::cout << "Initialized empty mini-git repository in " << gitDir << "\n";
    }

    // Finds the .minigit directory by walking up from the current path
    static std::string findGitDir(const std::string& startPath = ".") {
        fs::path current = fs::absolute(startPath);

        while (true) {
            fs::path candidate = current / GIT_DIR_NAME;
            if (fs::exists(candidate) && fs::is_directory(candidate)) {
                return candidate.string();
            }
            if (current.has_parent_path() && current != current.parent_path()) {
                current = current.parent_path();
            } else {
                throw std::runtime_error("Not a minigit repository (or any parent up to root)");
            }
        }
    }
};

const std::string Repository::GIT_DIR_NAME = ".minigit";

#endif // REPOSITORY_H