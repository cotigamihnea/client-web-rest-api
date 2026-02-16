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

#define SERVER_IP "63.32.125.183"
#define SERVER_PORT 8081
#define SERVER_API "/api/v1/tema/admin"
#define AVERAGE_SIZE 1000


int get_status_code(const char *response) {
	if (response == NULL) return 0;
	const char * status_start = strstr(response, "HTTP/");
	if (status_start == NULL) return 0;

	int status_code;
	sscanf(status_start, "HTTP/%*s %d", & status_code);
	return status_code;
}

void handle_admin_login(int sockfd, int *connected, int *user_connected,
						char *username_logged, char *password_logged,
						char *cookie) {
	if (*connected) {
		printf("ERROR: Esti deja autentificat.\n");
		return;
	}

	if (*user_connected) {
		printf("ERROR: Trebuie sa te deconectezi ca utilizator inainte de a te autentifica ca admin.\n");
		return;
	}

	char username[AVERAGE_SIZE];
	char password[AVERAGE_SIZE];

	printf("username=");
	fgets(username, AVERAGE_SIZE, stdin);
	username[strcspn(username, "\n")] = '\0';

	printf("password=");
	fgets(password, AVERAGE_SIZE, stdin);
	password[strcspn(password, "\n")] = '\0';

	JSON_Value * root_value = json_value_init_object();
	JSON_Object * root_object = json_value_get_object(root_value);
	json_object_set_string(root_object, "username", username);
	json_object_set_string(root_object, "password", password);
	char * serialized_string = json_serialize_to_string(root_value);

	char * message = compute_post_request(SERVER_IP, SERVER_API "/login",
		"application/json", & serialized_string, 1,
		NULL, 0, NULL);
	send_to_server(sockfd, message);
	char * response = receive_from_server(sockfd);

	int status = get_status_code(response);
	if (status >= 200 && status < 300) {
		char * cookie_start = strstr(response, "Set-Cookie: ");
		if (cookie_start != NULL) {
			cookie_start += strlen("Set-Cookie: ");
			char * cookie_end = strstr(cookie_start, ";");
			if (cookie_end != NULL) {
				strncpy(cookie, cookie_start, cookie_end - cookie_start);
				cookie[cookie_end - cookie_start] = '\0';
				printf("SUCCESS: Autentificare reusita!\n");
				*connected = 1;
				strcpy(username_logged, username);
				strcpy(password_logged, password);
			} else {
				printf("ERROR: Autentificat, dar nu s-a gasit cookie-ul.\n");
			}
		} else {
			printf("ERROR: Autentificat, dar nu s-a primit cookie.\n");
		}
	} else {
		printf("ERROR: (%d) Autentificare esuata.\n", status);
	}

	json_free_serialized_string(serialized_string);
	json_value_free(root_value);
	free(message);
	free(response);
}

void add_user_handler(int sockfd, int connected, char *cookie) {
	if (!connected) {
		printf("ERROR: Trebuie sa fii autentificat ca admin.\n");
		return;
	}

	char username[AVERAGE_SIZE], password[AVERAGE_SIZE];
	printf("username=");
	fgets(username, AVERAGE_SIZE, stdin);
	username[strcspn(username, "\n")] = '\0';

	printf("password=");
	fgets(password, AVERAGE_SIZE, stdin);
	password[strcspn(password, "\n")] = '\0';

	JSON_Value *root_value = json_value_init_object();
	JSON_Object *root_object = json_value_get_object(root_value);
	json_object_set_string(root_object, "username", username);
	json_object_set_string(root_object, "password", password);
	char *serialized_string = json_serialize_to_string(root_value);

	char *cookies_array[1] = { cookie };

	char *message = compute_post_request(SERVER_IP, SERVER_API "/users",
										 "application/json", &serialized_string, 1,
										 cookies_array, 1, NULL);
	send_to_server(sockfd, message);
	char *response = receive_from_server(sockfd);

	int status = get_status_code(response);
	if (status >= 200 && status < 300) {
		printf("SUCCESS: Utilizator adaugat cu succes.\n");
	} else {
		printf("ERROR: (%d) Adaugare utilizator esuata.\n", status);
	}

	json_free_serialized_string(serialized_string);
	json_value_free(root_value);
	free(message);
	free(response);
}

