#include "wsServer.h"
#include <stdio.h>      // Standard input/output functions (e.g., printf, perror)
#include <stdlib.h>     // Standard library functions (e.g., exit, malloc)
#include <string.h>     // String manipulation functions (e.g., strlen, strstr, memcpy)
#include <unistd.h>     // POSIX operating system API (e.g., close, read, write)
#include <sys/socket.h> // Socket programming functions (e.g., socket, bind, listen, accept)
#include <netinet/in.h> // Internet domain sockets (e.g., sockaddr_in, htons, htonl)
#include <arpa/inet.h>  // Functions for manipulating IP addresses (e.g., inet_ntoa)
#include <time.h>       // For seeding random number generator (for masking key)
#include <pthread.h>    // For multi-threading (pthreads)

// Platform-specific byte order conversions for 64-bit integers
#if defined(__APPLE__)
  #include <libkern/OSByteOrder.h>
  #define htobe64(x) OSSwapHostToBigInt64(x)
  #define be64toh(x) OSSwapBigToHostInt64(x)
#elif defined(__linux__)
  #include <endian.h> // provides htobe64 and be64toh on Linux
#else
  #error "Platform not supported: Please define byte order macros for your OS."
#endif

// Include OpenSSL headers for SHA-1 and Base64 encoding
#include <openssl/sha.h> // For SHA-1 hashing
#include <openssl/evp.h> // For Base64 encoding (EVP_EncodeBlock)
// Note: BIO and BUFFER headers are not strictly needed for EVP_EncodeBlock,
// but were included in the previous version, so keeping them for consistency.
#include <openssl/bio.h>
#include <openssl/buffer.h>

#define BUFFER_SIZE 2048 // Size of the buffer for receiving data
#define MAX_PAYLOAD_SIZE 1024 // Maximum size for WebSocket payload in this example

static int PORT;
// WebSocket Opcode definitions
typedef enum {
    WS_OPCODE_CONTINUATION = 0x0,
    WS_OPCODE_TEXT         = 0x1,
    WS_OPCODE_BINARY       = 0x2,
    WS_OPCODE_CLOSE        = 0x8,
    WS_OPCODE_PING         = 0x9,
    WS_OPCODE_PONG         = 0xA
} ws_opcode_t;

// Structure to hold client information for the linked list
typedef struct client_node {
    int sock_fd;
    struct client_node *next;
} client_node_t;

// Global head of the linked list of connected clients
client_node_t *clients_head = NULL;
// Mutex to protect access to the clients linked list
pthread_mutex_t clients_mutex;

/**
 * @brief Adds a client's socket file descriptor to the global list of connected clients.
 * This function is thread-safe.
 * @param sock_fd The socket file descriptor of the new client.
 */
void add_client(int sock_fd) {
    pthread_mutex_lock(&clients_mutex); // Acquire mutex before modifying the list
    client_node_t *new_node = (client_node_t *)malloc(sizeof(client_node_t));
    if (new_node == NULL) {
        perror("Failed to allocate memory for new client node");
        pthread_mutex_unlock(&clients_mutex);
        return;
    }
    new_node->sock_fd = sock_fd;
    new_node->next = clients_head; // Add to the beginning of the list
    clients_head = new_node;
    printf("Client %d added to list. Total clients: (not counted, but added)\n", sock_fd);
    pthread_mutex_unlock(&clients_mutex); // Release mutex
}

/**
 * @brief Removes a client's socket file descriptor from the global list of connected clients.
 * This function is thread-safe.
 * @param sock_fd The socket file descriptor of the client to remove.
 */
void remove_client(int sock_fd) {
    pthread_mutex_lock(&clients_mutex); // Acquire mutex
    client_node_t *current = clients_head;
    client_node_t *prev = NULL;

    while (current != NULL && current->sock_fd != sock_fd) {
        prev = current;
        current = current->next;
    }

    if (current != NULL) { // Found the client
        if (prev == NULL) { // It's the head node
            clients_head = current->next;
        } else {
            prev->next = current->next;
        }
        free(current); // Free the node's memory
        printf("Client %d removed from list.\n", sock_fd);
    }
    pthread_mutex_unlock(&clients_mutex); // Release mutex
}


