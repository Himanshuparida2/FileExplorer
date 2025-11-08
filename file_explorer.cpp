#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <filesystem>
#include <sys/stat.h>
#include <unistd.h>
#include <pwd.h>
#include <grp.h>
#include <fcntl.h>
#include <cerrno>
#include <ctime>
#include <cstring>
#include <filesystem>
#include <sys/stat.h>
#include <unistd.h>
#include <pwd.h>
#include <grp.h>
#include <fcntl.h>
#include <errno.h>

namespace fs = std::filesystem;

static std::string humanSize(uintmax_t bytes) {
    const char* units[] = {"B","K","M","G","T","P"};
    int i = 0;
    double sz = bytes;
    while (sz >= 1024.0 && i < 5) { sz /= 1024.0; ++i; }
    std::ostringstream oss;
    oss << std::fixed << std::setprecision((i==0)?0:1) << sz << units[i];
    return oss.str();
}

static std::string timeToStr(std::time_t t) {
    char buf[64];
    std::tm tm{};
    localtime_r(&t, &tm);
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", &tm);
    return buf;
}

static std::string permsToString(mode_t m) {
    std::string s(10,'-');
    s[0] = S_ISDIR(m)?'d':(S_ISLNK(m)?'l':(S_ISCHR(m)?'c':(S_ISBLK(m)?'b':(S_ISSOCK(m)?'s':(S_ISFIFO(m)?'p':'-')))));
    s[1] = (m & S_IRUSR)?'r':'-';
    s[2] = (m & S_IWUSR)?'w':'-';
    s[3] = (m & S_IXUSR)?'x':'-';
    s[4] = (m & S_IRGRP)?'r':'-';
    s[5] = (m & S_IWGRP)?'w':'-';
    s[6] = (m & S_IXGRP)?'x':'-';
    s[7] = (m & S_IROTH)?'r':'-';
    s[8] = (m & S_IWOTH)?'w':'-';
    s[9] = (m & S_IXOTH)?'x':'-';
    if (m & S_ISUID) s[3] = (s[3]=='x')?'s':'S';
    if (m & S_ISGID) s[6] = (s[6]=='x')?'s':'S';
    if (m & S_ISVTX) s[9] = (s[9]=='x')?'t':'T';
    return s;
}

static std::string ownerName(uid_t uid) {
    if (passwd* pw = getpwuid(uid)) return pw->pw_name;
    return std::to_string(uid);
}
static std::string groupName(gid_t gid) {
    if (group* gr = getgrgid(gid)) return gr->gr_name;
    return std::to_string(gid);
}

static bool copyFileOrDir(const fs::path& src, const fs::path& dst, bool recursive, bool overwrite) {
    std::error_code ec;
    if (!fs::exists(src)) { std::cerr << "cp: source does not exist: " << src << "\n"; return false; }
    fs::file_status st = fs::symlink_status(src, ec);
    if (fs::is_directory(st)) {
        if (!recursive) { std::cerr << "cp: -r required for directories: " << src << "\n"; return false; }
        fs::copy_options opts = fs::copy_options::recursive |
                                (overwrite ? fs::copy_options::overwrite_existing : fs::copy_options::skip_existing) |
                                fs::copy_options::copy_symlinks;
        fs::copy(src, dst, opts, ec);
        if (ec) { std::cerr << "cp: " << ec.message() << "\n"; return false; }
        return true;
    } else {
        fs::copy_options opts = overwrite ? fs::copy_options::overwrite_existing : fs::copy_options::skip_existing;
        fs::copy_file(src, dst, opts, ec);
        if (ec) { std::cerr << "cp: " << ec.message() << "\n"; return false; }
        return true;
    }
}

static bool moveFileOrDir(const fs::path& src, const fs::path& dst, bool overwrite) {
    std::error_code ec;
    if (overwrite && fs::exists(dst)) fs::remove_all(dst, ec);
    fs::rename(src, dst, ec);
    if (!ec) return true;
    
    if (ec == std::errc::cross_device_link) {
        if (!copyFileOrDir(src, dst, true, overwrite)) return false;
        fs::remove_all(src, ec);
        if (ec) { std::cerr << "mv: remove source failed: " << ec.message() << "\n"; return false; }
        return true;
    }
    std::cerr << "mv: " << ec.message() << "\n";
    return false;
}

static bool removePath(const fs::path& p, bool recursive) {
    std::error_code ec;
    if (!fs::exists(p)) { std::cerr << "rm: no such file or directory: " << p << "\n"; return false; }
    if (fs::is_directory(p) && !recursive) {
        std::cerr << "rm: -r required to remove directory: " << p << "\n"; return false;
    }
    fs::remove_all(p, ec);
    if (ec) { std::cerr << "rm: " << ec.message() << "\n"; return false; }
    return true;
}

