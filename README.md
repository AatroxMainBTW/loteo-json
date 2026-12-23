# loteo-json

A JSON parser written from scratch in C. It reads a `.json` file, builds a tree in memory, and prints it with colours in the terminal.

All its memory comes from [Loteo](https://github.com/AatroxMainBTW/loteo-memory-allocator), my own memory allocator.

## Status

Work in progress: the project is set up with Loteo, and parsing comes next.

## Roadmap

- [x] Read a file
- [ ] `true`, `false`, `null` and numbers
- [ ] Strings
- [ ] Arrays and objects
- [ ] Print the tree with colours
- [ ] Free everything, checked with `loteo_dump`

## Build

Loteo has to be in a folder called `loteo_c`, next to this one.

    git clone https://github.com/AatroxMainBTW/loteo-memory-allocator loteo_c
    git clone https://github.com/AatroxMainBTW/loteo-json
    cd loteo-json
    cmake -S . -B build
    cmake --build build
    ./build/ljson data.json
