# Console File Explorer (Linux C++)

This is a console-based file management application developed in C++ for the Linux operating system.

# Features
* List directory contents with permissions (`ls` or launch)
* Navigate directories (`cd <dir>`)
* File operations: Copy (`cp`), Move/Rename (`mv`), Delete (`rm`), Create Directory (`mkdir`)
* Recursive file search (`search <keyword>`)
* Permission management (`chmod <mode> <file>`)

# Build Instructions
To compile and run on Ubuntu/Debian:
```bash
g++ main.cpp -o explorer
./explorer
