#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include "helpers.h"
#include "requests.h"

char *compute_get_request(char *host, char *url, char *query_params,
						  char **headers, char **cookies, int cookies_count,
						  char *jwt_token) {
  int i;
  char *message = calloc(BUFLEN, sizeof(char));
  char *line = calloc(LINELEN, sizeof(char));

  // Step 1: method, URL, query params
  if (query_params != NULL) {
	sprintf(line, "GET %s?%s HTTP/1.1", url, query_params);
  } else {
	sprintf(line, "GET %s HTTP/1.1", url);
  }
  compute_message(message, line);

  // Step 2: Host
  sprintf(line, "Host: %s", host);
  compute_message(message, line);

  // Step 3: User-Agent and Connection
  sprintf(line, "User-Agent: Mozilla/5.0");
  compute_message(message, line);

  sprintf(line, "Connection: keep-alive");
  compute_message(message, line);

  // Step 4: Headers (ex: Authorization)
  if (headers != NULL) {
	for (i = 0; headers[i] != NULL; i++) {
	  compute_message(message, headers[i]);
	}
  }

  if (jwt_token != NULL) {
	sprintf(line, "Authorization: Bearer %s", jwt_token);
	compute_message(message, line);
  }

  // Step 5: Cookies
  if (cookies != NULL) {
	sprintf(line, "Cookie: ");
	for (i = 0; i < cookies_count - 1; i++) {
	  sprintf(line + strlen(line), "%s; ", cookies[i]);
	}
	sprintf(line + strlen(line), "%s", cookies[cookies_count - 1]);
	compute_message(message, line);
  }

  // Step 6: End of headers
  compute_message(message, "");

  free(line);
  return message;
}

char *compute_post_request(char *host, char *url, char *content_type,
						   char **body_data, int body_data_fields_count,
						   char **cookies, int cookies_count, char *jwt_token) {
  char *message = calloc(BUFLEN, sizeof(char));
  char line[LINELEN];

  // 1. Start line: POST URL HTTP/1.1
  snprintf(line, LINELEN, "POST %s HTTP/1.1", url);
  compute_message(message, line);

  // 2. Host header
  snprintf(line, LINELEN, "Host: %s", host);
  compute_message(message, line);

  // 3. Connection header
  snprintf(line, LINELEN, "Connection: keep-alive");
  compute_message(message, line);

  // 4. Content-Type header
  snprintf(line, LINELEN, "Content-Type: %s", content_type);
  compute_message(message, line);

  // 5. Content-Length header: doar pentru primul string din body_data
  int content_length = 0;
  if (body_data != NULL && body_data_fields_count > 0) {
	content_length = strlen(body_data[0]);
  }
  snprintf(line, LINELEN, "Content-Length: %d", content_length);
  compute_message(message, line);

  // 6. Optional: Cookie header
  if (cookies != NULL && cookies_count > 0) {
	snprintf(line, LINELEN, "Cookie: ");
	for (int i = 0; i < cookies_count; i++) {
	  strcat(line, cookies[i]);
	  if (i < cookies_count - 1) {
		strcat(line, "; ");
	  }
	}
	compute_message(message, line);
  }

  // 7. Optional: Authorization header (JWT token)
  if (jwt_token != NULL && strlen(jwt_token) > 0) {
	snprintf(line, LINELEN, "Authorization: Bearer %s", jwt_token);
	compute_message(message, line);
  }

  // 8. Empty line to indicate end of headers
  compute_message(message, "");

  // 9. Append the body JSON (only the first element of body_data)
  if (body_data != NULL && body_data_fields_count > 0) {
	strcat(message, body_data[0]);
  }

  return message;
}

char *compute_delete_request(char *host, char *url, char **cookies,
							 int cookies_count, char *jwt_token) {
  char *message = calloc(BUFLEN, sizeof(char));
  char *line = calloc(LINELEN, sizeof(char));

  // Pasul 1: scrie metoda DELETE, URL-ul și protocolul
  sprintf(line, "DELETE %s HTTP/1.1", url);
  compute_message(message, line);

  // Pasul 2: adauga header-ul Host
  sprintf(line, "Host: %s", host);
  compute_message(message, line);

  // Pasul 3 (opțional): adauga cookies dacă exista
  if (cookies != NULL && cookies_count > 0) {
	strcat(message, "Cookie: ");
	for (int i = 0; i < cookies_count; i++) {
	  strcat(message, cookies[i]);
	  if (i < cookies_count - 1) {
		strcat(message, "; ");
	  }
	}
	strcat(message, "\r\n");
  }
  if (jwt_token != NULL) {
	sprintf(line, "Authorization: Bearer %s", jwt_token);
	compute_message(message, line);
  }

  // Pasul 4: linie goala pentru a incheia header-ul
  compute_message(message, "");

  free(line);

  return message;
}

char *compute_put_request(char *host, char *url, char *content_type,
						  char **body_data, int body_data_fields_count,
						  char **cookies, int cookies_count, char *jwt_token) {
  char *message = calloc(BUFLEN, sizeof(char));
  if (!message) {
	perror("calloc");
	return NULL;
  }
  char line[LINELEN];

  // Pasul 1: scrie metoda PUT, URL-ul si protocolul
  snprintf(line, LINELEN, "PUT %s HTTP/1.1", url);
  compute_message(message, line);

  // Pasul 2: adauga header-ul Host
  snprintf(line, LINELEN, "Host: %s", host);
  compute_message(message, line);

  // Pasul 3: adauga header-ul Connection
  snprintf(line, LINELEN, "Connection: keep-alive");
  compute_message(message, line);

  // Pasul 4: adauga header-ul Content-Type
  snprintf(line, LINELEN, "Content-Type: %s", content_type);
  compute_message(message, line);

  // Pasul 5: adauga header-ul Content-Length
  int content_length = 0;
  if (body_data != NULL && body_data_fields_count > 0 && body_data[0] != NULL) {
	content_length = strlen(body_data[0]);
  }
  snprintf(line, LINELEN, "Content-Length: %d", content_length);
  compute_message(message, line);

  // Pasul 6 (optional): adauga cookies daca exista
  if (cookies != NULL && cookies_count > 0) {
	char cookie_line[LINELEN] = "Cookie: ";
	for (int i = 0; i < cookies_count; i++) {
	  strncat(cookie_line, cookies[i], LINELEN - strlen(cookie_line) - 1);
	  if (i < cookies_count - 1) {
		strncat(cookie_line, "; ", LINELEN - strlen(cookie_line) - 1);
	  }
	}
	compute_message(message, cookie_line);
  }

  // Pasul 7 (optional): adauga header-ul Authorization (JWT token)
  if (jwt_token != NULL && strlen(jwt_token) > 0) {
	snprintf(line, LINELEN, "Authorization: Bearer %s", jwt_token);
	compute_message(message, line);
  }

  // Pasul 8: linie goala pentru a incheia header-ele
  compute_message(message, "");

  // Pasul 9: adauga body-ul JSON (primul element din body_data)
  if (body_data != NULL && body_data_fields_count > 0 && body_data[0] != NULL) {
	strncat(message, body_data[0], BUFLEN - strlen(message) - 1);
  }

  return message;
}