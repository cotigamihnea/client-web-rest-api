#ifndef CLIENT_COMMANDS_H
#define CLIENT_COMMANDS_H

int get_status_code(const char * response);
void handle_admin_login(int sockfd, int *connected, int *user_connected,
                        char *username_logged, char *password_logged,
                        char *cookie);
void add_user_handler(int sockfd, int connected, char *cookie);
void get_users_handler(int sockfd, int connected, char *cookie);
void delete_user_handler(int sockfd, int connected, char *cookie);
void logout_admin_handler(int sockfd, int *connected, char *cookie);
void handle_user_login(int sockfd, int *user_connected, int connected,
                       char *username_logged, char *password_logged,
                       char *cookie);
void handle_user_logout(int sockfd, int *user_connected, char *cookie, char *jwt_token);
void handle_get_access(int sockfd, int user_connected, char *cookie, char *jwt_token);
void handle_add_movie(int sockfd, int user_connected, char *jwt_token);
void handle_get_movies(int sockfd, int user_connected, char *jwt_token);
void handle_get_movie(int sockfd, int user_connected, char *jwt_token);
void handle_update_movie(int sockfd, int user_connected, char *jwt_token);
void handle_delete_movie(int sockfd, int user_connected, char *jwt_token);
void handle_add_collection(int sockfd, int user_connected, char *jwt_token);
void handle_get_collections(int sockfd, int user_connected, char *jwt_token);
void handle_get_collection(int sockfd, int user_connected, char *jwt_token);
void handle_delete_collection(int sockfd, int user_connected, char *jwt_token);
void handle_add_movie_to_collection(int sockfd, int user_connected, char *jwt_token);
void handle_delete_movie_from_collection(int sockfd, int user_connected, char *jwt_token);

#endif


