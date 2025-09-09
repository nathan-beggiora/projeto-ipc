#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>

#pragma comment(lib, "Ws2_32.lib")

// Constantes pra deixar o código mais organizado.
const int PORT = 8080;
const char* IP_ADDRESS = "127.0.0.1";
const int BUFFER_SIZE = 512;

int main() {
    // 1. Iniciar o Winsock: O mesmo passo inicial que fizemos no servidor.
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "Erro ao inicializar o Winsock." << std::endl;
        return 1;
    }

    // 2. Criar o socket do cliente: Pra ser um "ponto de partida" da nossa conexão.
    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (clientSocket == INVALID_SOCKET) {
        std::cerr << "Erro ao criar o socket: " << WSAGetLastError() << std::endl;
        WSACleanup();
        return 1;
    }

    // 3. Definir o endereço e porta do servidor: Pra saber pra onde a gente vai se conectar.
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    inet_pton(AF_INET, IP_ADDRESS, &serverAddr.sin_addr);

    // 4. Conectar-se ao servidor: O "connect"
    // Tenta fazer a conexão com o IP e porta que definimos ali em cima.
    if (connect(clientSocket, (SOCKADDR*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        std::cerr << "Erro ao conectar-se ao servidor: " << WSAGetLastError() << std::endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    std::cout << "Conectado ao servidor! Bora mandar umas mensagens." << std::endl;

    // 5. Loop de envio e recebimento de mensagens:
    std::string message;
    char buffer[BUFFER_SIZE];
    while (true) {
        std::cout << "Digite sua mensagem (ou 'exit' para sair): ";
        // Lê a linha toda do console.
        std::getline(std::cin, message);

        if (message == "exit") {
            break;
        }

        // Envia a mensagem pro servidor.
        send(clientSocket, message.c_str(), message.length(), 0);

        // Recebe a resposta do servidor.
        int bytesReceived = recv(clientSocket, buffer, BUFFER_SIZE, 0);
        if (bytesReceived > 0) {
            std::string response(buffer, bytesReceived);
            std::cout << "Resposta do servidor: " << response << std::endl;
        }
    }
    
    // 6. Encerra a conexão e limpa:
    // Fecha o socket do cliente e limpa a API do Winsock.
    closesocket(clientSocket);
    WSACleanup();

    return 0;
}