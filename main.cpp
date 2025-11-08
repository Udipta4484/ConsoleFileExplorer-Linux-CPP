#include <iostream>
#include <string>
#include <dirent.h>   // For opendir, readdir, closedir
#include <sys/types.h>
#include <sys/stat.h>   // For stat, chmod, mkdir
#include <unistd.h>     // For chdir
#include <cstdio>       // For remove, rename, fopen, fclose, FILE
#include <cstdlib>      // For std::stoi (used with base 8 for chmod)

// --- Helper Functions (Same as before, they don't use vector) ---

/**
 * @brief Converts the mode_t (permission bits) into the standard 'rwxrwxrwx' string.
 */
std::string get_permissions_string(mode_t mode) {
    std::string perms = "----------";
    if (S_ISDIR(mode)) perms[0] = 'd';
    if (mode & S_IRUSR) perms[1] = 'r';
    if (mode & S_IWUSR) perms[2] = 'w';
    if (mode & S_IXUSR) perms[3] = 'x';
    if (mode & S_IRGRP) perms[4] = 'r';
    if (mode & S_IWGRP) perms[5] = 'w';
    if (mode & S_IXGRP) perms[6] = 'x';
    if (mode & S_IROTH) perms[7] = 'r';
    if (mode & S_IWOTH) perms[8] = 'w';
    if (mode & S_IXOTH) perms[9] = 'x';
    return perms;
}

/**
 * @brief Lists the contents of a directory, including permissions.
 */
void list_directory(const std::string& path) {
    DIR* dir = opendir(path.c_str());
    if (dir == nullptr) {
        std::cerr << "\nError: Could not open directory " << path << ". Access denied or path invalid." << std::endl;
        return;
    }

    std::cout << "\n--- Contents of " << path << " ---" << std::endl;
    std::cout << "Permissions | Name" << std::endl;
    std::cout << "----------------------------------" << std::endl;

    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        std::string full_path = path + "/" + entry->d_name;
        struct stat file_stat;
        if (stat(full_path.c_str(), &file_stat) == 0) {
            std::string perms = get_permissions_string(file_stat.st_mode);
            std::cout << perms << " | " << entry->d_name << std::endl;
        } else {
            std::cout << "?????????? | " << entry->d_name << std::endl;
        }
    }
    closedir(dir);
}

/**
 * @brief Creates a new directory.
 */
bool create_dir(const std::string& path) {
    if (mkdir(path.c_str(), 0777) == 0) {
        std::cout << "Directory **" << path << "** created successfully." << std::endl;
        return true;
    } else {
        std::cerr << "Error creating directory " << path << ". (Maybe it already exists?)" << std::endl;
        return false;
    }
}

/**
 * @brief Copies a file from source to destination.
 */
bool copy_file(const std::string& src, const std::string& dest) {
    FILE *source = fopen(src.c_str(), "rb");
    FILE *destination = fopen(dest.c_str(), "wb");

    if (source == nullptr || destination == nullptr) {
        std::cerr << "Error opening files for copy. Check permissions/existence." << std::endl;
        if (source) fclose(source);
        if (destination) fclose(destination);
        return false;
    }

    char buffer[4096];
    size_t bytes;
    while ((bytes = fread(buffer, 1, sizeof(buffer), source)) > 0) {
        if (fwrite(buffer, 1, bytes, destination) != bytes) {
             std::cerr << "Error writing to destination file." << std::endl;
             fclose(source);
             fclose(destination);
             return false;
        }
    }

    fclose(source);
    fclose(destination);
    std::cout << "File **" << src << "** copied to **" << dest << "** successfully." << std::endl;
    return true;
}

/**
 * @brief Deletes a file or an empty directory.
 */
bool delete_item(const std::string& path) {
    if (remove(path.c_str()) == 0) {
        std::cout << "**" << path << "** deleted successfully." << std::endl;
        return true;
    } else {
        std::cerr << "Error deleting " << path << ". (Is it a non-empty directory or protected?)" << std::endl;
        return false;
    }
}

/**
 * @brief Moves (renames) a file or directory.
 */
bool move_item(const std::string& oldpath, const std::string& newpath) {
    if (rename(oldpath.c_str(), newpath.c_str()) == 0) {
        std::cout << "**" << oldpath << "** moved/renamed to **" << newpath << "** successfully." << std::endl;
        return true;
    } else {
        std::cerr << "Error moving " << oldpath << " to " << newpath << "." << std::endl;
        return false;
    }
}

/**
 * @brief Recursively searches for a filename within a directory structure.
 */
void search_files(const std::string& root_path, const std::string& filename) {
    DIR* dir = opendir(root_path.c_str());
    if (dir == nullptr) return; 

    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        std::string name = entry->d_name;

        if (name == "." || name == "..") continue;

        std::string full_path = root_path + "/" + name;

        // Check for filename match (case-sensitive substring search)
        if (name.find(filename) != std::string::npos) {
            std::cout << "FOUND: " << full_path << std::endl;
        }

        // Check if the item is a directory and recurse
        struct stat file_stat;
        if (stat(full_path.c_str(), &file_stat) == 0 && S_ISDIR(file_stat.st_mode)) {
             search_files(full_path, filename); 
        }
    }
    closedir(dir);
}

/**
 * @brief Changes the permissions of a file or directory.
 */
