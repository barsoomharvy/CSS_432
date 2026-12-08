#include <iostream>
#include <sys/types.h> // Socket, bind
#include <sys/socket.h> // socket, bind, listen, inet_ntoa
#include <netinet/in.h> // htonl, htons, inet_ntoa
#include <arpa/inet.h> // inet_ntoa
#include <netdb.h> // gethostbyname
#include <unistd.h> // read, write, close
#include <strings.h> // bzero
#include <netinet/tcp.h> // SO_REUSEADDR
#include <sys/uio.h> // writev
#include <string>
#include <sys/time.h>
#include <cstring>
#include <fstream>

const unsigned int MAX_PORT_SIZE = 65535;
const unsigned int MIN_PORT_SIZE = 100;
const unsigned int BUFSIZE = 100;

using namespace std;

// Usage: retriever <server> <path> <port>
// Sends "GET <path> HTTP/1.1" to the server, prints the response headers,
// and on 200 OK saves the body to a local file named after the path.
// Exits with 0 on 200 OK and 1 for any other status or error.

// Returns the status code from a response like "HTTP/1.1 404 Not Found".
int statusCode(const string& response) {
    size_t space = response.find(' ');
    if (response.compare(0, 5, "HTTP/") != 0 || space == string::npos) return -1;
    return atoi(response.c_str() + space + 1);
}

int main (int argc, char** argv) {

    if (argc != 4) {
        cerr << "usage: " << argv[0] << " <server> <path> <port>" << endl;
        cerr << "example: " << argv[0] << " localhost /index.txt 8080" << endl;
        return 1;
    }

    // string for server
    string server = argv[1];

    // string for file name
    string file = argv[2];

    if (file.substr(0, 7) == "http://")
        file.erase(0, 7);

    if (file.substr(0, 8) == "https://")
        file.erase(0, 8);

    if (file.empty() || file[0] != '/')
        file = "/" + file;          // a request path always starts with /

    //initializing the port that will be listend to
    int serverPort = atoi(argv[3]);
    if (serverPort != 80 && serverPort != 8080) {
        cerr << "Server port must be 80 or 8080" << endl;
        return 1;
    }

    //setting hostent to server IP name
    struct hostent* host = gethostbyname(server.c_str());
    if (host == NULL) {
        cerr << "unknown host: " << server << endl;
        return 1;
    }
    sockaddr_in sendSockAddr;
    bzero((char*) &sendSockAddr, sizeof(sendSockAddr));
    sendSockAddr.sin_family = AF_INET;
    sendSockAddr.sin_addr = *(struct in_addr*) host->h_addr_list[0];
    sendSockAddr.sin_port = htons(serverPort);
    //creating a socket using TCP
    int clientSd = socket(AF_INET, SOCK_STREAM, 0);
    int connectStatus = connect(clientSd, (sockaddr*)&sendSockAddr, sizeof(sendSockAddr));
    if (connectStatus < 0) {
        cerr << "failed to connect to the server" << endl;
        return 1;
    }

    string request = "GET " + file + " HTTP/1.1\r\n" +
                     "Host: " + server + "\r\n" +
                     "Connection: close\r\n\r\n";   //create the http request

    if (write(clientSd, request.c_str(), request.size()) < 0) { //send info to server
        cerr << "failed to send the request" << endl;
        close(clientSd);
        return 1;
    }

    // read until the server closes the connection
    string response;
    char buffer[4096];
    ssize_t n;
    while ((n = read(clientSd, buffer, sizeof(buffer))) > 0)
        response.append(buffer, n);
    close(clientSd);

    size_t headerEnd = response.find("\r\n\r\n");
    if (headerEnd == string::npos) {
        cerr << "incomplete response from server" << endl;
        return 1;
    }
    string headers = response.substr(0, headerEnd);
    string body = response.substr(headerEnd + 4);
    cout << headers << endl;

    int status = statusCode(response);
    if (status != 200) {
        cerr << "request failed with status " << status << endl;
        return 1;
    }

    // save the body under the last part of the path, e.g. /docs/a.txt -> a.txt
    string outName = file.substr(file.rfind('/') + 1);
    if (outName.empty()) outName = "index.html";
    ofstream out(outName.c_str(), ios::binary);
    out << body;
    cout << endl << "Saved " << body.size() << " bytes to " << outName << endl;
    return 0;
}
