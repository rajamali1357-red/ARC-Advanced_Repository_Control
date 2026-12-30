# ARC — Advanced Repository Control

**Your files. Under control.**

![ARC Main Interface](screenshots/arc-main-interface.webp)

ARC is a cross-platform desktop file manager developed in C++ using the Qt 6 framework. It provides a clean, modern interface for browsing, organising and managing files and folders.

## Features

- Browse files and directories.
- Navigate between multiple tabs.
- Open multiple ARC windows.
- Search for files recursively.
- Create, rename, copy, move and delete files and folders.
- View file and folder properties.
- Check storage capacity and available space.
- Sort and filter files.
- Save frequently accessed folders as favourites.
- Dark interface with teal accents.

## Technologies

- **Language:** C++17
- **Framework:** Qt 6 Widgets
- **Build system:** CMake
- **Version control:** Git and GitHub

## Building on Linux

### Requirements

- C++17 compatible compiler
- CMake 3.21 or newer
- Qt 6.3 or newer (Widgets)
- Qt 6.3 or newer (Concurrent)

### Build instructions

```bash
git clone https://github.com/rajamali1357-red/ARC-Advanced_Repository_Control.git
cd ARC-Advanced_Repository_Control

cmake -S . -B build
cmake --build build -j4

./build/ARC
```

## Project Structure

```text
ARC/
├── src/
│   ├── MainWindow.cpp
│   └── MainWindow.h
├── main.cpp
├── CMakeLists.txt
├── .gitignore
└── README.md
```

## Project Team

Developed as a collaborative C++ semester project.

## Project Status

Core file-management functionality implemented. Cross-platform testing and documentation are ongoing.
