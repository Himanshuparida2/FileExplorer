# 🗂️ Console File Explorer (Linux, C++17)

A **console-based File Explorer** built using **C++17** and the **Linux filesystem API**.  
This tool allows users to navigate directories, manage files, perform searches, and handle file permissions directly from the terminal — similar to a simplified version of the Linux `bash` commands (`ls`, `cd`, `cp`, `rm`, etc.).

---

## 🎯 **Objective**
To develop a **command-line file management system** in **C++** that interfaces with the **Linux operating system** using system calls and the C++ filesystem library.

---

## ⚙️ **Features**
✅ List files and directories (`ls`, `ls -l`, `ls -a`)  
✅ Navigate directories (`cd`, `pwd`)  
✅ File operations — **copy, move, delete, rename, create**  
✅ Directory operations — **create/remove directories**  
✅ Recursive file search with pattern matching  
✅ Permission management (`chmod`)  
✅ File metadata and statistics (`stat`)  
✅ Directory tree visualization (`tree`)  
✅ Support for hidden files and symbolic links  
✅ Human-readable sizes and timestamps  

---

## 🧠 **Tech Stack**
- **Language:** C++17  
- **Operating System:** Linux  
- **Libraries Used:**  
  - `<filesystem>` for file/directory operations  
  - `<sys/stat.h>` for permissions and metadata  
  - `<dirent.h>`, `<unistd.h>`, `<fcntl.h>` for system-level access  

---

## 🧩 **Command Reference**

| Command | Description |
|----------|-------------|
| `ls [-l] [-a] [path]` | List files in a directory (with optional long/hidden view) |
| `tree [-a] [-d depth] [path]` | Show directory tree structure |
| `cd [path]` | Change directory |
| `pwd` | Display current directory |
| `cp [-r] [-f] <src> <dst>` | Copy file/directory (`-r` for recursive, `-f` overwrite) |
| `mv [-f] <src> <dst>` | Move or rename file/directory |
| `rm [-r] <path>` | Delete file or directory (`-r` for recursive) |
| `mkdir <path>` | Create a directory |
| `rmdir <path>` | Remove an empty directory |
| `touch <path>` | Create an empty file or update timestamp |
| `chmod <MODE(octal)> <path>` | Change file permissions (e.g., 755 or 0644) |
| `stat <path>` | View detailed file info |
| `search [-i] <pattern> [path]` | Search files recursively by name |
| `help` | Show command list |
| `exit` | Quit program |

---

## 🧾 **Sample Run**

```bash
$ ./filexplorer
File Explorer (Linux, C++17). Type 'help' to get started.

~/Documents > ls -l
drwxr-xr-x   2 himanshu users     4K 2025-11-07  project1/
-rw-r--r--   1 himanshu users   1.2K 2025-11-07  notes.txt

~/Documents > cd project1
~/Documents/project1 > touch main.cpp
~/Documents/project1 > chmod 755 main.cpp
~/Documents/project1 > ls -l
-rwxr-xr-x   1 himanshu users     0B 2025-11-07  main.cpp

~/Documents/project1 > search -i main
/home/himanshu/Documents/project1/main.cpp

~/Documents/project1 > exit
```

---

## 🏗️ **Build & Run**

### 1️⃣ Prerequisites
- Linux OS (Ubuntu recommended)
- g++ compiler (version supporting C++17)

### 2️⃣ Compile
```bash
g++ -std=c++17 -O2 -Wall file_explorer.cpp -o filexplorer
```

### 3️⃣ Run
```bash
./filexplorer
```

---

## 📅 **Development Timeline**

| Day | Task |
|-----|------|
| **Day 1** | Setup structure and basic file listing |
| **Day 2** | Directory navigation (cd, pwd) |
| **Day 3** | File manipulation (copy, move, delete, create) |
| **Day 4** | File search and tree visualization |
| **Day 5** | Permission management and final testing |

---

## 🧑‍💻 **Author**
**Himanshu Sekhar Parida**  
B.Tech CSE | Full Stack Developer | Linux & Cloud Enthusiast  

📧 *himanshuparida27@gmail.com*  
🔗 [GitHub](https://github.com/himanshuparida2) | [LinkedIn](https://www.linkedin.com/in/himanshu-sekhar-parida)