void get_users_handler(int sockfd, int connected, char *cookie) {
	if (!connected) {
		printf("ERROR: Trebuie sa fii autentificat ca admin.\n");
		return;
	}

	char *cookies_array[1] = { cookie };

	char *message = compute_get_request(SERVER_IP, SERVER_API "/users",
										NULL, NULL, cookies_array, 1, NULL);
	send_to_server(sockfd, message);
	char *response = receive_from_server(sockfd);

	int status = get_status_code(response);
	if (status >= 200 && status < 300) {
		char *body = strstr(response, "{");
		if (body == NULL) {
			printf("ERROR: (%d) raspuns invalid.\n", status);
			free(message);
			free(response);
			return;
		}

		JSON_Value *root_value = json_parse_string(body);
		JSON_Object *root_object = json_value_get_object(root_value);
		JSON_Array *users = json_object_get_array(root_object, "users");

		printf("SUCCESS: Lista utilizatorilor\n");

		for (int i = 0; i < json_array_get_count(users); ++i) {
			JSON_Object *user_obj = json_array_get_object(users, i);
			const char *username = json_object_get_string(user_obj, "username");
			const char *password = json_object_get_string(user_obj, "password");

			printf("#%d %s:%s\n", i + 1, username, password);
		}

		json_value_free(root_value);
	} else {
		printf("ERROR: (%d) Vizualizare utilizatori esuata.\n", status);
	}

	free(message);
	free(response);
}

void delete_user_handler(int sockfd, int connected, char *cookie) {
    if (!connected) {
        printf("ERROR: Trebuie sa fii autentificat ca admin.\n");
        return;
    }

    char username[AVERAGE_SIZE];
    printf("username=");
    if (fgets(username, sizeof(username), stdin) == NULL) {
        printf("ERROR: Eroare la citirea username-ului.\n");
        return;
    }
    username[strcspn(username, "\n")] = '\0';

    size_t max_username_len = 1000;
    if (strlen(username) > max_username_len) {
        username[max_username_len] = '\0';
    }

    size_t url_size = strlen(SERVER_API) + strlen("/users/") + strlen(username) + 1;
    char *url = malloc(url_size);
    if (!url) {
        printf("ERROR: Eroare alocare memorie pentru url.\n");
        return;
    }

    snprintf(url, url_size, "%s/users/%s", SERVER_API, username);

    char *cookies_array[1] = { cookie };

    char *message = compute_delete_request(SERVER_IP, url, cookies_array, 1, NULL);
    send_to_server(sockfd, message);
    char *response = receive_from_server(sockfd);

    int status = get_status_code(response);
    if (status >= 200 && status < 300) {
        printf("SUCCESS: Utilizator sters\n");
    } else {
        printf("ERROR: (%d) Stergerea utilizatorului a esuat.\n", status);
    }

    free(message);
    free(response);
    free(url);
}

void logout_admin_handler(int sockfd, int *connected, char *cookie) {
	if (!(*connected)) {
		printf("ERROR: Trebuie sa fii autentificat ca admin.\n");
		return;
	}

	char *cookies_array[1] = { cookie };

	char *message = compute_get_request(SERVER_IP, SERVER_API "/logout",
										NULL, NULL, cookies_array, 1, NULL);
	send_to_server(sockfd, message);
	char *response = receive_from_server(sockfd);

	int status = get_status_code(response);
	if (status >= 200 && status < 300) {
		printf("SUCCESS: Logout reusit.\n");
		*connected = 0;
		memset(cookie, 0, AVERAGE_SIZE);
	} else {
		printf("ERROR (%d): Logout esuat.\n", status);
	}

	free(message);
	free(response);
}

