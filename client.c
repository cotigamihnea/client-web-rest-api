#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include "helpers.h"
#include "requests.h"
#include "parson.h"
#include "client_commands.h"

#define SERVER_IP "63.32.125.183"
#define SERVER_PORT 8081
#define SERVER_API "/api/v1/tema/admin"
#define AVERAGE_SIZE 1000

int main(int argc, char* argv[]) {
  char* input = calloc(AVERAGE_SIZE, sizeof(char));
  char* username_logged = calloc(AVERAGE_SIZE, sizeof(char));
  char* password_logged = calloc(AVERAGE_SIZE, sizeof(char));
  char* jwt_token = calloc(AVERAGE_SIZE, sizeof(char));
  char* cookie = calloc(AVERAGE_SIZE, sizeof(char));
  int connected = 0; // admin connected
  int user_connected = 0; // user connected
  int sockfd;

  while (1) {
	sockfd = open_connection(SERVER_IP, SERVER_PORT, AF_INET, SOCK_STREAM, 0);
	fgets(input, AVERAGE_SIZE, stdin);
	input[strcspn(input, "\n")] = '\0';

	/* in acest while am implementat functionarea pentru fiecare comanda printr-o 
	simpla secventa de if-uri */
	if (strcmp(input, "login_admin") == 0) {
	  handle_admin_login(sockfd, &connected, &user_connected, username_logged,
						 password_logged, cookie);
	} else if (strcmp(input, "add_user") == 0) {
	  add_user_handler(sockfd, connected, cookie);
	} else if (strcmp(input, "get_users") == 0) {
	  get_users_handler(sockfd, connected, cookie);
	} else if (strcmp(input, "delete_user") == 0) {
	  delete_user_handler(sockfd, connected, cookie);
	} else if (strcmp(input, "logout_admin") == 0) {
	  logout_admin_handler(sockfd, &connected, cookie);
	} else if (strcmp(input, "login") == 0) {
	  handle_user_login(sockfd, &user_connected, connected, username_logged,
						password_logged, cookie);
	} else if (strcmp(input, "logout") == 0) {
	  handle_user_logout(sockfd, &user_connected, cookie, jwt_token);
	} else if (strcmp(input, "get_access") == 0) {
	  handle_get_access(sockfd, user_connected, cookie, jwt_token);
	} else if (strcmp(input, "add_movie") == 0) {
	  handle_add_movie(sockfd, user_connected, jwt_token);
	} else if (strcmp(input, "get_movies") == 0) {
	  handle_get_movies(sockfd, user_connected, jwt_token);
	} else if (strcmp(input, "get_movie") == 0) {
	  handle_get_movie(sockfd, user_connected, jwt_token);
	} else if (strcmp(input, "update_movie") == 0) {
	  handle_update_movie(sockfd, user_connected, jwt_token);
	} else if (strcmp(input, "delete_movie") == 0) {
	  handle_delete_movie(sockfd, user_connected, jwt_token);
	} else if (strcmp(input, "add_collection") == 0) {
	  handle_add_collection(sockfd, user_connected, jwt_token);
	} else if (strcmp(input, "get_collections") == 0) {
	  handle_get_collections(sockfd, user_connected, jwt_token);
	} else if (strcmp(input, "get_collection") == 0) {
	  handle_get_collection(sockfd, user_connected, jwt_token);
	} else if (strcmp(input, "delete_collection") == 0) {
	  handle_delete_collection(sockfd, user_connected, jwt_token);
	} else if (strcmp(input, "add_movie_to_collection") == 0) {
	  handle_add_movie_to_collection(sockfd, user_connected, jwt_token);
	} else if (strcmp(input, "delete_movie_from_collection") == 0) {
	  handle_delete_movie_from_collection(sockfd, user_connected, jwt_token);
	} else if (strcmp(input, "exit") == 0) {
	  exit(0);
	} else {
	  printf("Unknown command.\n");
	}
  }
  return 0;
}