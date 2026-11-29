#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include "list.h"

// Forward declaration
static int addDirectConnectionOne(struct node *user, struct node *other);


//insert link at the first location
struct node* insertFirstU(struct node *head, int socket, char *username) {

   // Do not insert a username that is too long
   if (username == NULL || strlen(username) >= USERNAMELENGTH) {
      return head;
   }

   if(findU(head,username) == NULL) {

       //create a link
       struct node *link = (struct node*) malloc(sizeof(struct node));

       if (link == NULL){
          return head;
       }

       link->socket = socket;

       // Copy the username without exceeding the size of the username array
       strcpy(link->username,username);

       // Init the user's room and direct connection lists
       link->rooms = NULL;
       link->connections = NULL;

       //point it to old first node
       link->next = head;

       //point first to new first node
       head = link;
   }
   else
       printf("Duplicate: %s\n", username);

   return head;
}


//find a link with given user
struct node* findU(struct node *head, char* username) {

   //start from the first link
   struct node* current = head;

   //if list is empty
   if(head == NULL || username == NULL) {
      return NULL;
   }

   // navigate through list
   while(current != NULL && strcmp(current->username, username) != 0) {

      // Go to next node
      current = current->next;
   }

   //if username found, return the current Link
   return current;
}


// Find a user using their socket descriptor
struct node* findUserBySocket(struct node *head, int socket) {

   struct node *current = head;

   while(current != NULL) {

      if(current->socket == socket) {
         return current;
      }

      current = current->next;
   }

   return NULL;
}


// Rename an existing user if the desired username is free
int renameUser(struct node *head, struct node *user, char *username) {

   // Make sure the user and username are valid
   if(user == NULL || username == NULL || username[0] == '\0') {
      return 0;
   }

   // Block a username that is too long
   if(strlen(username) >= USERNAMELENGTH) {
      return 0;
   }

   // Check if the desired username is taken
   struct node *existing = findU(head, username);

   if(existing != NULL && existing != user) {
      return 0;
   }

   // Update the username
   strcpy(user->username, username);

   return 1;
}


// Check if a user belongs to a room
bool isMember(struct node *user, struct Room *room) {

   if(user == NULL || room == NULL) {
      return false;
   }

   // Search the room's member list for this user.
   struct room_member *current = room->members;

   while(current != NULL) {

      if(current->user == user) {
         return true;
      }

      current = current->next;
   }

   return false;
}


// Add a user to a room
int addMember(struct node *user, struct Room *room) {

   if(user == NULL || room == NULL) {
      return 0;
   }

   // Don't add the same user to the same room more than once
   if(isMember(user, room)) {
      return 0;
   }

   // Create a membership node for the room's member list
   struct room_member *member = malloc(sizeof(struct room_member));

   if(member == NULL) {
      return 0;
   }

   member->user = user;
   member->next = room->members;
   room->members = member;

   // Create a node in the user's room list
   struct user_room *userRoom = malloc(sizeof(struct user_room));

   if(userRoom == NULL) {

      // If the second allocation fails, undo the room membership
      room->members = member->next;
      free(member);

      return 0;
   }

   userRoom->room = room;
   userRoom->next = user->rooms;
   user->rooms = userRoom;

   return 1;
}


// Remove a user from a room
int removeMember(struct node *user, struct Room *room) {

   if(user == NULL || room == NULL) {
      return 0;
   }

   // Find and remove the user from the room's member list
   struct room_member *currentMember = room->members;
   struct room_member *previousMember = NULL;

   while(currentMember != NULL && currentMember->user != user) {
      previousMember = currentMember;
      currentMember = currentMember->next;
   }

   if(currentMember == NULL) {
      return 0;
   }

   if(previousMember == NULL) {
      room->members = currentMember->next;
   }
   else {
      previousMember->next = currentMember->next;
   }

   free(currentMember);

   // Remove the room from the user's room list
   struct user_room *currentRoom = user->rooms;
   struct user_room *previousRoom = NULL;

   while(currentRoom != NULL && currentRoom->room != room) {
      previousRoom = currentRoom;
      currentRoom = currentRoom->next;
   }

   if(currentRoom != NULL) {

      if(previousRoom == NULL) {
         user->rooms = currentRoom->next;
      }
      else {
         previousRoom->next = currentRoom->next;
      }

      free(currentRoom);
   }

   return 1;
}


// Create a room and insert it at the beginning of the room list
struct Room* insertRoom(struct Room *head, char *name) {

   if(name == NULL || name[0] == '\0' ||
      strlen(name) >= ROOMNAMELENGTH) {
      return head;
   }

   // Do not create a room if its name is taken
   if(findRoom(head, name) != NULL) {
      return head;
   }