/**
 * @brief Calculates the SHA-1 hash of an input string.
 * @param input The null-terminated string to hash.
 * @param output_hash A 20-byte buffer to store the SHA-1 hash.
 */
void calculate_sha1(const char *input, unsigned char *output_hash) {
    SHA1((const unsigned char *)input, strlen(input), output_hash);
}

/**
 * @brief Base64 encodes a given byte array.
 * @param input The byte array to encode.
 * @param input_len The length of the input byte array.
 * @param output_buffer A buffer to store the null-terminated Base64 encoded string.
 * Ensure this buffer is large enough (approx. (input_len + 2) / 3 * 4 + 1).
 */
void base64_encode(const unsigned char *input, size_t input_len, char *output_buffer) {
    int encoded_len = EVP_EncodeBlock((unsigned char *)output_buffer, input, input_len);
    output_buffer[encoded_len] = '\0';
}

/**
 * @brief Reads a specific number of bytes from a socket.
 * @param sock_fd The socket file descriptor.
 * @param buf The buffer to read into.
 * @param len The number of bytes to read.
 * @return The number of bytes read, or -1 on error.
 */
ssize_t read_fully(int sock_fd, void *buf, size_t len) {
    size_t total_read = 0;
    ssize_t bytes_read;
    while (total_read < len) {
        bytes_read = read(sock_fd, (char *)buf + total_read, len - total_read);
        if (bytes_read <= 0) {
            return bytes_read; // Error or connection closed
        }
        total_read += bytes_read;
    }
    return total_read;
}

/**
 * @brief Reads a WebSocket frame from the client.
 * @param sock_fd The client socket file descriptor.
 * @param payload_buffer Buffer to store the unmasked payload.
 * @param max_payload_len Maximum size of the payload_buffer.
 * @param opcode Pointer to store the extracted opcode.
 * @return The length of the unmasked payload, or -1 on error/close.
 */
ssize_t read_websocket_frame(int sock_fd, char *payload_buffer, size_t max_payload_len, ws_opcode_t *opcode) {
    unsigned char header[2];
    ssize_t bytes_read;

    bytes_read = read_fully(sock_fd, header, 2);
    if (bytes_read <= 0) {
        return -1;
    }

    unsigned char fin = (header[0] >> 7) & 0x01;
  (void)(fin);
    *opcode = header[0] & 0x0F;

    unsigned char mask_bit = (header[1] >> 7) & 0x01;
    uint64_t payload_len = header[1] & 0x7F;

    if (!mask_bit) {
        fprintf(stderr, "Error: Client frame received without mask bit set from socket %d!\n", sock_fd);
        return -1;
    }

    if (payload_len == 126) {
        unsigned short ext_len;
        bytes_read = read_fully(sock_fd, &ext_len, 2);
        if (bytes_read <= 0) return -1;
        payload_len = ntohs(ext_len);
    } else if (payload_len == 127) {
        uint64_t ext_len;
        bytes_read = read_fully(sock_fd, &ext_len, 8);
        if (bytes_read <= 0) return -1;
        payload_len = be64toh(ext_len); // Use platform-specific conversion
    }

    if (payload_len > max_payload_len) {
        fprintf(stderr, "Error: Payload too large (%llu bytes) for socket %d, max allowed %zu bytes.\n", payload_len, sock_fd, max_payload_len);
        return -1;
    }

    unsigned char masking_key[4];
    bytes_read = read_fully(sock_fd, masking_key, 4);
    if (bytes_read <= 0) return -1;

    bytes_read = read_fully(sock_fd, payload_buffer, payload_len);
    if (bytes_read <= 0) return -1;

    for (uint64_t i = 0; i < payload_len; ++i) {
        payload_buffer[i] = payload_buffer[i] ^ masking_key[i % 4];
    }
    payload_buffer[payload_len] = '\0';

    return payload_len;
}