static void listDir(const fs::path& dir, bool longFmt, bool showHidden) {
    std::error_code ec;
    if (!fs::exists(dir)) { std::cerr << "ls: cannot access '" << dir << "': No such file or directory\n"; return; }
    std::vector<fs::directory_entry> ents;
    for (auto& e : fs::directory_iterator(dir, ec)) {
        if (ec) { std::cerr << "ls: " << ec.message() << "\n"; return; }
        if (!showHidden) {
            std::string name = e.path().filename().string();
            if (!name.empty() && name[0]=='.') continue;
        }
        ents.push_back(e);
    }
    std::sort(ents.begin(), ents.end(), [](auto& a, auto& b){ return a.path().filename().string() < b.path().filename().string(); });

    for (auto& e : ents) {
        auto p = e.path();
        std::error_code ec2;
        auto st = fs::symlink_status(p, ec2);
        if (ec2) { std::cerr << "ls: " << ec2.message() << "\n"; continue; }

        if (!longFmt) {
            std::cout << p.filename().string();
            if (fs::is_directory(st)) std::cout << "/";
            std::cout << "\n";
        } else {
            struct stat sb{};
            if (lstat(p.c_str(), &sb) != 0) { perror("stat"); continue; }
            std::cout << permsToString(sb.st_mode) << " "
                      << std::setw(3) << sb.st_nlink << " "
                      << std::setw(8) << ownerName(sb.st_uid) << " "
                      << std::setw(8) << groupName(sb.st_gid) << " "
                      << std::setw(8) << humanSize(sb.st_size) << " "
                      << timeToStr(sb.st_mtime) << " "
                      << p.filename().string();
            if (S_ISLNK(sb.st_mode)) {
                char buf[PATH_MAX]; ssize_t n = readlink(p.c_str(), buf, sizeof(buf)-1);
                if (n>=0) { buf[n]='\0'; std::cout << " -> " << buf; }
            }
            if (fs::is_directory(st)) std::cout << "/";
            std::cout << "\n";
        }
    }
}

static void printStat(const fs::path& p) {
    struct stat sb{};
    if (lstat(p.c_str(), &sb) != 0) { perror("stat"); return; }
    std::cout << "Path: " << p << "\n";
    std::cout << "Type: " << (S_ISDIR(sb.st_mode)?"directory":(S_ISLNK(sb.st_mode)?"symlink":"file")) << "\n";
    std::cout << "Size: " << sb.st_size << " (" << humanSize(sb.st_size) << ")\n";
    std::cout << "Owner: " << ownerName(sb.st_uid) << "  Group: " << groupName(sb.st_gid) << "\n";
    std::cout << "Perms: " << permsToString(sb.st_mode) << "  (" << std::oct << (sb.st_mode & 07777) << std::dec << ")\n";
    std::cout << "Access: " << timeToStr(sb.st_atime) << "\n";
    std::cout << "Modify: " << timeToStr(sb.st_mtime) << "\n";
    std::cout << "Change: " << timeToStr(sb.st_ctime) << "\n";
    if (S_ISLNK(sb.st_mode)) {
        char buf[PATH_MAX]; ssize_t n = readlink(p.c_str(), buf, sizeof(buf)-1);
        if (n>=0) { buf[n]='\0'; std::cout << "Target: " << buf << "\n"; }
    }
}

static void tree(const fs::path& root, int maxDepth, bool showHidden, int depth=0) {
    if (maxDepth>=0 && depth>maxDepth) return;
    std::error_code ec;
    if (!fs::exists(root)) { std::cerr << "tree: not found: " << root << "\n"; return; }
    std::vector<fs::directory_entry> ents;
    for (auto& e : fs::directory_iterator(root, ec)) {
        if (ec) { std::cerr << "tree: " << ec.message() << "\n"; return; }
        if (!showHidden) {
            auto name = e.path().filename().string();
            if (!name.empty() && name[0]=='.') continue;
        }
        ents.push_back(e);
    }
    std::sort(ents.begin(), ents.end(), [](auto& a, auto& b){ return a.path().filename().string() < b.path().filename().string(); });

    for (size_t i=0;i<ents.size();++i) {
        auto p = ents[i].path();
        std::cout << std::string(depth*2, ' ') << (i+1<ents.size()?"├─ ":"└─ ") << p.filename().string();
        if (fs::is_directory(ents[i].symlink_status())) std::cout << "/";
        std::cout << "\n";
        if (fs::is_directory(ents[i].symlink_status()))
            tree(p, maxDepth, showHidden, depth+1);
    }
}