   struct Room *newRoom = malloc(sizeof(struct Room));

   if(newRoom == NULL) {
      return head;
   }

   strcpy(newRoom->name, name);

   // A new room opens with no members
   newRoom->members = NULL;

   // Insert the new room at the start of the room list
   newRoom->next = head;
   head = newRoom;

   return head;
}


// Find a room using its name
struct Room* findRoom(struct Room *head, char *name) {

   if(name == NULL) {
      return NULL;
   }

   struct Room *current = head;

   while(current != NULL) {

      if(strcmp(current->name, name) == 0) {
         return current;
      }

      current = current->next;
   }

   return NULL;
}


// Remove a room and its members
struct Room* removeRoom(struct Room *head, char *name) {

   if(name == NULL) {
      return head;
   }

   struct Room *current = head;
   struct Room *previous = NULL;

   while(current != NULL && strcmp(current->name, name) != 0) {
      previous = current;
      current = current->next;
   }

   if(current == NULL) {
      return head;
   }

   // Remove every user from the room before freeing it
   while(current->members != NULL) {
      struct node *user = current->members->user;
      removeMember(user, current);
   }

   // Remove the room from the main room list
   if(previous == NULL) {
      head = current->next;
   }
   else {
      previous->next = current->next;
   }

   free(current);

   return head;
}


// Free all rooms and their member nodes
void freeRooms(struct Room *head) {

   while(head != NULL) {

      struct Room *nextRoom = head->next;

      // Remove all memberships before freeing the room
      while(head->members != NULL) {
         struct node *user = head->members->user;
         removeMember(user, head);
      }

      free(head);
      head = nextRoom;
   }
}


// Check if two users are directly connected
bool isDirectlyConnected(struct node *user, struct node *other) {

   if(user == NULL || other == NULL) {
      return false;
   }

   struct direct_connection *current = user->connections;

   while(current != NULL) {

      if(current->user == other) {
         return true;
      }

      current = current->next;
   }

   return false;
}


// Add one direct connection to a user's connection list
static int addDirectConnectionOne(struct node *user, struct node *other) {

   if(isDirectlyConnected(user, other)) {
      return 1;
   }

   struct direct_connection *connection =
      malloc(sizeof(struct direct_connection));

   if(connection == NULL) {
      return 0;
   }

   connection->user = other;
   connection->next = user->connections;
   user->connections = connection;

   return 1;
}


// Establish a direct connection between two users
int addDirectConnection(struct node *user, struct node *other) {

   if(user == NULL || other == NULL || user == other) {
      return 0;
   }

   // A direct connection must appear in both users' connection lists
   if(isDirectlyConnected(user, other)) {
      return 0;
   }

   if(!addDirectConnectionOne(user, other)) {
      return 0;
   }

   if(!addDirectConnectionOne(other, user)) {

      // Undo the first addition if the second allocation fails
      removeDirectConnection(user, other);

      return 0;
   }

   return 1;
}


// Remove the direct connection between two users
int removeDirectConnection(struct node *user, struct node *other) {

   if(user == NULL || other == NULL) {
      return 0;
   }

   int removed = 0;

   // Remove the other user from the first user's connection list
   struct direct_connection *current = user->connections;
   struct direct_connection *previous = NULL;

   while(current != NULL) {

      if(current->user == other) {

         if(previous == NULL) {
            user->connections = current->next;
         }
         else {
            previous->next = current->next;
         }

         free(current);
         removed = 1;
         break;
      }

      previous = current;
      current = current->next;
   }

   // Remove the first user from the other user's connection list
   current = other->connections;
   previous = NULL;

   while(current != NULL) {

      if(current->user == user) {

         if(previous == NULL) {
            other->connections = current->next;
         }
         else {
            previous->next = current->next;
         }

         free(current);
         removed = 1;
         break;
      }

      previous = current;
      current = current->next;
   }

   return removed;
}


// Remove a user and clean up their room memberships and direct connections
struct node* removeUser(struct node *head, struct node *user) {

   if(user == NULL) {
      return head;
   }

   // Remove the user from every room they belong to
   while(user->rooms != NULL) {
      struct Room *room = user->rooms->room;
      removeMember(user, room);
   }

   // Remove every direct connection from both users' lists
   while(user->connections != NULL) {
      struct node *other = user->connections->user;
      removeDirectConnection(user, other);
   }

   // Find the user in the main user list
   struct node *current = head;
   struct node *previous = NULL;

   while(current != NULL && current != user) {
      previous = current;
      current = current->next;
   }

   if(current == NULL) {
      return head;
   }

   // Remove the user from the main user list
   if(previous == NULL) {
      head = current->next;
   }
   else {
      previous->next = current->next;
   }

   free(current);

   return head;
}