/**
 * @brief Sends a WebSocket frame to a specific client.
 * @param sock_fd The client socket file descriptor.
 * @param opcode The WebSocket opcode (e.g., WS_OPCODE_TEXT, WS_OPCODE_CLOSE).
 * @param payload The payload data to send.
 * @param payload_len The length of the payload data.
 * @param mask_data Boolean, true to mask the payload (server-to-client usually false).
 * @return 0 on success, -1 on error.
 */
int send_websocket_frame(int sock_fd, ws_opcode_t opcode, const char *payload, size_t payload_len, int mask_data) {
    unsigned char header[10];
    int header_len = 0;

    header[header_len++] = 0x80 | opcode;

    if (payload_len <= 125) {
        header[header_len++] = (mask_data ? 0x80 : 0x00) | payload_len;
    } else if (payload_len <= 65535) {
        header[header_len++] = (mask_data ? 0x80 : 0x00) | 126;
        header[header_len++] = (payload_len >> 8) & 0xFF;
        header[header_len++] = payload_len & 0xFF;
    } else {
        header[header_len++] = (mask_data ? 0x80 : 0x00) | 127;
        uint64_t pl_be = htobe64(payload_len); // Use platform-specific conversion
        memcpy(&header[header_len], &pl_be, 8);
        header_len += 8;
    }

    unsigned char masking_key[4];
    if (mask_data) {
        srand(time(NULL));
        for (int i = 0; i < 4; ++i) {
            masking_key[i] = rand() % 256;
        }
        memcpy(&header[header_len], masking_key, 4);
        header_len += 4;
    }

    if (write(sock_fd, header, header_len) != header_len) {
        perror("write header failed");
        return -1;
    }

    char *masked_payload = NULL;
    if (mask_data) {
        masked_payload = (char *)malloc(payload_len);
        if (!masked_payload) {
            perror("malloc for masked_payload failed");
            return -1;
        }
        for (size_t i = 0; i < payload_len; ++i) {
            masked_payload[i] = payload[i] ^ masking_key[i % 4];
        }
    }

    if (write(sock_fd, mask_data ? masked_payload : payload, payload_len) != (ssize_t)payload_len) {
        perror("write payload failed");
        if (mask_data) free(masked_payload);
        return -1;
    }

    if (mask_data) free(masked_payload);
    return 0;
}

/**
 * @brief Broadcasts a text message to all currently connected WebSocket clients.
 * This function is thread-safe.
 * @param message The null-terminated string message to broadcast.
 */
void broadcast_message(const char *message) {
    if (message == NULL) return;
    size_t message_len = strlen(message);

    pthread_mutex_lock(&clients_mutex); // Acquire mutex before iterating the list
    client_node_t *current = clients_head;
    // printf("Broadcasting message: '%s' to all connected clients.\n", message);
    while (current != NULL) {
        // Send as a text frame, unmasked (server-to-client)
        if (send_websocket_frame(current->sock_fd, WS_OPCODE_TEXT, message, message_len, 0) != 0) {
            fprintf(stderr, "Failed to broadcast to client %d. It might be disconnected.\n", current->sock_fd);
            // In a more robust server, you might want to remove this client here
            // but doing so while iterating requires careful list manipulation or a separate cleanup pass.
        }
        current = current->next;
    }
    pthread_mutex_unlock(&clients_mutex); // Release mutex
}

/**
 * @brief Thread function to handle a single client connection.
 * @param arg A pointer to the client's socket file descriptor (int *).
 * @return NULL on thread exit.
 */
