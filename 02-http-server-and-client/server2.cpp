#include<iostream>
#include <pthread.h>
#include <sys/types.h>    // socket, bind
#include <sys/socket.h>   // socket, bind, listen, inet_ntoa
#include <netinet/in.h>   // htonl, htons, inet_ntoa
#include <arpa/inet.h>    // inet_ntoa
#include <netdb.h>     // gethostbyname
#include <unistd.h>    // read, write, close
#include <strings.h>     // bzero
#include <netinet/tcp.h>  // SO_REUSEADDR
#include <sys/uio.h>      // writev
#include <sys/time.h>
#include <fstream>
#include <cerrno>
#include <cstdio>
#include <ctime>
#include <string>
#define SERVERPORT 8080

using namespace std;



//thread data struct for pthread create
struct thread_data {
   int sd;
   int threadId;
};

// Sends the whole buffer, since write() may send only part of it.
static bool writeAll(int sd, const char* data, size_t size) {
    while (size > 0) {
        ssize_t sent = write(sd, data, size);
        if (sent <= 0) return false;
        data += sent;
        size -= sent;
    }
    return true;
}

// Builds a complete HTTP response with status line, headers and body.
static string buildResponse(const string& status, const string& body) {
    time_t now = time(nullptr);
    char date[64];
    strftime(date, sizeof(date), "%a, %d %b %Y %H:%M:%S GMT", gmtime(&now));
    return "HTTP/1.1 " + status + "\r\n" +
           "Date: " + date + "\r\n" +
           "Content-Length: " + to_string(body.size()) + "\r\n" +
           "Content-Type: text/plain\r\n" +
           "Connection: close\r\n\r\n" + body;
}

// Decides the status for a requested path and loads the file if allowed.
// Only files in the server's current folder can be served:
//   400 Bad Request   - request line isn't "GET <path> HTTP/1.1" with a Host header
//   401 Unauthorized  - secret.txt, or the OS denies read permission
//   403 Forbidden     - path goes into a subfolder or up with ".."
//   404 Not Found     - no such file
static string handleRequest(const string& headers, string& body) {
    // request line: GET <path> HTTP/1.1
    size_t lineEnd = headers.find("\r\n");
    string requestLine = headers.substr(0, lineEnd);
    size_t firstSpace = requestLine.find(' ');
    size_t lastSpace = requestLine.rfind(' ');
    if (requestLine.compare(0, 4, "GET ") != 0 || firstSpace == lastSpace ||
        requestLine.substr(lastSpace + 1) != "HTTP/1.1" ||
        headers.find("\r\nHost:") == string::npos) {
        return "400 Bad Request";
    }

    string fileName = requestLine.substr(firstSpace + 1, lastSpace - firstSpace - 1);
    if (!fileName.empty() && fileName[0] == '/')
        fileName = fileName.substr(1);   // "/index.txt" means index.txt here

    // check access rules BEFORE touching the file system
    if (fileName.find("..") != string::npos || fileName.find('/') != string::npos)
        return "403 Forbidden";
    if (fileName == "secret.txt")
        return "401 Unauthorized";
    if (fileName.empty())
        return "404 Not Found";

    FILE* file = fopen(fileName.c_str(), "rb");
    if (file == NULL)
        return errno == EACCES ? "401 Unauthorized" : "404 Not Found";

    char chunk[4096];
    size_t n;
    while ((n = fread(chunk, 1, sizeof(chunk), file)) > 0)
        body.append(chunk, n);
    fclose(file);
    return "200 OK";
}

//thread server method for handling one client connection
void* thread_server(void *ptr) {

    thread_data* data =  (struct thread_data*) ptr;
    int sd = data->sd;
    int id = data->threadId;
    delete data;

    // read until the blank line that ends the request headers
    string headers;
    char buffer[1024];
    while (headers.find("\r\n\r\n") == string::npos && headers.size() < 8192)
    {
        ssize_t n = read(sd, buffer, sizeof(buffer));
        if (n <= 0) break;               // client closed or error
        headers.append(buffer, n);
    }

    string body;
    string status = headers.find("\r\n\r\n") == string::npos
                    ? "400 Bad Request" : handleRequest(headers, body);
    if (status != "200 OK")
        body = status + "\n";

    cout << "[thread " << id << "] " << headers.substr(0, headers.find("\r\n"))
         << " -> " << status << endl;

    string response = buildResponse(status, body);
    writeAll(sd, response.data(), response.size());
    close(sd);
    return nullptr;
}

int main (int argc, char** argv) {


    // The server takes no arguments; it serves files from the current folder.
    if (argc != 1) {
        cerr << "usage: " << argv[0] << "   (serves the current folder on port "
             << SERVERPORT << ")" << endl;
        return -1;
    }


    //allocating databuf array and accepting the sockets to connect to client
    sockaddr_in acceptSock;
    bzero((char*) &acceptSock, sizeof(acceptSock));  // zero out the data structure
    acceptSock.sin_family = AF_INET;   // using IP
    acceptSock.sin_addr.s_addr = htonl(INADDR_ANY); // listen on any address this computer has
    acceptSock.sin_port = htons(SERVERPORT);  // set the port to listen on
    int serverSd = socket(AF_INET, SOCK_STREAM, 0); // creates a new socket for IP using TCP
    const int on = 1;
    setsockopt(serverSd, SOL_SOCKET, SO_REUSEADDR, (char *) &on, sizeof(int));  // this lets us reuse the socket without waiting for hte OS to recycle it

    // Bind the socket
    if (bind(serverSd, (sockaddr*) &acceptSock, sizeof(acceptSock)) < 0) {  // bind the socket using the parameters we set earlier
        perror("bind");
        return -1;
    }
    cout << "Serving files from the current folder on port " << SERVERPORT << endl;
    
    // Listen on the socket
    int n = 5;
    listen(serverSd, n);  // listen on the socket and allow up to n connections to wait.

    sockaddr_in newsock;   // place to store parameters for the new connection
    socklen_t newsockSize = sizeof(newsock);
    int count = 0;
    while(true)
    {
        int newSd = accept(serverSd, (sockaddr *)&newsock, &newsockSize);  // grabs the new connection and assigns it a temporary socket
        if(newSd <= 0 )
        {
            cerr << "Unable to connect to client!" << endl;
            continue;
        }
        thread_data *data = new thread_data;    //create the struct
        data->sd = newSd;    
        data->threadId = count;
        pthread_t thread;
        count++;
        int result = pthread_create(&thread, nullptr, thread_server, (void*) data);
        if ( result != 0 ){
            cerr << "Unable to create thread" << endl;
            delete data;
            close(newSd);
            continue;
        }
        pthread_detach(thread);   // thread cleans itself up when it finishes
    }

    // Getting the response 

    return 0;

}