void handle_user_login(int sockfd, int *user_connected, int connected,
					   char *username_logged, char *password_logged,
					   char *cookie) {
	if (*user_connected) {
		printf("ERROR: Esti deja autentificat ca utilizator.\n");
		return;
	}
	if (connected) {
		printf("ERROR: Esti autentificat ca admin.\n");
		return;
	}

	char admin_username[AVERAGE_SIZE];
	char username[AVERAGE_SIZE];
	char password[AVERAGE_SIZE];

	printf("admin_username=");
	fgets(admin_username, AVERAGE_SIZE, stdin);
	admin_username[strcspn(admin_username, "\n")] = '\0';

	printf("username=");
	fgets(username, AVERAGE_SIZE, stdin);
	username[strcspn(username, "\n")] = '\0';

	printf("password=");
	fgets(password, AVERAGE_SIZE, stdin);
	password[strcspn(password, "\n")] = '\0';

	JSON_Value *root_value = json_value_init_object();
	JSON_Object *root_object = json_value_get_object(root_value);
	json_object_set_string(root_object, "admin_username", admin_username);
	json_object_set_string(root_object, "username", username);
	json_object_set_string(root_object, "password", password);

	char *serialized_string = json_serialize_to_string(root_value);

	char *message = compute_post_request(SERVER_IP, "/api/v1/tema/user/login",
										 "application/json", &serialized_string,
										 1, NULL, 0, NULL);
	send_to_server(sockfd, message);
	char *response = receive_from_server(sockfd);
	int status = get_status_code(response);

	if (status >= 200 && status < 300) {
		char *cookie_start = strstr(response, "Set-Cookie: ");
		if (cookie_start != NULL) {
			cookie_start += strlen("Set-Cookie: ");
			char *cookie_end = strstr(cookie_start, ";");
			if (cookie_end != NULL) {
				strncpy(cookie, cookie_start, cookie_end - cookie_start);
				cookie[cookie_end - cookie_start] = '\0';
				printf("SUCCESS: Autentificare utilizator reusita!\n");
				*user_connected = 1;
				strcpy(username_logged, username);
				strcpy(password_logged, password);
			} else {
				printf("ERROR: Autentificat, dar nu s-a gasit cookie-ul.\n");
			}
		} else {
			printf("ERROR: Autentificat, dar nu s-a primit cookie.\n");
		}
	} else {
		printf("ERROR: (%d) Autentificare utilizator esuata.\n", status);
	}

	json_free_serialized_string(serialized_string);
	json_value_free(root_value);
	free(message);
	free(response);
}

void handle_user_logout(int sockfd, int *user_connected, char *cookie, char *jwt_token) {
	if (!*user_connected) {
		printf("ERROR: Trebuie sa fii autentificat ca utilizator.\n");
		return;
	}

	char *cookies_array[1];
	cookies_array[0] = cookie;

	char *message = compute_get_request(SERVER_IP, "/api/v1/tema/user/logout",
										NULL, NULL, cookies_array, 1, NULL);
	send_to_server(sockfd, message);
	char *response = receive_from_server(sockfd);

	int status = get_status_code(response);
	if (status >= 200 && status < 300) {
		printf("SUCCESS: Utilizator delogat!\n");
		*user_connected = 0;
		memset(cookie, 0, AVERAGE_SIZE);
		memset(jwt_token, 0, AVERAGE_SIZE);
	} else {
		printf("ERROR (%d): Logout esuat.\n", status);
	}

	free(message);
	free(response);
}

void handle_get_access(int sockfd, int user_connected, char *cookie, char *jwt_token) {
	if (!user_connected) {
		printf("ERROR: Trebuie sA fii autentificat ca utilizator.\n");
		return;
	}

	char *cookies_array[1];
	cookies_array[0] = cookie;

	char *message = compute_get_request(SERVER_IP, "/api/v1/tema/library/access",
										NULL, NULL, cookies_array, 1, NULL);
	send_to_server(sockfd, message);
	char *response = receive_from_server(sockfd);

	int status = get_status_code(response);
	if (status >= 200 && status < 300) {
		char *body = strstr(response, "{");
		if (body != NULL) {
			JSON_Value *val = json_parse_string(body);
			JSON_Object *obj = json_value_get_object(val);
			const char *token = json_object_get_string(obj, "token");

			if (token) {
				strcpy(jwt_token, token);
				printf("SUCCESS: Token JWT primit!\n");
			} else {
				printf("ERROR: Token-ul nu a fost gasit in raspuns.\n");
			}

			json_value_free(val);
		} else {
			printf("ERROR: Nu s-a gasit body-ul JSON.\n");
		}
	} else {
		printf("ERROR: (%d) Obtinerea tokenului a esuat.\n", status);
	}

	free(message);
	free(response);
}

