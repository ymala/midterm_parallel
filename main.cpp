#include <iostream>

#include <iostream>
#include <iostream>
#include <cstring>
#include <sstream>
#include <unistd.h>
#include <arpa/inet.h>

int main() {
    int port = 12167;
    const char* serverIp = "3.78.28.71";
    // Create a TCP socket
    int clientSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (clientSocket == -1) {
        perror("Error creating socket");
        return 1;
    }
    // Connect the socket to the server's address and port
    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    inet_pton(AF_INET, serverIp, &(serverAddr.sin_addr));
    if (connect(clientSocket, reinterpret_cast<struct sockaddr*>(&serverAddr), sizeof(serverAddr)) == -1) {
        perror("Connect failed");
        close(clientSocket);
        return 1;
    }

    // Send data to the server
    uint8_t tag_name = 0x01;
    uint32_t name_len = 5;
    uint32_t net_name_len = htonl(name_len);
    std::string name = "Yulia";
    uint8_t tag_surname = 0x02;
    uint32_t surname_len = 4;
    uint32_t net_surname_len = htonl(surname_len);
    std::string surname = "Mala";

    send(clientSocket, &tag_name, 1, 0);
    send(clientSocket, &net_name_len, 4, 0);
    send(clientSocket, name.data(), name.size(), 0);

    send(clientSocket, &tag_surname, 1, 0);
    send(clientSocket, &net_surname_len, 4, 0);
    send(clientSocket, surname.data(), surname.size(), 0);

    std::vector<uint8_t> variant;
    variant.insert(variant.end(), {0x03, 0x18});
    send(clientSocket, variant.data(), variant.size(), 0);

    // Receive the response from the server
    uint8_t status;
    ssize_t bytesReceived = recv(clientSocket, &status, 1, 0);

    if (bytesReceived > 0) {
        std::cout << "Received from server: " << status << std::endl;

        if (status != 16) {
            recv(clientSocket, &status, 1, 0);
            close(clientSocket);
            return 1;
        }
    }

    std::array<uint8_t, 10> tags_question = {0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A};
    std::array<uint8_t, 10> tags_answer = {0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A};
    uint8_t in_tag;
    uint32_t msg_len;

    std::array<std::string, 10> answers = {"B", "D", "B", "B", "A", "B", "C", "B","B", "A"};

    char buffer[1024];

    for (int i = 0; i < 10; i++) {
        recv(clientSocket, &in_tag, 1, 0);
        recv(clientSocket, &msg_len, 4, 0);
        std::cout << "Question " << (int)in_tag - 32 << std::endl;
        uint32_t host_msg_len = ntohl(msg_len);

        if (in_tag != tags_question[i]) {
            std::cout << in_tag << "< tag from server .... tag expected: " << tags_question[i] << std::endl;
        }

        ssize_t bytesReceived = recv(clientSocket, buffer, host_msg_len, 0);

        std::string question;
        question.resize(host_msg_len);
        std::memcpy(question.data(), buffer, host_msg_len);
        std::cout << "Received from server: " << question << std::endl;

        uint32_t len = 1;
        uint32_t net_len = htonl(len);

        send(clientSocket, &tags_answer[i], 1, 0);
        send(clientSocket, &net_len, 4, 0);
        std::string current = answers[i];
        send(clientSocket, answers[i].data(), 1, 0);

        std::cout << "My answer: " << answers[i] << std::endl;

    }
    uint8_t tag_close = 0xFF;
    send(clientSocket, &tag_close, 1, 0);

    close(clientSocket);
    return 0;
}