static void search(const fs::path& root, const std::string& pattern, bool caseInsensitive) {
    std::error_code ec;
    if (!fs::exists(root)) { std::cerr << "search: not found: " << root << "\n"; return; }

    auto match = [&](const std::string& name)->bool{
        if (caseInsensitive) {
            std::string a=name, b=pattern;
            std::transform(a.begin(), a.end(), a.begin(), ::tolower);
            std::transform(b.begin(), b.end(), b.begin(), ::tolower);
            return a.find(b) != std::string::npos;
        } else return name.find(pattern) != std::string::npos;
    };

    for (auto it = fs::recursive_directory_iterator(root, fs::directory_options::skip_permission_denied, ec);
         it != fs::recursive_directory_iterator(); ++it)
    {
        if (ec) { ec.clear(); continue; }
        std::string name = it->path().filename().string();
        if (match(name)) {
            std::cout << it->path().string();
            if (fs::is_directory(it->symlink_status())) std::cout << "/";
            std::cout << "\n";
        }
    }
}

static fs::path expandPath(const std::string& in, const fs::path& cwd) {
    if (in.empty()) return cwd;
    std::string s = in;
    if (s == "~" || s.rfind("~/",0)==0) {
        const char* home = std::getenv("HOME");
        if (home) s.replace(0,1,home);
    }
    fs::path p = s;
    if (p.is_absolute()) return fs::weakly_canonical(p);
    return fs::weakly_canonical(cwd / p);
}

static std::vector<std::string> splitArgs(const std::string& line) {
    
    std::vector<std::string> args;
    std::string cur; bool inS=false, inD=false, esc=false;
    for (char c: line) {
        if (esc) { cur.push_back(c); esc=false; continue; }
        if (c=='\\') { esc=true; continue; }
        if (c=='\'' && !inD) { inS=!inS; continue; }
        if (c=='\"' && !inS) { inD=!inD; continue; }
        if (!inS && !inD && std::isspace(static_cast<unsigned char>(c))) {
            if (!cur.empty()) { args.push_back(cur); cur.clear(); }
        } else {
            cur.push_back(c);
        }
    }
    if (!cur.empty()) args.push_back(cur);
    return args;
}

static bool parseOctalPerm(const std::string& s, mode_t& out) {
    if (s.empty()) return false;
    for (char c: s) if (c<'0'||c>'7') return false;
    unsigned int v=0;
    for (char c: s) v = (v<<3) + (c - '0');
    out = static_cast<mode_t>(v);
    return true;
}

