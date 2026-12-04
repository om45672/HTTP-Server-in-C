#include <stdio.h> // printf, perror, snprintf
#include <stdlib.h> // exit, EXIT_FAILURE
#include <string.h> // memset, strlen, strcmp
#include <unistd.h> // close
#include <sys/socket.h> // socket, setsocketopt, bind, listen, accept, recv, send
#include <netinet/in.h> // struct sockaddr_in, htons, INDADDR_ANY

#define PORT 8080
#define BUFFER_SIZE 4096

int main(void){ // fd = file descriptor
    int server_fd = socket(AF_INET, SOCK_STREAM, 0); // ip4 , TCP , 0 is default option for choosing TCP in sock stream
    
    if(server_fd < 0) {
        perror("Socket failed");
        exit(EXIT_FAILURE);
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof opt);

    struct sockaddr_in server_addr; // tell os which ip and port to assign the socket
    memset(&server_addr, 0, sizeof server_addr); // clear garbage values

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY; // listens to all network interfaces on your machine
    server_addr.sin_port = htons(PORT); // converts port number from host byte format to network by order

    if(bind(server_fd, (struct sockaddr *)&server_addr, sizeof server_addr) < 0) {
        perror("Bind failded");
        close(server_fd);
        exit(EXIT_FAILURE);
    } // expects a generic (struct sockaddr *) pointer so case &server_addr to match its signature

    if(listen(server_fd,10) < 0) { // 10 -> backlog (how many pending connections os will queue up while program is busy handling current client)
        perror("listen failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    printf("Server is running at http://localhost:%d\n", PORT);

    while(1) {
        int client_fd = accept(server_fd, NULL, NULL);  // client_fd handles each browser seperately
        if(client_fd < 0){
            perror("Accept failed");
            continue;
        }

        // Handle the client's request and respose here...

        // Recieve the HTTP request
        char buffer[BUFFER_SIZE];
        ssize_t bytes_read = recv(client_fd, buffer, BUFFER_SIZE - 1, 0); // buffer_size - 1 cuz have to add \0 to terminate the string

        if(bytes_read > 0) {
            buffer[bytes_read] = '\0'; // Safely null-teminate the recieved text
            printf("---- Incoming Request ---\n%s\n", buffer);

            char method[16] = {0};
            char path[256] = {0};
            sscanf(buffer, "%15s %255s", method, path); // read from string

            const char *status;
            const char *body;

            if(strcmp(path,"/") == 0) { // home 
                status = "200 OK";
                body = "<h1>Welcome!</h1><p>Your C HTTP server is alive.</p><a href='/about'>Go to About</a>";
            } else if (strcmp(path,"/about") == 0){ // /about
                status = "200 OK";
                body = "<h1>About Page</h1><p>Built from scratch with raw C sockets.</p><a href='/'>Back Home</a>";
            } else { // unavailable path
                status = "404 Not Found";
                body = "<h1>404 Not Found</h1><p>That route does not exist.</p>";
            }


            char response[BUFFER_SIZE];
            int response_len = snprintf( // to send format string
                response, sizeof response,
                "HTTP/1.1 %s\r\n"
                "Content-Type: text/html; charset=UTF-8\r\n"
                "Content-Length: %zu\r\n"
                "Connection: close\r\n"
                "\r\n"
                "%s",
                status, strlen(body), body
            );

            send(client_fd, response, response_len, 0);
        }

        close(client_fd);
    }

    close(server_fd);
    return 0;
}