void handle_add_movie(int sockfd, int user_connected, char *jwt_token) {
	if (!user_connected) {
		printf("ERROR: Trebuie sa fii autentificat ca utilizator.\n");
		return;
	}

	if (strlen(jwt_token) == 0) {
		printf("ERROR: Nu ai token de acces.\n");
		return;
	}

	char title[AVERAGE_SIZE], year_str[10], description[AVERAGE_SIZE], rating_str[10];

	printf("title=");
	fgets(title, sizeof(title), stdin);
	title[strcspn(title, "\n")] = '\0';

	char *message = compute_get_request(SERVER_IP, "/api/v1/tema/library/movies",
		NULL, NULL, NULL, 0, jwt_token);
	send_to_server(sockfd, message);
	char *response = receive_from_server(sockfd);

	char *body = strstr(response, "[");
	int exists = 0;
	if (body) {
		JSON_Value *val = json_parse_string(body);
		JSON_Array *movies = json_value_get_array(val);

		for (size_t i = 0; i < json_array_get_count(movies); ++i) {
			JSON_Object *movie = json_array_get_object(movies, i);
			const char *existing_title = json_object_get_string(movie, "title");
			if (existing_title && strcmp(existing_title, title) == 0) {
				exists = 1;
				break;
			}
		}

		json_value_free(val);
		free(message);
	}

	printf("year=");
	fgets(year_str, sizeof(year_str), stdin);
	year_str[strcspn(year_str, "\n")] = '\0';

	printf("description=");
	fgets(description, sizeof(description), stdin);
	description[strcspn(description, "\n")] = '\0';

	printf("rating=");
	fgets(rating_str, sizeof(rating_str), stdin);
	rating_str[strcspn(rating_str, "\n")] = '\0';

	if (exists) {
		printf("WARNING: Filmul cu titlul \"%s\" exista deja.\n", title);
		free(response);
		return;
	}
	int year = atoi(year_str);
	double rating = atof(rating_str);

	JSON_Value *root_value = json_value_init_object();
	JSON_Object *root_obj = json_value_get_object(root_value);

	json_object_set_string(root_obj, "title", title);
	json_object_set_number(root_obj, "year", year);
	json_object_set_string(root_obj, "description", description);
	json_object_set_number(root_obj, "rating", rating);

	char *serialized = json_serialize_to_string_pretty(root_value);

	char *body_data[1];
	body_data[0] = serialized;

	message = compute_post_request(SERVER_IP, "/api/v1/tema/library/movies", "application/json",
		body_data, 1, NULL, 0, jwt_token);

	send_to_server(sockfd, message);
	free(message);
	free(response);
	response = receive_from_server(sockfd);

	int status = get_status_code(response);
	if (status >= 200 && status < 300) {
		printf("SUCCESS: Film adaugat\n");

		char *body = strstr(response, "{");
		if (body) {
			JSON_Value *val = json_parse_string(body);
			json_value_free(val);
		}
	} else {
		printf("ERROR (%d): Nu s-a putut adauga filmul.\n", status);
	}

	json_free_serialized_string(serialized);
	json_value_free(root_value);
	free(response);
}