void *handle_client(void *arg) {
    // Detach the thread so its resources are automatically reclaimed on exit
    // without needing a join from the main thread.
    pthread_detach(pthread_self());

    int client_sock_fd = *((int *)arg); // Dereference the passed socket FD
    free(arg); // Free the memory allocated in main for the socket FD pointer

    add_client(client_sock_fd); // Add client to the global list

    char buffer[BUFFER_SIZE] = {0};
    ssize_t bytes_received;

    // Read the HTTP handshake request
    bytes_received = read(client_sock_fd, buffer, BUFFER_SIZE - 1);
    if (bytes_received < 0) {
        perror("read failed during handshake");
        goto end_client_connection;
    }
    buffer[bytes_received] = '\0';
    printf("Client %d: Received HTTP Request:\n%s\n", client_sock_fd, buffer);

    // --- WebSocket Handshake Logic ---
    if (strstr(buffer, "Upgrade: websocket") != NULL &&
        strstr(buffer, "Connection: Upgrade") != NULL) {

        printf("Client %d: Detected WebSocket Upgrade request.\n", client_sock_fd);

        char *key_start = strstr(buffer, "Sec-WebSocket-Key: ");
        char sec_websocket_key[256] = {0};

        if (key_start) {
            key_start += strlen("Sec-WebSocket-Key: ");
            char *key_end = strstr(key_start, "\r\n");

            if (key_end) {
                memcpy(sec_websocket_key, key_start, key_end - key_start);
                sec_websocket_key[key_end - key_start] = '\0';
                printf("Client %d: Extracted Sec-WebSocket-Key: '%s'\n", client_sock_fd, sec_websocket_key);

                const char *websocket_guid = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
                char combined_key[512];
                snprintf(combined_key, sizeof(combined_key), "%s%s", sec_websocket_key, websocket_guid);

                unsigned char sha1_hash[SHA_DIGEST_LENGTH];
                calculate_sha1(combined_key, sha1_hash);

                char sec_websocket_accept[64];
                base64_encode(sha1_hash, SHA_DIGEST_LENGTH, sec_websocket_accept);
                printf("Client %d: Sec-WebSocket-Accept: '%s'\n", client_sock_fd, sec_websocket_accept);

                char response[BUFFER_SIZE];
                snprintf(response, sizeof(response),
                         "HTTP/1.1 101 Switching Protocols\r\n"
                         "Upgrade: websocket\r\n"
                         "Connection: Upgrade\r\n"
                         "Sec-WebSocket-Accept: %s\r\n\r\n",
                         sec_websocket_accept);

                write(client_sock_fd, response, strlen(response));
                printf("Client %d: WebSocket Handshake Response Sent.\n", client_sock_fd);

                printf("Client %d: WebSocket handshake complete. Entering communication loop.\n", client_sock_fd);

                // --- WebSocket Communication Loop ---
                char client_payload[MAX_PAYLOAD_SIZE + 1];
                ws_opcode_t opcode;
                ssize_t payload_len;

                while (1) {
                    payload_len = read_websocket_frame(client_sock_fd, client_payload, MAX_PAYLOAD_SIZE, &opcode);

                    if (payload_len <= 0) {
                        printf("Client %d: Disconnected or error during read. Closing connection.\n", client_sock_fd);
                        break; // Exit communication loop
                    }

                    switch (opcode) {
                        case WS_OPCODE_TEXT:
                            printf("Client %d: Received Text Message (Length: %zd): '%s'\n", client_sock_fd, payload_len, client_payload);
                            // Simple echo server: send the received text back to the sender
                            if (send_websocket_frame(client_sock_fd, WS_OPCODE_TEXT, client_payload, payload_len, 0) == 0) {
                                printf("Client %d: Echoed text back.\n", client_sock_fd);
                            } else {
                                fprintf(stderr, "Client %d: Error sending echo.\n", client_sock_fd);
                            }

                            // Example of using broadcast (e.g., broadcast every 5th message)
                            // For a real chat, you'd broadcast all messages.
                            static int message_count = 0;
                            message_count++;
                            if (message_count % 5 == 0) {
                                char broadcast_msg[MAX_PAYLOAD_SIZE + 50];
                                snprintf(broadcast_msg, sizeof(broadcast_msg), "Server broadcast: '%s'", client_payload);
                                broadcast_message(broadcast_msg);
                            }
                            break;
                        case WS_OPCODE_CLOSE:
                            printf("Client %d: Received Close Frame. Sending Close Frame back and closing connection.\n", client_sock_fd);
                            send_websocket_frame(client_sock_fd, WS_OPCODE_CLOSE, NULL, 0, 0);
                            goto end_client_communication;
                        case WS_OPCODE_PING:
                            printf("Client %d: Received Ping Frame. Sending Pong Frame back.\n", client_sock_fd);
                            send_websocket_frame(client_sock_fd, WS_OPCODE_PONG, client_payload, payload_len, 0);
                            break;
                        case WS_OPCODE_PONG:
                            printf("Client %d: Received Pong Frame.\n", client_sock_fd);
                            break;
                        case WS_OPCODE_BINARY:
                            printf("Client %d: Received Binary Message (Length: %zd). Not handled in this example.\n", client_sock_fd, payload_len);
                            break;
                        default:
                            printf("Client %d: Received unknown/unsupported opcode: 0x%x\n", client_sock_fd, opcode);
                            send_websocket_frame(client_sock_fd, WS_OPCODE_CLOSE, NULL, 0, 0);
                            goto end_client_communication;
                    }
                }

            } else {
                printf("Client %d: Error: Sec-WebSocket-Key value not found or malformed.\n", client_sock_fd);
                write(client_sock_fd, "HTTP/1.1 400 Bad Request\r\n\r\n", strlen("HTTP/1.1 400 Bad Request\r\n\r\n"));
            }
        } else {
            printf("Client %d: Error: Sec-WebSocket-Key header not found.\n", client_sock_fd);
            write(client_sock_fd, "HTTP/1.1 400 Bad Request\r\n\r\n", strlen("HTTP/1.1 400 Bad Request\r\n\r\n"));
        }

    } else {
        // Not a WebSocket upgrade request, serve a simple HTTP response
        printf("Client %d: Not a WebSocket upgrade request. Sending simple HTTP response.\n", client_sock_fd);
        char *http_response = "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 12\r\n\r\nHello World!";
        write(client_sock_fd, http_response, strlen(http_response));
    }

end_client_communication:; // Label for goto
end_client_connection:;   // Label for goto
    remove_client(client_sock_fd); // Remove client from the global list
    close(client_sock_fd);         // Close the client socket
    printf("Client %d: Connection closed.\n\n", client_sock_fd);
    return NULL; // Thread function must return NULL
}


