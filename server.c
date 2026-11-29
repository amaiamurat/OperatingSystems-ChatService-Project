#include "server.h"
#include <errno.h>

int chat_serv_sock_fd; //server socket

/////////////////////////////////////////////
// USE THESE LOCKS AND COUNTER TO SYNCHRONIZE

int numReaders = 0; // keep count of the number of readers

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;  // mutex lock
pthread_mutex_t rw_lock = PTHREAD_MUTEX_INITIALIZER;  // read/write lock

// Track active client threads during server shutdown
int activeClientThreads = 0; 
pthread_cond_t clientsDone = PTHREAD_COND_INITIALIZER;

volatile sig_atomic_t shutdownRequested = 0;

/////////////////////////////////////////////

char const *server_MOTD = "Thanks for connecting to the BisonChat Server.\n\nchat>";

struct node *head = NULL;

// Keep track of all chat rooms in the server
struct Room *roomHead = NULL;

int main(int argc, char **argv) {

   struct sigaction sa;
   memset(&sa, 0, sizeof(sa));
   sa.sa_handler = sigintHandler;
   sigemptyset(&sa.sa_mask);
   sa.sa_flags = 0;
   sigaction(SIGINT, &sa, NULL);
    
   //////////////////////////////////////////////////////
   // create the default room for all clients to join when 
   // initially connecting
   //////////////////////////////////////////////////////

   // Create the lobby room and store it in the room list
   roomHead = insertRoom(roomHead, DEFAULT_ROOM);

   // If the default room can't be created, stop the server
   if(roomHead == NULL) {
    printf("ErrorL Could not create the default Lobby room.\n");
    exit(EXIT_FAILURE);
   }
   
   // Open server socket
   chat_serv_sock_fd = get_server_socket();

   // step 3: get ready to accept connections
   if(start_server(chat_serv_sock_fd, BACKLOG) == -1) {
      printf("start server error\n");
      exit(1);
   }
   
   printf("Server Launched! Listening on PORT: %d\n", PORT);
    
   //Main execution loop
   while(1) {

    // Accept a connection, start a thread
    int new_client = accept_client(chat_serv_sock_fd);

    if(new_client == -1) {
      if(shutdownRequested) {
        break;
      }
      continue;
      }

      pthread_t new_client_thread;

      // Allocate separate memory for this client's socket descriptor.
      int *client_socket = malloc(sizeof(int));

      if(client_socket == NULL) {
        perror("malloc");
        close(new_client);
        continue;
      }

      *client_socket = new_client;

      // Count the new client thread before starting it.
      pthread_mutex_lock(&mutex);
      activeClientThreads++;
      pthread_mutex_unlock(&mutex);

      // Give the socket descriptor to the new client thread.
      if(pthread_create(&new_client_thread, NULL, client_receive, client_socket) != 0) {
         perror("pthread_create");
         close(new_client);
         free(client_socket);

         // Undo the thread count if creation failed.
         pthread_mutex_lock(&mutex);
         activeClientThreads--;
         pthread_cond_broadcast(&clientsDone);
         pthread_mutex_unlock(&mutex);
      }
      else {
         // The server does not need to join this client thread later.
         pthread_detach(new_client_thread);
      }
   }

   //////////////////////////////////////////////////////////
   // Close active client sockets and wait for their threads.
   //////////////////////////////////////////////////////////

   printf("\n--------CLOSING ACTIVE USERS--------\n");

   pthread_mutex_lock(&mutex);

   // Tell all connected clients to stop communicating.
   struct node *user = head;

   while(user != NULL) {
      shutdown(user->socket, SHUT_RDWR);
      user = user->next;
   }

   // Wait until all client threads have finished cleaning up.
   while(activeClientThreads > 0) {
      pthread_cond_wait(&clientsDone, &mutex);
   }

   pthread_mutex_unlock(&mutex);

   // Close the server socket.
   close(chat_serv_sock_fd);

   // Free the remaining room list.
   freeRooms(roomHead);
   roomHead = NULL;

   printf("Server shutdown complete.\n");

   pthread_cond_destroy(&clientsDone);
   pthread_mutex_destroy(&mutex);
   pthread_mutex_destroy(&rw_lock);

   return 0;
  }


int get_server_socket(char *hostname, char *port) {
    int opt = TRUE;   
    int master_socket;
    struct sockaddr_in address; 
    
    //create a master socket  
    if( (master_socket = socket(AF_INET , SOCK_STREAM , 0)) == 0)   
    {   
        perror("socket failed");   
        exit(EXIT_FAILURE);   
    }   
     
    //set master socket to allow multiple connections ,  
    //this is just a good habit, it will work without this  
    if( setsockopt(master_socket, SOL_SOCKET, SO_REUSEADDR, (char *)&opt,  
          sizeof(opt)) < 0 )   
    {   
        perror("setsockopt");   
        exit(EXIT_FAILURE);   
    }   
     
    //type of socket created  
    address.sin_family = AF_INET;   
    address.sin_addr.s_addr = INADDR_ANY;   
    address.sin_port = htons( PORT );   
         
    //bind the socket to localhost port 8888  
    if (bind(master_socket, (struct sockaddr *)&address, sizeof(address))<0)   
    {   
        perror("bind failed");   
        exit(EXIT_FAILURE);   
    }   

   return master_socket;
}


int start_server(int serv_socket, int backlog) {
   int status = 0;
   if ((status = listen(serv_socket, backlog)) == -1) {
      printf("socket listen error\n");
   }
   return status;
}


int accept_client(int serv_sock) {
   int reply_sock_fd = -1;
   socklen_t sin_size = sizeof(struct sockaddr_storage);
   struct sockaddr_storage client_addr;
   //char client_printable_addr[INET6_ADDRSTRLEN];

   // accept a connection request from a client
   // the returned file descriptor from accept will be used
   // to communicate with this client.
   if ((reply_sock_fd = accept(serv_sock,(struct sockaddr *)&client_addr, &sin_size)) == -1) {
      printf("socket accept error\n");
   }
   return reply_sock_fd;
}


/* Handle SIGINT (CTRL+C) */
void sigintHandler(int sig_num) {
  shutdownRequested = 1;
}