#include "server.h"
#include <errno.h>

#define DEFAULT_ROOM "Lobby"

// USE THESE LOCKS AND COUNTER TO SYNCHRONIZE
extern int numReaders;
extern pthread_mutex_t rw_lock;
extern pthread_mutex_t mutex;

extern struct node *head;
extern struct Room *roomHead;
extern const char *server_MOTD;

extern int activeClientThreads;
extern pthread_cond_t clientsDone;


/*
 *Main thread for each client.  Receives all messages
 *and passes the data off to the correct function.  Receives
 *a pointer to the file descriptor for the socket the thread
 *should listen on
 */

char *trimwhitespace(char *str)
{
  char *end;

  // Trim leading space
  while(isspace((unsigned char)*str)) str++;

  if(*str == 0)  // All spaces?
    return str;

  // Trim trailing space
  end = str + strlen(str) - 1;
  while(end > str && isspace((unsigned char)*end)) end--;

  // Write new null terminator character
  end[1] = '\0';

  return str;
}

// Notify the server when a client thread has finished.
void clientThreadFinished() {
   pthread_mutex_lock(&mutex);

   activeClientThreads--;
   pthread_cond_broadcast(&clientsDone);

   pthread_mutex_unlock(&mutex);
}

void *client_receive(void *ptr) {
   int client = *(int *) ptr;  // socket

   free(ptr);
  
   int received, i;
   char buffer[MAXBUFF], sbuffer[MAXBUFF];  //data buffer of 2K  
   char tmpbuf[MAXBUFF];  //data temp buffer of 1K  
   char cmd[MAXBUFF], username[USERNAMELENGTH];
   char *arguments[80];

   struct node *currentUser;
   struct Room *defaultRoom;

   // Create the guest username
   snprintf(username, sizeof(username), "guest%d", client);

   pthread_mutex_lock(&mutex);
   head = insertFirstU(head, client, username);

   currentUser = findUserBySocket(head, client);
   defaultRoom = findRoom(roomHead, DEFAULT_ROOM);

   // Add the guest to the lobby
   if(currentUser != NULL && defaultRoom != NULL) {
    if(addMember(currentUser, defaultRoom) == 1) {
      printf("%s joined the Lobby.\n", username);
    }
    else {
    // Remove the user if their lobby membership can't be created
    head = removeUser(head, currentUser);
    currentUser = NULL;
    }
   }
   else {
    // Remove the user if registration or Lobby lookup has failed
    if(currentUser != NULL) {
      head = removeUser(head, currentUser);
    }
    currentUser = NULL;
   }
   pthread_mutex_unlock(&mutex);

   if(currentUser == NULL) {
    printf("Error: Could not initialize client %d.\n", client);
    close(client);
    clientThreadFinished();
    return NULL;
   }
    
   send(client  , server_MOTD , strlen(server_MOTD) , 0 ); // Send Welcome Message of the Day.

   while (1) {
       
      if ((received = read(client, buffer, MAXBUFF - 1)) > 0) {
      
            buffer[received] = '\0'; 
            strcpy(cmd, buffer);  
            strcpy(sbuffer, buffer);
         
            /////////////////////////////////////////////////////
            // we got some data from a client

            // 1. Tokenize the input in buf (split it on whitespace)

            // get the first token 

            i = 0;
             arguments[i] = strtok(cmd, delimiters);

            // walk through other tokens 

             while( arguments[i] != NULL && i < 79) {
                arguments[i] = trimwhitespace(arguments[i]);
                i++; 
                arguments[i] = strtok(NULL, delimiters);
             } 

             // Handle an empty cmd 
             if(arguments[0] == NULL) {
              memset(buffer, 0, sizeof(buffer));
              continue;
             }

             /////////////////////////////////////////////////////
             // 2. Execute command: TODO

             if(strcmp(arguments[0], "create") == 0)
             {
                // Check whether the user provided a room name
                if(arguments[1] == NULL) {
                  snprintf(buffer, sizeof(buffer), "Please provide a room name.\nchat>");
                }
                // Check whether the room name is too long
                else if(strlen(arguments[1]) >= ROOMNAMELENGTH) {
                  snprintf(buffer, sizeof(buffer), "Room name is too long.\nchat>");
                }
                else {
                  pthread_mutex_lock(&mutex);

                  // Check whether the room already exists
                  if(findRoom(roomHead, arguments[1]) != NULL) {
                    snprintf(buffer, sizeof(buffer), "Room already exists.\nchat>");
                  }
                  else {
                    // Create the new room and add it to the room list
                    roomHead = insertRoom(roomHead, arguments[1]);

                    if(roomHead != NULL) {
                      snprintf(buffer, sizeof(buffer), "Room %s created successfully.\nchat>", arguments[1]);
                    }
                    else {
                      snprintf(buffer, sizeof(buffer), "Error creating room.\nchat>");
                    }
                  }
                  pthread_mutex_unlock(&mutex);
                }

                send(client, buffer, strlen(buffer), 0);
              }

            else if (strcmp(arguments[0], "join") == 0)
            {

              // Check whether the user provided a room name
              if(arguments[1] == NULL) {
                snprintf(buffer, sizeof(buffer), "Please provide a room name.\nchat>");
              }
              else{
                pthread_mutex_lock(&mutex);

                // Find the desired room
                struct Room *room = findRoom(roomHead, arguments[1]);
                
                if(room == NULL) {
                  snprintf(buffer, sizeof(buffer), "Room does not exist.\nchat>");
                }

                // Check whether the user already belongs to the room
                else if(isMember(currentUser, room)) {
                  snprintf(buffer, sizeof(buffer), "You are already in this room.\nchat>");
                }
                else if(addMember(currentUser, room)== 1) {
                  snprintf(buffer, sizeof(buffer), "You joined %s successfully.\nchat>", arguments[1]);
                }
                else{
                  snprintf(buffer, sizeof(buffer), "Error joining room.\nchat>");
                }

                pthread_mutex_unlock(&mutex);

              }

              send(client, buffer, strlen(buffer), 0);
            }


else if(strcmp(arguments[0], "leave") == 0)
{
   // Check whether the user provided a room name
   if(arguments[1] == NULL) {
      snprintf(buffer, sizeof(buffer), "Please provide a room name.\nchat>");
   }
   else {
      pthread_mutex_lock(&mutex);

      // Find the desired room
      struct Room *room = findRoom(roomHead, arguments[1]);

      // Check whether the room exists
      if(room == NULL) {
         snprintf(buffer, sizeof(buffer), "Room does not exist.\nchat>");
      }
      // Check whether the user belongs to the room
      else if(!isMember(currentUser, room)) {
         snprintf(buffer, sizeof(buffer), "You are not in this room.\nchat>");
      }
      // Remove the user from the room
      else if(removeMember(currentUser, room) == 1) {
         snprintf(buffer, sizeof(buffer), "You left %s successfully.\nchat>", arguments[1]);
      }
      else {
         snprintf(buffer, sizeof(buffer), "Error leaving room.\nchat>");
      }

      pthread_mutex_unlock(&mutex);
   }

   send(client, buffer, strlen(buffer), 0);
}

  else if (strcmp(arguments[0], "connect") == 0) {

     // Check whether the user provided a username
   if(arguments[1] == NULL) {
      snprintf(buffer, sizeof(buffer), "Please provide a username.\nchat>");
   }
   else {
      pthread_mutex_lock(&mutex);

      // Find the user the client wants to connect to
      struct node *targetUser = findU(head, arguments[1]);

      // Check whether the requested user exists
      if(targetUser == NULL) {
         snprintf(buffer, sizeof(buffer), "User does not exist.\nchat>");
      }
      // Prevent users from connecting to themselves
      else if(targetUser == currentUser) {
         snprintf(buffer, sizeof(buffer), "You cannot connect to yourself.\nchat>");
      }
      // Check whether the users are already connected
      else if(isDirectlyConnected(currentUser, targetUser)) {
         snprintf(buffer, sizeof(buffer), "You are already connected to %s.\nchat>", arguments[1]);
      }
      // Establish the direct connection
      else if(addDirectConnection(currentUser, targetUser) == 1) {
         snprintf(buffer, sizeof(buffer), "You are now connected to %s.\nchat>", arguments[1]);
      }
      else {
         snprintf(buffer, sizeof(buffer), "Error connecting to user.\nchat>");
      }

      pthread_mutex_unlock(&mutex);
   }

   send(client, buffer, strlen(buffer), 0);
  }
  
  else if (strcmp(arguments[0], "disconnect") == 0) { 

   // Check whether the user provided a username
   if(arguments[1] == NULL) {
      snprintf(buffer, sizeof(buffer), "Please provide a username.\nchat>");
   }
   else {
      pthread_mutex_lock(&mutex);

      // Find the user the client wants to disconnect from
      struct node *targetUser = findU(head, arguments[1]);

      // Check whether the requested user exists
      if(targetUser == NULL) {
         snprintf(buffer, sizeof(buffer), "User does not exist.\nchat>");
      }
      // Prevent users from disconnecting from themselves
      else if(targetUser == currentUser) {
         snprintf(buffer, sizeof(buffer), "You cannot disconnect from yourself.\nchat>");
      }
      // Check whether the users are directly connected
      else if(!isDirectlyConnected(currentUser, targetUser)) {
         snprintf(buffer, sizeof(buffer), "You are not connected to %s.\nchat>", arguments[1]);
      }
      // Remove the direct connection
      else if(removeDirectConnection(currentUser, targetUser) == 1) {
         snprintf(buffer, sizeof(buffer), "You disconnected from %s.\nchat>", arguments[1]);
      }
      else {
         snprintf(buffer, sizeof(buffer), "Error disconnecting from user.\nchat>");
      }

      pthread_mutex_unlock(&mutex);
   }

   send(client, buffer, strlen(buffer), 0);
  }                  

    else if (strcmp(arguments[0], "rooms") == 0) {
      pthread_mutex_lock(&mutex);

      // Start the room list response
      snprintf(buffer, sizeof(buffer), "Available rooms:\n");

      // Start at the first room in the room list
      struct Room *currentRoom = roomHead;

      // Add each room name to the response
      while(currentRoom != NULL) {

      // Make sure there is enough space in the response buffer
      if(strlen(buffer) + strlen(currentRoom->name) + 2 >= sizeof(buffer)) {
        break;
      }

      strcat(buffer, currentRoom->name);
      strcat(buffer, "\n");

      currentRoom = currentRoom->next;
   }

   // Display a message if no rooms exist
   if(roomHead == NULL) {
      snprintf(buffer, sizeof(buffer), "No rooms available.\n");
   }

   pthread_mutex_unlock(&mutex);

   // Add the chat prompt
   if(strlen(buffer) + strlen("chat>") < sizeof(buffer)) {
      strcat(buffer, "chat>");
   }

   send(client, buffer, strlen(buffer), 0);
}

   else if (strcmp(arguments[0], "users") == 0) {
    pthread_mutex_lock(&mutex);
    
    // Start the response
    snprintf(buffer, sizeof(buffer), "Connected users:\n");

    // Start at the first user in the user list
    struct node *user = head;

    // Add each connected user's username to the response
    while(user != NULL) {
      // Check that there is enough space in the buffer
      if(strlen(buffer) + strlen(user->username) + 2 >= sizeof(buffer)) {
        break;
      }

      strcat(buffer, user->username);
      strcat(buffer, "\n");
      user = user->next;
    }

    // Add the chat prompt
    if(strlen(buffer) + strlen("chat>") < sizeof(buffer)) {
      strcat(buffer, "chat>");
    }

    pthread_mutex_unlock(&mutex);
    send(client, buffer, strlen(buffer), 0);


  } else if (strcmp(arguments[0], "login") == 0) {
   // Check whether the user provided a username
   if(arguments[1] == NULL) {
      snprintf(buffer, sizeof(buffer), "Please provide a username.\nchat>");
   }
      // Check whether the username is too long
      else if(strlen(arguments[1]) >= USERNAMELENGTH) {
        snprintf(buffer, sizeof(buffer), "Username is too long.\nchat>");
   }
   else {
      pthread_mutex_lock(&mutex);

      // Check whether the username is already taken
      struct node *existingUser = findU(head, arguments[1]);

      if(existingUser != NULL && existingUser != currentUser) {
         snprintf(buffer, sizeof(buffer), "Username is already taken.\nchat>");
      }
      // Rename the current user
      else if(renameUser(head, currentUser, arguments[1]) == 1) {
         snprintf(buffer, sizeof(buffer), "Username changed to %s successfully.\nchat>", arguments[1]);
      }
      else {
         snprintf(buffer, sizeof(buffer), "Error changing username.\nchat>");
      }

      pthread_mutex_unlock(&mutex);
   }

   send(client, buffer, strlen(buffer), 0);
}

    else if (strcmp(arguments[0], "help") == 0 ) {
      sprintf(buffer, "login <username> - \"login with username\" \ncreate <room> - \"create a room\" \njoin <room> - \"join a room\" \nleave <room> - \"leave a room\" \nusers - \"list all users\" \nrooms -  \"list all rooms\" \nconnect <user> - \"connect to user\" \nexit - \"exit chat\" \n");
      send(client , buffer , strlen(buffer) , 0 ); // send back to client 
      }

      else if (strcmp(arguments[0], "exit") == 0 || strcmp(arguments[0], "logout") == 0) {
        // Remove the user from the connected-user list, all rooms, and all direct connections.
        pthread_mutex_lock(&mutex);

        head = removeUser(head, currentUser);
        currentUser = NULL;

        pthread_mutex_unlock(&mutex);

        // Close the client's socket connection.
        close(client);

        // Stop this client's thread.
        break;
      }
                    
      else {
         /////////////////////////////////////////////////////////////
         // 3. sending a message

         // Store the socket numbers of users who should receive the message
         int recipientSockets[max_clients];
         int recipientCount = 0;

         // Protect the shared user, room, and connection lists
         pthread_mutex_lock(&mutex);

         // Format the message using the sender's actual username
         snprintf(tmpbuf, sizeof(tmpbuf), "\n::%s> %.*s\nchat>", currentUser->username, (int)(sizeof(tmpbuf) - USERNAMELENGTH - 20), sbuffer);

         // Start at the first connected user
         struct node *recipient = head;

         while(recipient != NULL) {

          // Do not send the message back to the sender
          if(recipient != currentUser) {

            int sharesRoom = 0;

            // Check whether the sender and recipient share a room
            struct user_room *userRoom = currentUser->rooms;

            while(userRoom != NULL && !sharesRoom) {

              if(isMember(recipient, userRoom->room)) {
                sharesRoom = 1;
              }

              userRoom = userRoom->next;
            }

            // Check whether the recipient has a direct connection
            if(sharesRoom || isDirectlyConnected(currentUser, recipient)) {

              // Save the recipient's socket for message delivery
              if(recipientCount < max_clients) {
                recipientSockets[recipientCount] = recipient->socket;
                recipientCount++;
              }
            }
          }

          recipient = recipient->next;
        }

        pthread_mutex_unlock(&mutex);

        // Send the message only to eligible recipients
        for(i = 0; i < recipientCount; i++) {
          send(recipientSockets[i], tmpbuf, strlen(tmpbuf), 0);
        }
      }

      memset(buffer, 0, sizeof(buffer));
      }
      else{
        // Retry if the read was interrupted
        if(received < 0 && errno == EINTR) {
          continue;
        }

        // Remove the disconnected user from the list of connected users
        // Remove the disconnected user from all rooms and direct connections
        pthread_mutex_lock(&mutex);

        if(currentUser != NULL) {
          head = removeUser(head, currentUser); 
          currentUser = NULL;
        }

        pthread_mutex_unlock(&mutex);

        // Close the disconnected client's socket
        close(client);
        break;
      }
   }

   return NULL;
} 