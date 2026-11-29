#ifndef LIST_H
#define LIST_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#define USERNAMELENGTH 30
#define ROOMNAMELENGTH 30

// Declarations allow the structures to refer to each other
struct node;
struct Room;
struct room_member;
struct user_room;
struct direct_connection;

// Store info about each connected user

struct node {
   char username[USERNAMELENGTH];
   int socket;

   // Keep track of the rooms and direct connections for the user
   struct user_room *rooms;
   struct direct_connection *connections;

   struct node *next;
  
};

// Store each chat room and the list of users in it
struct Room {
  char name[ROOMNAMELENGTH];
  struct room_member *members;
  struct Room *next;
};

// Stores a user who belongs to a particular room
struct room_member {
  struct node *user;
  struct room_member *next;
};

// Stores a room that a user belongs to
struct user_room {
  struct Room *room;
  struct user_room *next;
};

// Store a direct connection to another user
struct direct_connection {
  struct node *user;
  struct direct_connection *next;
};

/////////////////// USERLIST //////////////////////////

//insert node at the first location
struct node* insertFirstU(struct node *head, int socket, char *username);

//find a node with given username
struct node* findU(struct node *head, char* username);

// Find a user using their socket descriptor
struct node* findUserBySocket(struct node *head, int socket);

// Rename an existing user if the new username is free 
int renameUser(struct node *head, struct node *user, char *username);

struct node* removeUser(struct node *head, struct node *user);

/////////////////// ROOMLIST //////////////////////////

// Create a room and insert it at the beginning of the room list
struct Room* insertRoom(struct Room *head, char *name);

// Find a room using a provided name
struct Room* findRoom(struct Room *head, char *name);

// Remove a room and its members
struct Room* removeRoom(struct Room *head, char *name);

void freeRooms(struct Room *head);

/////////////////// ROOM MEMBERSHIPS //////////////////////////

// Check if a user belongs to a room
bool isMember(struct node *user, struct Room *room);

// Add a user to a room
int addMember(struct node *user, struct Room *room);

// Remove a user from a room
int removeMember(struct node *user, struct Room *room);

/////////////////// DIRECT CONNECTION //////////////////////////

// Check if two users are directly connected
bool isDirectlyConnected(struct node *user, struct node *other);

// Establish a direct connection
int addDirectConnection(struct node *user, struct node *other);

// Remove the direct connection
int removeDirectConnection(struct node *user, struct node *other);

#endif



