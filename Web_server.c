#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define MY_PORT 3490
#define BACKLOG 10
#define THREAD_POOL_SIZE 5 

/*creo la coda */
struct salaAttesa {
    int client_fd;
    struct salaAttesa *next;
};

struct salaAttesa *head = NULL;

/*condizioni per utilizzare i mutex*/
pthread_mutex_t mutex_coda = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond_coda = PTHREAD_COND_INITIALIZER;

void aggiungiInCoda(int client_fd) {
    struct salaAttesa *new_node = malloc(sizeof(struct salaAttesa));
    new_node->client_fd = client_fd;
    new_node->next = NULL;

    if (head == NULL) {
        head = new_node;
    } else {
        struct salaAttesa *current = head;
        while (current->next != NULL) {
            current = current->next;
        }
        current->next = new_node;
    }
}

int estraiDallaCoda() {
    if (head == NULL) return -1;
    struct salaAttesa *temp = head;
    int client_fd = temp->client_fd;
    head = head->next;
    free(temp);
    return client_fd;
}

/*funzione che fa da lavoratore che i singoli thread eseguono*/
void *lavoratore(void *arg) {
    while(1) {
        int client_fd;

        /*client in coda*/
        pthread_mutex_lock(&mutex_coda);
        while (head == NULL) {
            pthread_cond_wait(&cond_coda, &mutex_coda);
        }
        client_fd = estraiDallaCoda();
        pthread_mutex_unlock(&mutex_coda);

        /*client acquisito*/
        if (client_fd != -1) {
            char buffer[2048];
            int bytes_received = recv(client_fd, buffer, sizeof(buffer) - 1, 0);

            if (bytes_received > 0) {
                buffer[bytes_received] = '\0'; 
                char method[16], path[1024], filename[1024];
                
                /*faccio la richiesta di parsing tramite sscanf*/
                sscanf(buffer, "%15s %1023s", method, path);
                printf("[Thread %lu] Richiesto file: %s\n", (unsigned long)pthread_self(), path);

                /*leggo il file*/
                if (strcmp(path, "/") == 0) {
                    strcpy(filename, "./public/Web_server.html");
                } else {
                    sprintf(filename, "./public%s", path);
                }

                /*apro il file*/
                FILE *file = fopen(filename, "rb");

                if (file == NULL) {
                    printf("-> File non trovato: %s\n", filename);
                    perror("Errore apertura file");
                    /*se il file non esiste genero un errore 404 generico*/
                    char *not_found = "HTTP/1.1 404 Not Found\r\n"
                                      "Content-Type: text/html\r\n"
                                      "Connection: close\r\n"
                                      "\r\n"
                                      "<h1>404 - Pagina non trovata</h1>"
                                      "<p>Il server C non riesce a trovare questo file.</p>";
                    send(client_fd, not_found, strlen(not_found), 0);
                    printf("-> Inviato Errore 404\n");
                } else {
                    /*file esistente*/
                    
                    /*invio in formato HTTP*/
                    char *header = "HTTP/1.1 200 OK\r\n"
                                   "Connection: close\r\n"
                                   "\r\n";
                    send(client_fd, header, strlen(header), 0);

                    
                    char file_buffer[4096];
                    size_t bytes_read;
                    
                    while ((bytes_read = fread(file_buffer, 1, sizeof(file_buffer), file)) > 0) {
                        send(client_fd, file_buffer, bytes_read, 0);
                    }
                    
                    fclose(file);
                    printf("-> File inviato con successo!\n");
                }
            }
            
            /*chiudo la connessione con il client tramite close del socket*/
            close(client_fd);
        }
    }
    return NULL;
}


int main() {
    int sockfd, new_fd;
    struct sockaddr_in my_addr;    
    struct sockaddr_in their_addr; 
    socklen_t sin_size;            

    /*creo i thread*/
    pthread_t thread_pool[THREAD_POOL_SIZE];
    for (int i = 0; i < THREAD_POOL_SIZE; i++) {
        pthread_create(&thread_pool[i], NULL, lavoratore, NULL);
    }
    printf("Server avviato. Pool di %d thread pronti.\n", THREAD_POOL_SIZE);

    sockfd = socket(PF_INET, SOCK_STREAM, 0);
    if (sockfd == -1) { perror("Errore socket"); return 1; }

    int opt = 1;
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)); 

    memset(&my_addr, 0, sizeof(my_addr)); 
    my_addr.sin_family = AF_INET;
    my_addr.sin_port = htons(MY_PORT);
    my_addr.sin_addr.s_addr = INADDR_ANY; 

    if (bind(sockfd, (struct sockaddr *)&my_addr, sizeof(my_addr)) == -1) {
        perror("Errore bind"); return 1;
    }

    if (listen(sockfd, BACKLOG) == -1) {
        perror("Errore listen"); return 1;
    }
    
    printf("In ascolto sulla porta %d...\n", MY_PORT);

    while(1){
        sin_size = sizeof(their_addr);
        new_fd = accept(sockfd, (struct sockaddr *)&their_addr, &sin_size);
        if (new_fd == -1) continue;

        /*avvio i mutex per creare la coda*/
        pthread_mutex_lock(&mutex_coda);
        aggiungiInCoda(new_fd);
        pthread_cond_signal(&cond_coda); 
        pthread_mutex_unlock(&mutex_coda);
    }

    close(sockfd);
    return 0;
}