void handle_get_movies(int sockfd, int user_connected, char *jwt_token) {
	if (!user_connected) {
		printf("ERROR: Trebuie sa fii autentificat ca utilizator.\n");
		return;
	}

	if (strlen(jwt_token) == 0) {
		printf("ERROR: Nu ai token de acces.\n");
		return;
	}

	char *message = compute_get_request(SERVER_IP, "/api/v1/tema/library/movies",
										NULL, NULL, NULL, 0, jwt_token);
	send_to_server(sockfd, message);
	char *response = receive_from_server(sockfd);

	int status = get_status_code(response);
	if (status >= 200 && status < 300) {
		char *body = strstr(response, "[");
		if (body != NULL) {
			JSON_Value *val = json_parse_string(body);
			JSON_Array *movies = json_value_get_array(val);
			size_t count = json_array_get_count(movies);

			printf("SUCCESS: Lista filmelor\n");
			for (size_t i = 0; i < count; i++) {
				JSON_Object *movie = json_array_get_object(movies, i);
				const char *title = json_object_get_string(movie, "title");
				int id = (int) json_object_get_number(movie, "id");

				if (title) {
					printf("#%d \"%s\"\n", id, title);
				}
			}

			json_value_free(val);
		} else {
			printf("ERROR: Nu s-a gasit array-ul JSON.\n");
		}
	} else {
		printf("ERROR (%d): Afisarea listei filmelor a esuat.\n", status);
	}

	free(message);
	free(response);
}
void handle_get_movie(int sockfd, int user_connected, char *jwt_token) {
	if (!user_connected) {
		printf("ERROR: Trebuie sa fii autentificat ca utilizator.\n");
		return;
	}

	if (strlen(jwt_token) == 0) {
		printf("ERROR: Nu ai token de acces.\n");
		return;
	}

	char id_str[10];
	printf("id=");
	fgets(id_str, sizeof(id_str), stdin);
	id_str[strcspn(id_str, "\n")] = '\0';

	char full_url[100];
	snprintf(full_url, sizeof(full_url), "/api/v1/tema/library/movies/%s", id_str);

	char *message = compute_get_request(SERVER_IP, full_url, NULL, NULL, NULL, 0, jwt_token);
	send_to_server(sockfd, message);
	char *response = receive_from_server(sockfd);

	int status = get_status_code(response);
	if (status >= 200 && status < 300) {
		char *body = strstr(response, "\r\n\r\n");
		if (body != NULL) {
			body += 4;

			JSON_Value *val = json_parse_string(body);
			if (val == NULL) {
				printf("ERROR: Raspuns invalid.\n");
				free(message);
				free(response);
				return;
			}
			JSON_Object *obj = json_value_get_object(val);

			printf("SUCCESS: Detalii film\n");

			const char *title = json_object_get_string(obj, "title");
			if (title)
				printf("title: %s\n", title);

			if (json_object_has_value_of_type(obj, "year", JSONNumber)) {
				printf("year: %.0f\n", json_object_get_number(obj, "year"));
			}

			const char *description = json_object_get_string(obj, "description");
			if (description)
				printf("description: %s\n", description);

			if (json_object_has_value(obj, "rating")) {
				JSON_Value *rating_val = json_object_get_value(obj, "rating");
				JSON_Value_Type rating_type = json_value_get_type(rating_val);

				double rating = 0;
				if (rating_type == JSONNumber) {
					rating = json_object_get_number(obj, "rating");
				} else if (rating_type == JSONString) {
					const char *rating_str = json_object_get_string(obj, "rating");
					rating = atof(rating_str);
				}
				printf("rating: %.1f\n", rating);
			}

			json_value_free(val);
		} else {
			printf("ERROR: Nu s-a gasit body-ul JSON.\n");
		}
	} else {
		printf("ERROR (%d): Nu s-au putut obtine detaliile filmului.\n", status);
	}

	free(message);
	free(response);
}

void handle_update_movie(int sockfd, int user_connected, char *jwt_token) {
	if (!user_connected) {
		printf("ERROR: Trebuie sa fii autentificat ca utilizator.\n");
		return;
	}

	if (strlen(jwt_token) == 0) {
		printf("ERROR: Nu ai token de acces.\n");
		return;
	}

	char id_str[10];
	char title[AVERAGE_SIZE], year_str[10], description[AVERAGE_SIZE], rating_str[10];

	printf("id=");
	fgets(id_str, sizeof(id_str), stdin);
	id_str[strcspn(id_str, "\n")] = '\0';

	printf("title=");
	fgets(title, sizeof(title), stdin);
	title[strcspn(title, "\n")] = '\0';

	printf("year=");
	fgets(year_str, sizeof(year_str), stdin);
	year_str[strcspn(year_str, "\n")] = '\0';

	printf("description=");
	fgets(description, sizeof(description), stdin);
	description[strcspn(description, "\n")] = '\0';

	printf("rating=");
	fgets(rating_str, sizeof(rating_str), stdin);
	rating_str[strcspn(rating_str, "\n")] = '\0';

	int year = atoi(year_str);
	double rating = atof(rating_str);

	char full_url[100];
	snprintf(full_url, sizeof(full_url), "/api/v1/tema/library/movies/%s", id_str);

	JSON_Value *root_value = json_value_init_object();
	JSON_Object *root_obj = json_value_get_object(root_value);

	json_object_set_string(root_obj, "title", title);
	json_object_set_number(root_obj, "year", year);
	json_object_set_string(root_obj, "description", description);
	json_object_set_number(root_obj, "rating", rating);

	char *serialized = json_serialize_to_string_pretty(root_value);

	char *body_data[1];
	body_data[0] = serialized;

	char *message = compute_put_request(SERVER_IP, full_url, "application/json",
										body_data, 1, NULL, 0, jwt_token);

	send_to_server(sockfd, message);
	char *response = receive_from_server(sockfd);

	int status = get_status_code(response);
	if (status >= 200 && status < 300) {
		printf("SUCCESS: Film actualizat\n");
	} else {
		printf("ERROR (%d): Nu s-a putut actualiza filmul.\n", status);
	}

	json_free_serialized_string(serialized);
	json_value_free(root_value);
	free(message);
	free(response);
}

