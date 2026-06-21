# mini-git

A from-scratch implementation of Git's core internals in C++ — built to understand exactly how Git stores, links, and retrieves data under the hood, rather than treating it as a black box.

This isn't a wrapper around real Git. Every piece — the hashing, the object storage, the tree/commit structure — is implemented manually and verified to be **byte-for-byte compatible** with real Git's output (`git hash-object`, `git cat-file`, etc. produce identical hashes to this tool for the same input).

## Why this project

## Features

- **`init`** — initializes a repository, creating the `.minigit/objects`, `.minigit/refs/heads`, and `HEAD` structure
- **`hash-object`** — computes the SHA-1 hash of a file's content using Git's exact object format (`<type> <size>\0<content>`), optionally storing it
- **`cat-file`** — retrieves and prints a stored object's content by its hash
- **`add`** — stages a file by hashing it as a blob and recording it in a persistent index
- **`commit`** — builds a tree from staged files, wraps it in a commit object with author/timestamp/message, and links it to the previous commit via a parent hash
- **`log`** — walks the commit chain via parent pointers and prints history, most recent first

## How it works

### Content-addressable storage

Every object (blob, tree, or commit) is identified by the SHA-1 hash of its own content — not a filename. Identical content always produces the identical hash, so duplicate content is automatically stored only once. Objects are saved at:

```
.minigit/objects/<first 2 hash chars>/<remaining 38 hash chars>
```

### Object types

- **Blob** — raw file content, with no filename or metadata attached
- **Tree** — a directory listing: `(mode, name, hash)` entries pointing to blobs (files) or other trees (subfolders), enabling arbitrarily deep nesting
- **Commit** — metadata wrapping a single tree hash, with zero or more parent commit hashes, an author, and a message — this is what forms the chain of project history

### The staging area

A simple persistent list of `(filename → blob hash)` pairs stored at `.minigit/index`, representing exactly what will go into the next commit. It's read at the start of every command and written back after every change, since each CLI invocation is a separate process with no memory of previous runs.

## Building

Requires a C++17 compiler (for `<filesystem>`):

```bash
g++ -std=c++17 -o minigit main.cpp
```

## Usage

```bash
./minigit init
echo "hello world" > readme.txt
./minigit add readme.txt
./minigit commit -m "first commit"
./minigit log
./minigit status
```

## Verified against real Git

Every core piece — blob hashing, tree structure, commit format — was checked against actual `git` commands during development to confirm correctness:

```bash
$ git hash-object readme.txt
68ae15ed971628d704140bed0bce8e4a0129f19c

$ ./minigit hash-object readme.txt
68ae15ed971628d704140bed0bce8e4a0129f19c
```

## What this project demonstrates

- Implementing a cryptographic hash function (SHA-1) from the specification, verified against known test vectors
- Designing a content-addressable storage system with automatic deduplication
- Recursive data structures (trees referencing trees) and linked history (commits referencing parent commits)
- Correct handling of process-to-process state persistence via the filesystem