bool change_permissions(const std::string& path, int octal_mode) {
    if (chmod(path.c_str(), octal_mode) == 0) {
        std::cout << "Permissions of **" << path << "** changed to octal **" << octal_mode << "** successfully." << std::endl;
        return true;
    } else {
        std::cerr << "Error changing permissions on " << path << ". (Are you the owner?)" << std::endl;
        return false;
    }
}

// --- Command Parsing and Main Logic ---

// Utility to find the position of the first space after the command
size_t find_first_arg_start(const std::string& command) {
    size_t start = command.find(' ');
    // Skip any additional spaces
    while (start != std::string::npos && start < command.length() && command[start] == ' ') {
        start++;
    }
    return start;
}

int main() {
    std::string current_path = "."; // Start in the current directory
    std::string raw_command;

    std::cout << "Welcome to the Console File Explorer (Linux C++)\n";

    while (true) {
        list_directory(current_path);

        std::cout << "\nExplorer (" << current_path << ") > ";

        if (!std::getline(std::cin, raw_command)) {
            break; 
        }
        
        // Find the first space to separate command verb from arguments
        size_t first_space = raw_command.find(' ');
        std::string command_verb = raw_command;
        std::string args_string = "";
        
        if (first_space != std::string::npos) {
            command_verb = raw_command.substr(0, first_space);
            // Get the rest of the string as arguments
            args_string = raw_command.substr(first_space + 1);
        }

        if (command_verb.empty()) continue; 
        
        // --- Navigation ---
        if (command_verb == "q" || command_verb == "quit") {
            std::cout << "Exiting explorer. Goodbye!\n";
            break; 
        } else if (command_verb == "ls") {
            // list_directory is called at the start of the loop
            continue; 
        } else if (command_verb == "cd") {
            // Find the start of the directory argument, skipping leading spaces
            size_t arg_start = find_first_arg_start(raw_command);
            if (arg_start == std::string::npos || arg_start >= raw_command.length()) {
                std::cout << "Usage: cd <directory>\n";
                continue;
            }
            std::string new_dir = raw_command.substr(arg_start);
            
            // Check if the path exists and is a directory (simplified check)
            DIR* test_dir = opendir(new_dir.c_str());
            if (test_dir != nullptr) {
                closedir(test_dir);
                
                // **Path Manipulation Logic (Day 2)**
                if (new_dir.rfind("/", 0) == 0) {
                    // Absolute path
                    current_path = new_dir;
                } else if (new_dir == "..") {
                    // Simple parent path logic
                    size_t last_slash = current_path.find_last_of('/');
                    if (last_slash != std::string::npos && current_path.size() > 1) {
                         current_path = current_path.substr(0, last_slash);
                         if (current_path.empty()) current_path = "/";
                    } else if (current_path != "/") {
                         current_path = "..";
                    }
                } else {
                    // Relative path append
                    if (current_path == ".") {
                        current_path = new_dir;
                    } else if (current_path.back() != '/') {
                        current_path += "/" + new_dir;
                    } else {
                        current_path += new_dir;
                    }
                }
                
                std::cout << "Changed directory to **" << current_path << "**\n";
            } else {
                std::cout << "Invalid directory: " << new_dir << std::endl;
            }
        
        // --- File Manipulation (Parsing using C++ string methods) ---
        } else if (command_verb == "mkdir") {
            if (args_string.empty()) { std::cout << "Usage: mkdir <directory>\n"; continue; }
            create_dir(args_string);
        } else if (command_verb == "rm") {
            if (args_string.empty()) { std::cout << "Usage: rm <file>\n"; continue; }
            delete_item(args_string);

        // Commands with two arguments: cp, mv, chmod
        } else if (command_verb == "mv" || command_verb == "cp" || command_verb == "chmod") {
            size_t sep_space = args_string.find(' ');

            if (sep_space == std::string::npos) {
                std::cout << "Usage: " << command_verb << " <arg1> <arg2>\n";
                continue;
            }
            
            std::string arg1 = args_string.substr(0, sep_space);
            std::string arg2 = args_string.substr(sep_space + 1);
            
            // Trim leading spaces from arg2
            size_t arg2_start = arg2.find_first_not_of(' ');
            if (arg2_start != std::string::npos) {
                arg2 = arg2.substr(arg2_start);
            }
            
            if (command_verb == "mv") {
                move_item(arg1, arg2);
            } else if (command_verb == "cp") {
                copy_file(arg1, arg2);
            } else if (command_verb == "chmod") {
                try {
                    // Convert the octal string (e.g., "755") to an integer using base 8
                    int mode = std::stoi(arg1, nullptr, 8); 
                    change_permissions(arg2, mode);
                } catch (const std::exception& e) {
                    std::cout << "Invalid mode: **" << arg1 << "**. Use octal format (e.g., 755).\n";
                }
            }

        // --- Search ---
        } else if (command_verb == "search") {
            if (args_string.empty()) { std::cout << "Usage: search <keyword>\n"; continue; }
            std::cout << "Starting recursive search for '" << args_string << "' from **" << current_path << "**...\n";
            search_files(current_path, args_string);
            std::cout << "Search complete.\n";

        // --- Unknown Command ---
        } else {
            std::cout << "Unknown command or incorrect arguments. Try:\n";
            std::cout << "  **cd <dir>**, **ls**, **mkdir <dir>**, **rm <file>**, **mv <src> <dest>**\n";
            std::cout << "  **cp <src> <dest>**, **search <keyword>**, **chmod <mode> <file>**, **quit**\n";
        }
    }

    return 0;
}

