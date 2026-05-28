#include <iostream>
#include <string>

int main()
{
    std::cout << "=== OS Project ===\n";
    std::cout << "System ready!\n\n";

    while (true)
    {
        std::cout << "> ";
        std::string input;
        std::getline(std::cin, input);

        if (input == "exit" || input == "quit")
        {
            std::cout << "Shutting down...\n";
            break;
        }
        else if (input == "help")
        {
            std::cout << "Commands: help, exit\n";
        }
        else if (!input.empty())
        {
            std::cout << "Command received: " << input << "\n";
        }
        if (input == "help")
        {
            std::cout << "Commands: help, exit, status, clear\n";
        }
        else if (input == "status")
        {
            std::cout << "OS Status: Running normally\n";
            std::cout << "CPU: Idle\n";
            std::cout << "Memory: 1MB used / 4GB total\n";
        }
        else if (input == "clear")
        {
            system("cls"); // Clears the screen on Windows
        }
    }
    return 0;
}