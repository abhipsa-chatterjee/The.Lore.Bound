#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <winsock2.h>

#pragma comment(lib, "ws2_32.lib")

// --- Helper to read Text files (HTML/CSS/JS) ---
// This version will print the EXACT path to the console if it fails
std::string readFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        char fullPath[MAX_PATH];
        GetFullPathNameA(path.c_str(), MAX_PATH, fullPath, NULL);
        std::cout << "\n[!!!] FILE NOT FOUND ERROR" << std::endl;
        std::cout << "The server looked here: " << fullPath << std::endl;
        std::cout << "Check if the folder 'templates' exists at that location." << std::endl;
        return "";
    }
    return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
}

// --- Helper to read Images (Binary files) ---
std::vector<char> readImage(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) return std::vector<char>();
    return std::vector<char>((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
}

void handle_client(SOCKET client) {
    char buffer[4096] = { 0 }; // Increased buffer size for safety
    int bytesReceived = recv(client, buffer, 4096, 0);
    
    if (bytesReceived <= 0) {
        closesocket(client);
        return;
    }

    std::string request(buffer);
    std::string response;

    // 1. LOGIN PAGE (Root)
    if (request.find("GET / ") != std::string::npos) {
        std::string html = readFile("templates/login.html");
        response = "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n" + html;
    } 
    // 2. LOGIN ACTION
    else if (request.find("POST /login") != std::string::npos) {
        response = "HTTP/1.1 303 See Other\r\nLocation: /dashboard\r\n\r\n";
    }
    // 3. SOULMATE QUIZ ROUTE
    else if (request.find("GET /Soulmate-Quiz/") != std::string::npos) {
        std::string filePath = "templates/Soulmate-Quiz/index.html"; 
        if (request.find("script.js") != std::string::npos) filePath = "templates/Soulmate-Quiz/script.js";
        else if (request.find("characters.js") != std::string::npos) filePath = "templates/Soulmate-Quiz/characters.js";
        
        std::string content = readFile(filePath);
        response = content.empty() ? "HTTP/1.1 404 Not Found\r\n\r\nSoulmate File Not Found" : "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n" + content;
    }
    // 4. FAMILIAR QUIZ ROUTE
    else if (request.find("GET /Familiar-Quiz/") != std::string::npos) {
        std::string filePath = "templates/Familiar-Quiz/index.html"; 
        if (request.find("script.js") != std::string::npos) filePath = "templates/Familiar-Quiz/script.js";
        else if (request.find("creatures.js") != std::string::npos) filePath = "templates/Familiar-Quiz/creatures.js";

        std::string content = readFile(filePath);
        response = content.empty() ? "HTTP/1.1 404 Not Found\r\n\r\nFamiliar File Not Found" : "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n" + content;
    }
    // 5. SHIELD BROTHER QUIZ ROUTE
    else if (request.find("GET /Brother-Quiz") != std::string::npos) {
        std::string filePath = "templates/Brother-Quiz/index.html"; 
        std::string content = readFile(filePath);
        response = content.empty() ? "HTTP/1.1 404 Not Found\r\n\r\nShield Brother File Not Found" : "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n" + content;
    }
    // 6. STATIC ASSETS (CSS/Images)
    else if (request.find("GET /static/") != std::string::npos) {
        size_t start = request.find("/static/");
        size_t end = request.find(" ", start);
        std::string filePath = request.substr(start + 1, end - start - 1);
        
        if (filePath.find(".css") != std::string::npos) {
            response = "HTTP/1.1 200 OK\r\nContent-Type: text/css\r\n\r\n" + readFile(filePath);
        } else {
            std::vector<char> imgData = readImage(filePath);
            if (!imgData.empty()) {
                std::string header = "HTTP/1.1 200 OK\r\nContent-Type: image/png\r\nContent-Length: " + std::to_string(imgData.size()) + "\r\n\r\n";
                send(client, header.c_str(), (int)header.length(), 0);
                send(client, imgData.data(), (int)imgData.size(), 0);
                closesocket(client); return;
            }
            response = "HTTP/1.1 404 Not Found\r\n\r\nImage Not Found";
        }
    }
    // 7. DASHBOARD, UNIVERSES & GENERIC PAGES
    else if (request.find("GET /") != std::string::npos) {
        size_t start = request.find("GET /") + 5;
        size_t end = request.find(" ", start);
        std::string pageName = request.substr(start, end - start);

        if (pageName.empty() || pageName == "/") pageName = "dashboard";

        std::string filePath;
        
        // Match the universes folder structure
        if (pageName == "universes") {
            filePath = "templates/universes.html/index.html"; 
        } 
        else if (pageName == "universe-bridgerton") {
            filePath = "templates/bridgerton.html";
        }
        else {
            filePath = "templates/" + pageName + ".html";
        }

        std::string html = readFile(filePath);
        
        if (!html.empty()) {
            response = "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n" + html;
        } else {
            response = "HTTP/1.1 404 Not Found\r\n\r\nPage Not Found";
        }
        // Update this part in your handle_client function
        if (pageName == "universe-bridgerton") {
         filePath = "templates/bridgerton.html";
        } else if (pageName == "universes") {
          filePath = "templates/universes.html/index.html"; 
        } else {
          filePath = "templates/" + pageName + ".html";
        }
    }

    send(client, response.c_str(), (int)response.length(), 0);
    closesocket(client);
}

int main() {
    WSADATA wsaData; 
    WSAStartup(MAKEWORD(2, 2), &wsaData);
    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr = {AF_INET, htons(18080), INADDR_ANY};
    bind(server, (sockaddr*)&addr, sizeof(addr));
    listen(server, 5);
    
    std::cout << "====================================" << std::endl;
    std::cout << " Server running: http://localhost:18080" << std::endl;
    std::cout << "====================================" << std::endl;

    while (true) {
        SOCKET client = accept(server, NULL, NULL);
        if (client != INVALID_SOCKET) {
            handle_client(client);
        }
    }
    return 0;
}
