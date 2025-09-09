#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>

// Pede para o linker (o cara que junta tudo no final) incluir a biblioteca
// Ws2_32.lib. É tipo um "manual de instruções" para usar sockets no Windows.
#pragma comment(lib, "Ws2_32.lib")

// Definindo umas constantes pra deixar o código mais limpo.
// É melhor ter a porta e o IP aqui do que espalhados pelo código.
const int PORT = 8080;
const char* IP_ADDRESS = "127.0.0.1";
const int BUFFER_SIZE = 512;

int main() {
    // 1. Iniciar o Winsock: É o primeiro passo no Windows pra usar sockets.
    // Pensa nisso como "ligar a API de rede".
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "Erro ao inicializar o Winsock." << std::endl;
        return 1;
    }

    // 2. Criar o socket do servidor: A gente cria um "ponto de comunicação".
    // AF_INET: para IPv4 (o mais comum).
    // SOCK_STREAM: significa que é uma conexão TCP, orientada a bytes. Tipo um fluxo de dados.
    // IPPROTO_TCP: só pra confirmar que o protocolo é TCP.
    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (serverSocket == INVALID_SOCKET) {
        std::cerr << "Erro ao criar o socket: " << WSAGetLastError() << std::endl;
        WSACleanup();
        return 1;
    }

    // 3. Amarrar o socket a um endereço e porta: O "bind"
    // Ele diz "quero que meu socket use este IP e esta porta".
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    // Aqui a gente converte o IP de texto ("127.0.0.1") para um formato binário que a máquina entende.
    inet_pton(AF_INET, IP_ADDRESS, &serverAddr.sin_addr);

    if (bind(serverSocket, (SOCKADDR*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        std::cerr << "Erro ao amarrar o socket (bind): " << WSAGetLastError() << std::endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // 4. Colocar o socket pra "escutar": O "listen"
    // Agora o servidor fica de olho na porta esperando por conexões.
    // SOMAXCONN é o número máximo de conexões pendentes. É um valor padrão do sistema.
    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR) {
        std::cerr << "Erro no listen: " << WSAGetLastError() << std::endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    std::cout << "Servidor escutando na porta " << PORT << "..." << std::endl;

    // 5. Aceitar a conexão do cliente: O "accept"
    // Ele para o programa e espera um cliente se conectar. Quando um se conecta,
    // ele cria um NOVO socket pra falar só com aquele cliente.
    SOCKET clientSocket = accept(serverSocket, NULL, NULL);
    if (clientSocket == INVALID_SOCKET) {
        std::cerr << "Erro ao aceitar a conexão: " << WSAGetLastError() << std::endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    std::cout << "Cliente conectado! Pronto pra conversar." << std::endl;

    // 6. Loop de comunicação com o cliente: O "do-while"
    // Fica lendo as mensagens do cliente e respondendo, até que a conexão caia.
    char buffer[BUFFER_SIZE];
    int bytesReceived;
    do {
        // Recebe a mensagem do cliente.
        bytesReceived = recv(clientSocket, buffer, BUFFER_SIZE, 0);
        if (bytesReceived > 0) {
            // Converte os bytes recebidos pra uma string normal do C++.
            std::string receivedMessage(buffer, bytesReceived);
            std::cout << "Mensagem recebida: " << receivedMessage << std::endl;

            // Manda uma resposta de volta pro cliente.
            std::string response = "Mensagem recebida com sucesso! Pode mandar mais.";
            send(clientSocket, response.c_str(), response.length(), 0);
        } else if (bytesReceived == 0) {
            std::cout << "Conexão com o cliente fechada." << std::endl;
        } else {
            std::cerr << "Erro de recebimento: " << WSAGetLastError() << std::endl;
        }
    } while (bytesReceived > 0);

    // 7. Limpar e fechar tudo:
    // Fecha os sockets e limpa a API do Winsock pra não deixar lixo na memória.
    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}