void handle_delete_movie(int sockfd, int user_connected, char *jwt_token) {
	if (!user_connected) {
		printf("ERROR: Trebuie sa fii autentificat ca utilizator.\n");
		return;
	}

	if (strlen(jwt_token) == 0) {
		printf("ERROR: Nu ai token de acces.\n");
		return;
	}

	char id_str[10];
	printf("id=");
	fgets(id_str, sizeof(id_str), stdin);
	id_str[strcspn(id_str, "\n")] = '\0';

	char full_url[100];
	snprintf(full_url, sizeof(full_url), "/api/v1/tema/library/movies/%s", id_str);

	char *message = compute_delete_request(SERVER_IP, full_url, NULL, 0, jwt_token);
	send_to_server(sockfd, message);
	char *response = receive_from_server(sockfd);

	int status = get_status_code(response);
	if (status >= 200 && status < 300) {
		printf("SUCCESS: Film sters cu succes\n");
	} else {
		printf("ERROR (%d): Nu s-a putut sterge filmul.\n", status);
	}

	free(message);
	free(response);
}

void handle_add_collection(int sockfd, int user_connected, char *jwt_token) {
	if (!user_connected) {
		printf("ERROR: Trebuie sa fii autentificat ca utilizator.\n");
		return;
	}
	if (strlen(jwt_token) == 0) {
		printf("ERROR: Nu ai token de acces.\n");
		return;
	}

	char title[LINELEN], temp[LINELEN];
	int num_movies;

	printf("title=");
	fgets(title, sizeof(title), stdin);
	title[strcspn(title, "\n")] = '\0';

	JSON_Value *root_value = json_value_init_object();
	JSON_Object *root_obj = json_value_get_object(root_value);
	json_object_set_string(root_obj, "title", title);

	char *serialized = json_serialize_to_string(root_value);

	char *body_data[1];
	body_data[0] = serialized;

	char *message = compute_post_request(SERVER_IP, "/api/v1/tema/library/collections",
										 "application/json", body_data, 1, NULL, 0, jwt_token);

	send_to_server(sockfd, message);
	char *response = receive_from_server(sockfd);

	int status = get_status_code(response);
	if (status < 200 || status >= 300) {
		printf("ERROR (%d): Nu s-a putut crea colectia.\n", status);
		free(message);
		free(response);
		json_free_serialized_string(serialized);
		json_value_free(root_value);
		return;
	}

	char *body = strstr(response, "{");
	int collection_id = -1;
	if (body) {
		JSON_Value *val = json_parse_string(body);
		if (val) {
			JSON_Object *obj = json_value_get_object(val);
			if (obj) {
				collection_id = (int)json_object_get_number(obj, "id");
			}
			json_value_free(val);
		}
	}

	if (collection_id == -1) {
		printf("ERROR: Nu s-a putut obtine ID-ul colectiei.\n");
		free(message);
		free(response);
		json_free_serialized_string(serialized);
		json_value_free(root_value);
		return;
	}

	printf("num_movies=");
	fgets(temp, sizeof(temp), stdin);
	num_movies = atoi(temp);

	for (int i = 0; i < num_movies; i++) {
		printf("movie_id[%d]=", i);
		fgets(temp, sizeof(temp), stdin);
		int movie_id = atoi(temp);

		JSON_Value *movie_val = json_value_init_object();
		JSON_Object *movie_obj = json_value_get_object(movie_val);
		json_object_set_number(movie_obj, "id", movie_id);
		char *movie_serialized = json_serialize_to_string(movie_val);

		char route[128];
		snprintf(route, sizeof(route), "/api/v1/tema/library/collections/%d/movies", collection_id);

		char *body_data2[1];
		body_data2[0] = movie_serialized;

		char *message2 = compute_post_request(SERVER_IP, route, "application/json",
											  body_data2, 1, NULL, 0, jwt_token);

		send_to_server(sockfd, message2);
		char *response2 = receive_from_server(sockfd);

		int status2 = get_status_code(response2);
		if (status2 >= 200 && status2 < 300) {
			printf("SUCCESS: Film adaugat in colectie\n");
		} else {
			printf("ERROR (%d): Nu s-a putut adauga filmul in colectie.\n", status2);
		}

		free(message2);
		free(response2);
		json_free_serialized_string(movie_serialized);
		json_value_free(movie_val);
	}

	free(message);
	free(response);
	json_free_serialized_string(serialized);
	json_value_free(root_value);
}
void handle_get_collections(int sockfd, int user_connected, char *jwt_token) {
	if (!user_connected) {
		printf("ERROR: Trebuie sa fii autentificat ca utilizator.\n");
		return;
	}

	if (strlen(jwt_token) == 0) {
		printf("ERROR: Nu ai token de acces.\n");
		return;
	}

	char *message = compute_get_request(SERVER_IP, "/api/v1/tema/library/collections",
										NULL, NULL, NULL, 0, jwt_token);
	send_to_server(sockfd, message);
	char *response = receive_from_server(sockfd);

	int status = get_status_code(response);
	if (status >= 200 && status < 300) {
		char *body = strstr(response, "[");
		if (body != NULL) {
			JSON_Value *val = json_parse_string(body);
			JSON_Array *collections = json_value_get_array(val);
			size_t count = json_array_get_count(collections);

			printf("SUCCESS: Lista colectiilor\n");
			for (size_t i = 0; i < count; i++) {
				JSON_Object *coll = json_array_get_object(collections, i);
				const char *title = json_object_get_string(coll, "title");
				int id = (int) json_object_get_number(coll, "id");

				if (title) {
					printf("#%d: %s\n", id, title);
				}
			}

			json_value_free(val);
		} else {
			printf("ERROR: Nu s-a gasit array-ul JSON.\n");
		}
	} else {
		printf("ERROR (%d): Nu s-a putut obtine lista de colectii.\n", status);
	}

	free(message);
	free(response);
}
void handle_get_collection(int sockfd, int user_connected, char *jwt_token) {
	if (!user_connected) {
		printf("Trebuie sa fii autentificat ca utilizator.\n");
		return;
	}

	if (strlen(jwt_token) == 0) {
		printf("ERROR: Nu ai token de acces.\n");
		return;
	}

	char id_str[20];
	printf("id=");
	fgets(id_str, sizeof(id_str), stdin);
	id_str[strcspn(id_str, "\n")] = '\0';

	char route[100];
	snprintf(route, sizeof(route), "/api/v1/tema/library/collections/%s", id_str);

	char *message = compute_get_request(SERVER_IP, route, NULL, NULL, NULL, 0, jwt_token);
	send_to_server(sockfd, message);
	char *response = receive_from_server(sockfd);

	int status = get_status_code(response);
	if (status >= 200 && status < 300) {
		printf("SUCCESS: Detalii colectie\n");

		char *body = strstr(response, "{");
		if (body) {
			JSON_Value *val = json_parse_string(body);
			if (val) {
				JSON_Object *obj = json_value_get_object(val);

				const char *title = json_object_get_string(obj, "title");
				const char *owner = json_object_get_string(obj, "owner");

				printf("title: %s\n", title ? title : "(necunoscut)");
				printf("owner: %s\n", owner ? owner : "(necunoscut)");

				JSON_Array *movies = json_object_get_array(obj, "movies");
				if (movies) {
					size_t count = json_array_get_count(movies);
					for (size_t i = 0; i < count; ++i) {
						JSON_Object *movie_obj = json_array_get_object(movies, i);
						if (movie_obj) {
							int movie_id = (int) json_object_get_number(movie_obj, "id");
							const char *movie_title = json_object_get_string(movie_obj, "title");
							printf("#%d: %s\n", movie_id, movie_title);
						}
					}
				}

				json_value_free(val);
			}
		}
	} else {
		printf("ERROR (%d): Nu s-au putut obtine detaliile colectiei.\n", status);
	}

	free(message);
	free(response);
}