void ws_server_start(int port) {
  PORT = port;
    int server_fd, new_socket;
    struct sockaddr_in address;
    int addrlen = sizeof(address);

    // Initialize the mutex for the clients list
    if (pthread_mutex_init(&clients_mutex, NULL) != 0) {
        perror("pthread_mutex_init failed");
        exit(EXIT_FAILURE);
    }

    // 1. Create socket file descriptor
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    // Set up the server address structure
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    // Optional: Set socket option SO_REUSEADDR to allow reusing the address quickly
    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        perror("setsockopt failed");
        exit(EXIT_FAILURE);
    }

    // 2. Bind the socket to the specified IP address and port
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }

    // 3. Listen for incoming connections
    if (listen(server_fd, 10) < 0) {
        perror("listen failed");
        exit(EXIT_FAILURE);
    }

    printf("WebSocket server listening on port %d\n", PORT);
    printf("Waiting for connections...\n");

    // Main loop to accept and spawn threads for client connections
    while (1) {
        // 4. Accept a new connection
        if ((new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
            perror("accept failed");
            continue;
        }

        printf("New connection accepted from %s:%d (socket FD: %d)\n", inet_ntoa(address.sin_addr), ntohs(address.sin_port), new_socket);

        // Allocate memory for the socket FD to pass to the thread
        // This is crucial because new_socket is on the main thread's stack
        // and could change before the new thread starts executing.
        int *client_sock_ptr = (int *)malloc(sizeof(int));
        if (client_sock_ptr == NULL) {
            perror("Failed to allocate memory for client socket FD");
            close(new_socket);
            continue;
        }
        *client_sock_ptr = new_socket;

        pthread_t client_thread_id;
        // Create a new thread to handle the client connection
        if (pthread_create(&client_thread_id, NULL, handle_client, (void *)client_sock_ptr) != 0) {
            perror("pthread_create failed");
            close(new_socket);
            free(client_sock_ptr); // Free if thread creation fails
            continue;
        }
        // The main thread continues to loop and accept new connections.
        // The created thread will handle the client connection independently.
    }

    // This part is generally unreachable in an infinite server loop,
    // but included for completeness if the loop were to terminate.
    close(server_fd);
    pthread_mutex_destroy(&clients_mutex); // Destroy the mutex
}