static void printHelp() {
    std::cout <<
R"(Commands:
  ls [-l] [-a] [path]           List directory (long format, show hidden)
  tree [-a] [-d depth] [path]   Show directory tree
  cd [path]                     Change directory
  pwd                           Print working directory
  stat <path>                   Show detailed file/dir info (like ls -l)
  cp [-r] [-f] <src> <dst>      Copy (use -r for directories, -f overwrite)
  mv [-f] <src> <dst>           Move/Rename (-f overwrite)
  rm [-r] <path>                Remove file/dir (-r recursive for dirs)
  mkdir <path>                  Create directory (parents auto)
  rmdir <path>                  Remove empty directory
  touch <path>                  Create empty file or update mtime
  chmod <MODE(octal)> <path>    Change permissions (e.g., 755 or 0644)
  search [-i] <pattern> [path]  Recursive name contains <pattern> (case-insensitive with -i)
  help                          Show this help
  exit | quit                   Leave the program
)";
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    fs::path cwd = fs::current_path();
    std::string line;

    std::cout << "File Explorer (Linux, C++17). Type 'help' to get started.\n";
    while (true) {
        std::cout << cwd.string() << " > ";
        if (!std::getline(std::cin, line)) break;
        auto args = splitArgs(line);
        if (args.empty()) continue;

        std::string cmd = args[0];

        try {
            if (cmd == "exit" || cmd == "quit") {
                break;
            } else if (cmd == "help") {
                printHelp();

            } else if (cmd == "pwd") {
                std::cout << cwd << "\n";

            } else if (cmd == "cd") {
                fs::path target = (args.size()>=2) ? expandPath(args[1], cwd) : fs::path(std::getenv("HOME")?std::getenv("HOME"):cwd.string());
                std::error_code ec;
                if (fs::exists(target) && fs::is_directory(target)) {
                    fs::current_path(target, ec);
                    if (!ec) cwd = fs::current_path();
                    else std::cerr << "cd: " << ec.message() << "\n";
                } else {
                    std::cerr << "cd: no such directory: " << target << "\n";
                }

            } else if (cmd == "ls") {
                bool longFmt=false, showHidden=false;
                fs::path target = cwd;
                for (size_t i=1;i<args.size();++i) {
                    if (args[i]=="-l") longFmt=true;
                    else if (args[i]=="-a") showHidden=true;
                    else target = expandPath(args[i], cwd);
                }
                listDir(target, longFmt, showHidden);

            } else if (cmd == "tree") {
                bool showHidden=false; int depth=-1;
                fs::path target=cwd;
                for (size_t i=1;i<args.size();++i) {
                    if (args[i]=="-a") showHidden=true;
                    else if (args[i]=="-d" && i+1<args.size()) { depth = std::stoi(args[++i]); }
                    else target = expandPath(args[i], cwd);
                }
                std::cout << target.filename().string() << "/\n";
                tree(target, depth, showHidden);

            } else if (cmd == "stat") {
                if (args.size()<2) { std::cerr << "stat: path required\n"; continue; }
                auto p = expandPath(args[1], cwd);
                printStat(p);

            } else if (cmd == "cp") {
                bool recursive=false, overwrite=false;
                std::vector<std::string> rest;
                for (size_t i=1;i<args.size();++i) {
                    if (args[i]=="-r") recursive=true;
                    else if (args[i]=="-f") overwrite=true;
                    else rest.push_back(args[i]);
                }
                if (rest.size()<2) { std::cerr << "cp: usage: cp [-r] [-f] <src> <dst>\n"; continue; }
                fs::path src = expandPath(rest[0], cwd);
                fs::path dst = expandPath(rest[1], cwd);
                if (fs::is_directory(dst)) dst /= src.filename();
                copyFileOrDir(src, dst, recursive, overwrite);

            } else if (cmd == "mv") {
                bool overwrite=false; std::vector<std::string> rest;
                for (size_t i=1;i<args.size();++i) {
                    if (args[i]=="-f") overwrite=true; else rest.push_back(args[i]);
                }
                if (rest.size()<2) { std::cerr << "mv: usage: mv [-f] <src> <dst>\n"; continue; }
                fs::path src = expandPath(rest[0], cwd);
                fs::path dst = expandPath(rest[1], cwd);
                if (fs::is_directory(dst)) dst /= src.filename();
                moveFileOrDir(src, dst, overwrite);

            } else if (cmd == "rm") {
                bool recursive=false; std::vector<std::string> rest;
                for (size_t i=1;i<args.size();++i) {
                    if (args[i]=="-r") recursive=true; else rest.push_back(args[i]);
                }
                if (rest.empty()) { std::cerr << "rm: usage: rm [-r] <path>\n"; continue; }
                for (auto& s : rest) removePath(expandPath(s, cwd), recursive);

            } else if (cmd == "mkdir") {
                if (args.size()<2) { std::cerr << "mkdir: path required\n"; continue; }
                auto p = expandPath(args[1], cwd);
                std::error_code ec;
                fs::create_directories(p, ec);
                if (ec) std::cerr << "mkdir: " << ec.message() << "\n";

            } else if (cmd == "rmdir") {
                if (args.size()<2) { std::cerr << "rmdir: path required\n"; continue; }
                auto p = expandPath(args[1], cwd);
                std::error_code ec;
                fs::remove(p, ec);
                if (ec) std::cerr << "rmdir: " << ec.message() << "\n";

            } else if (cmd == "touch") {
                if (args.size()<2) { std::cerr << "touch: path required\n"; continue; }
                auto p = expandPath(args[1], cwd);
                int fd = ::open(p.c_str(), O_CREAT|O_WRONLY, 0644);
                if (fd<0) { perror("touch"); continue; }
                ::close(fd);
                struct timespec ts[2];
                ts[0].tv_sec = ts[1].tv_sec = std::time(nullptr);
                ts[0].tv_nsec = ts[1].tv_nsec = 0;
                utimensat(AT_FDCWD, p.c_str(), ts, 0);

            } else if (cmd == "chmod") {
                if (args.size()<3) { std::cerr << "chmod: usage: chmod <MODE(octal)> <path>\n"; continue; }
                mode_t mode;
                if (!parseOctalPerm(args[1], mode)) { std::cerr << "chmod: invalid mode (use octal, e.g., 755)\n"; continue; }
                auto p = expandPath(args[2], cwd);
                if (::chmod(p.c_str(), mode) != 0) perror("chmod");

            } else if (cmd == "search") {
                bool ci=false; std::vector<std::string> rest;
                for (size_t i=1;i<args.size();++i) {
                    if (args[i]=="-i") ci=true; else rest.push_back(args[i]);
                }
                if (rest.empty()) { std::cerr << "search: usage: search [-i] <pattern> [path]\n"; continue; }
                std::string pattern = rest[0];
                fs::path root = (rest.size()>=2) ? expandPath(rest[1], cwd) : cwd;
                search(root, pattern, ci);

            } else {
                std::cerr << "Unknown command: " << cmd << " (type 'help')\n";
            }
        } catch (const std::exception& e) {
            std::cerr << "error: " << e.what() << "\n";
        }
    }

    return 0;
}