void handle_delete_collection(int sockfd, int user_connected, char *jwt_token) {
	if (!user_connected) {
		printf("ERROR: Trebuie sa fii autentificat ca utilizator.\n");
		return;
	}

	if (strlen(jwt_token) == 0) {
		printf("ERROR: Nu ai token de acces.\n");
		return;
	}

	char id_str[20];
	printf("id=");
	fgets(id_str, sizeof(id_str), stdin);
	id_str[strcspn(id_str, "\n")] = '\0';

	char route[100];
	snprintf(route, sizeof(route), "/api/v1/tema/library/collections/%s", id_str);

	char *message = compute_delete_request(SERVER_IP, route, NULL, 0, jwt_token);
	send_to_server(sockfd, message);
	char *response = receive_from_server(sockfd);

	int status = get_status_code(response);

	if (status >= 200 && status < 300) {
		printf("SUCCESS: Colectie stearsa.\n");
	} else {
		printf("ERROR (%d): Nu s-a putut sterge colectia.\n", status);
	}

	free(message);
	free(response);
}

void handle_add_movie_to_collection(int sockfd, int user_connected, char *jwt_token) {
	if (!user_connected) {
		printf("ERROR: Trebuie sa fii autentificat ca utilizator.\n");
		return;
	}
	if (strlen(jwt_token) == 0) {
		printf("ERROR: Nu ai token de acces.\n");
		return;
	}

	char collection_id_str[20], movie_id_str[20];
	printf("collection_id=");
	fgets(collection_id_str, sizeof(collection_id_str), stdin);
	collection_id_str[strcspn(collection_id_str, "\n")] = '\0';

	printf("movie_id=");
	fgets(movie_id_str, sizeof(movie_id_str), stdin);
	movie_id_str[strcspn(movie_id_str, "\n")] = '\0';

	int collection_id = atoi(collection_id_str);
	int movie_id = atoi(movie_id_str);

	if (collection_id <= 0 || movie_id <= 0) {
		printf("ERROR: ID invalid.\n");
		return;
	}

	JSON_Value *root_value = json_value_init_object();
	JSON_Object *root_obj = json_value_get_object(root_value);
	json_object_set_number(root_obj, "id", movie_id);

	char *serialized = json_serialize_to_string(root_value);

	char route[128];
	snprintf(route, sizeof(route), "/api/v1/tema/library/collections/%d/movies", collection_id);

	char *body_data[1];
	body_data[0] = serialized;

	char *message = compute_post_request(SERVER_IP, route, "application/json",
										 body_data, 1, NULL, 0, jwt_token);

	send_to_server(sockfd, message);
	char *response = receive_from_server(sockfd);

	int status = get_status_code(response);
	if (status >= 200 && status < 300) {
		printf("SUCCESS: Film adaugat in colectie\n");
	} else {
		printf("ERROR (%d): Nu s-a putut adauga filmul in colectie.\n", status);
	}

	free(message);
	free(response);
	json_free_serialized_string(serialized);
	json_value_free(root_value);
}

void handle_delete_movie_from_collection(int sockfd, int user_connected, char *jwt_token) {
	if (!user_connected) {
		printf("ERROR: Trebuie sa fii autentificat ca utilizator.\n");
		return;
	}
	if (strlen(jwt_token) == 0) {
		printf("ERROR: Nu ai token de acces.\n");
		return;
	}

	char collection_id_str[20], movie_id_str[20];
	printf("collection_id=");
	fgets(collection_id_str, sizeof(collection_id_str), stdin);
	collection_id_str[strcspn(collection_id_str, "\n")] = '\0';

	printf("movie_id=");
	fgets(movie_id_str, sizeof(movie_id_str), stdin);
	movie_id_str[strcspn(movie_id_str, "\n")] = '\0';

	int collection_id = atoi(collection_id_str);
	int movie_id = atoi(movie_id_str);

	if (collection_id <= 0 || movie_id <= 0) {
		printf("ERROR: ID invalid.\n");
		return;
	}

	char route[128];
	snprintf(route, sizeof(route), "/api/v1/tema/library/collections/%d/movies/%d", collection_id, movie_id);

	char *message = compute_delete_request(SERVER_IP, route, NULL, 0, jwt_token);

	send_to_server(sockfd, message);
	char *response = receive_from_server(sockfd);

	int status = get_status_code(response);
	if (status >= 200 && status < 300) {
		printf("SUCCESS: Film sters din colectie\n");
	} else {
		printf("ERROR (%d): Nu s-a putut sterge filmul din colectie.\n", status);
	}

	free(message);
	free(response);
}