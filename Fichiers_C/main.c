#include "webview/webview.h"
#include "database.h"
#include "simdom_protocol.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shellapi.h>
#endif
#include <limits.h>

typedef enum {
  ROLE_UNAUTHENTICATED = 0,
  ROLE_ADMIN,
  ROLE_USER,
  ROLE_RESTRICTED_USER,
  ROLE_SURVEILLANCE
} user_role_t;

typedef enum {
  PERMISSION_SERVER,
  PERMISSION_DEVICES
} permission_t;

typedef struct {
  webview_t window;
  database_t *database;
  user_role_t role;
  char username[65];
  int server_connected;
  char server_host[16];
  int server_port;
} app_state_t;

static const char *const device_tables[] = {"climatisations", "luminaires",
                                             "prises", "volets"};

static int make_path(char *path, size_t path_size, const char *directory,
                     const char *filename) {
  int length = snprintf(path, path_size, "%s\\%s", directory, filename);
  return length >= 0 && (size_t)length < path_size;
}

static void report_binding_error(webview_t window, const char *id,
                                 const char *message) {
  char result[1100];
  size_t used = 0;

  fprintf(stderr, "%s\n", message);
  result[used++] = '"';
  while (*message != '\0' && used + 7 < sizeof(result)) {
    unsigned char c = (unsigned char)*message++;
    if (c == '"' || c == '\\') {
      result[used++] = '\\';
      result[used++] = (char)c;
    } else if (c == '\n') {
      result[used++] = '\\';
      result[used++] = 'n';
    } else if (c == '\r') {
      result[used++] = '\\';
      result[used++] = 'r';
    } else if (c == '\t') {
      result[used++] = '\\';
      result[used++] = 't';
    } else if (c < 0x20) {
      int count = snprintf(result + used, sizeof(result) - used, "\\u%04x", c);
      if (count < 0 || (size_t)count >= sizeof(result) - used) {
        return;
      }
      used += (size_t)count;
    } else {
      result[used++] = (char)c;
    }
  }
  result[used++] = '"';
  result[used] = '\0';
  if (webview_return(window, id, 1, result) != WEBVIEW_ERROR_OK) {
    fprintf(stderr, "Impossible de transmettre l'erreur à l'interface.\n");
  }
}

static const char *skip_json_whitespace(const char *text) {
  while (isspace((unsigned char)*text)) {
    text++;
  }
  return text;
}

static int same_username(const char *left, const char *right) {
  while (*left != '\0' && *right != '\0') {
    if (tolower((unsigned char)*left) != tolower((unsigned char)*right)) {
      return 0;
    }
    left++;
    right++;
  }
  return *left == '\0' && *right == '\0';
}

static int parse_json_string(const char **text, char *value,
                             size_t value_size) {
  size_t length = 0;

  *text = skip_json_whitespace(*text);
  if (*(*text)++ != '"') {
    return 0;
  }
  while (**text != '"' && **text != '\0') {
    unsigned char c = (unsigned char)*(*text)++;
    if (c == '\\') {
      c = (unsigned char)*(*text)++;
      switch (c) {
      case '"':
      case '\\':
      case '/':
        break;
      case 'b':
        c = '\b';
        break;
      case 'f':
        c = '\f';
        break;
      case 'n':
        c = '\n';
        break;
      case 'r':
        c = '\r';
        break;
      case 't':
        c = '\t';
        break;
      default:
        return 0;
      }
    }
    if (c < 0x20 || length + 1 >= value_size) {
      return 0;
    }
    value[length++] = (char)c;
  }
  if (*(*text)++ != '"') {
    return 0;
  }
  value[length] = '\0';
  return 1;
}

static int parse_credentials(const char *request, char *login,
                             size_t login_size, char *password,
                             size_t password_size) {
  const char *text = skip_json_whitespace(request);

  if (*text++ != '[' || !parse_json_string(&text, login, login_size)) {
    return 0;
  }
  text = skip_json_whitespace(text);
  if (*text++ != ',' || !parse_json_string(&text, password, password_size)) {
    return 0;
  }
  text = skip_json_whitespace(text);
  return *text++ == ']' && *skip_json_whitespace(text) == '\0';
}

static int parse_user_fields(const char *request, char *username,
                             size_t username_size, char *password,
                             size_t password_size, char *role,
                             size_t role_size, char *current_username,
                             size_t current_username_size) {
  const char *text = skip_json_whitespace(request);

  if (*text++ != '[') {
    return 0;
  }
  if (current_username != NULL) {
    if (!parse_json_string(&text, current_username, current_username_size)) {
      return 0;
    }
    text = skip_json_whitespace(text);
    if (*text++ != ',') {
      return 0;
    }
  }
  if (!parse_json_string(&text, username, username_size)) {
    return 0;
  }
  text = skip_json_whitespace(text);
  if (*text++ != ',' || !parse_json_string(&text, password, password_size)) {
    return 0;
  }
  text = skip_json_whitespace(text);
  if (*text++ != ',' || !parse_json_string(&text, role, role_size)) {
    return 0;
  }
  text = skip_json_whitespace(text);
  return *text++ == ']' && *skip_json_whitespace(text) == '\0';
}

static int parse_username_request(const char *request, char *username,
                                 size_t username_size) {
  const char *text = skip_json_whitespace(request);

  if (*text++ != '[' || !parse_json_string(&text, username, username_size)) {
    return 0;
  }
  text = skip_json_whitespace(text);
  return *text++ == ']' && *skip_json_whitespace(text) == '\0';
}

static int parse_initial_admin_request(const char *request, char *username,
                                       size_t username_size, char *password,
                                       size_t password_size) {
  return parse_credentials(request, username, username_size, password,
                           password_size);
}

static int role_has_permission(user_role_t role, permission_t permission) {
  if (role == ROLE_ADMIN) {
    return 1;
  }
  if (permission == PERMISSION_SERVER) {
    return role == ROLE_USER || role == ROLE_RESTRICTED_USER ||
           role == ROLE_SURVEILLANCE;
  }
  return permission == PERMISSION_DEVICES &&
         (role == ROLE_USER || role == ROLE_RESTRICTED_USER);
}

static int require_permission(app_state_t *state, const char *id,
                              permission_t permission) {
  if (state->role == ROLE_UNAUTHENTICATED) {
    report_binding_error(state->window, id,
                         "Connecte-toi avant d'utiliser l'application.");
    return 0;
  }
  if (!role_has_permission(state->role, permission)) {
    report_binding_error(state->window, id,
                         "Ton compte n'est pas autorisé à accéder à cette fonction.");
    return 0;
  }
  return 1;
}

static void authenticate(const char *id, const char *request,
                         void *argument) {
  app_state_t *state = (app_state_t *)argument;
  char login[65];
  char password[129];
  char role_name[32];
  char role_json[36];
  char error[512] = {0};
  int result;

  state->role = ROLE_UNAUTHENTICATED;
  state->username[0] = '\0';
  if (!parse_credentials(request, login, sizeof(login), password,
                         sizeof(password))) {
    report_binding_error(state->window, id, "Identifiants incorrects.");
    return;
  }
  result = database_authenticate(state->database, login, password, role_name,
                                 sizeof(role_name), error, sizeof(error));
  if (result < 0) {
    report_binding_error(state->window, id, error);
    return;
  }
  if (result == 0) {
    report_binding_error(state->window, id, "Identifiants incorrects.");
    return;
  }
  if (strcmp(role_name, "administrator") == 0) {
    state->role = ROLE_ADMIN;
  } else if (strcmp(role_name, "user") == 0) {
    state->role = ROLE_USER;
  } else if (strcmp(role_name, "restrictedUser") == 0) {
    state->role = ROLE_RESTRICTED_USER;
  } else if (strcmp(role_name, "surveillance") == 0) {
    state->role = ROLE_SURVEILLANCE;
  } else {
    report_binding_error(state->window, id, "Rôle utilisateur inconnu.");
    return;
  }
  snprintf(state->username, sizeof(state->username), "%s", login);
  snprintf(role_json, sizeof(role_json), "\"%s\"", role_name);
  if (webview_return(state->window, id, 0, role_json) != WEBVIEW_ERROR_OK) {
    fprintf(stderr, "Impossible de confirmer l'authentification.\n");
  }
}

static void has_users(const char *id, const char *request, void *argument) {
  app_state_t *state = (app_state_t *)argument;
  char error[512] = {0};
  int has_accounts;
  (void)request;

  if (!database_has_users(state->database, &has_accounts, error,
                          sizeof(error))) {
    report_binding_error(state->window, id, error);
    return;
  }
  if (webview_return(state->window, id, 0,
                     has_accounts ? "true" : "false") != WEBVIEW_ERROR_OK) {
    fprintf(stderr, "Impossible de transmettre l'état des comptes.\n");
  }
}

static void initialize_admin(const char *id, const char *request,
                             void *argument) {
  app_state_t *state = (app_state_t *)argument;
  char username[65];
  char password[129];
  char error[512] = {0};

  if (state->role != ROLE_UNAUTHENTICATED ||
      !parse_initial_admin_request(request, username, sizeof(username),
                                   password, sizeof(password))) {
    report_binding_error(state->window, id,
                         "Les informations du compte administrateur sont invalides.");
    return;
  }
  if (!database_create_initial_admin(state->database, username, password,
                                     error, sizeof(error))) {
    report_binding_error(state->window, id, error);
    return;
  }
  state->role = ROLE_ADMIN;
  snprintf(state->username, sizeof(state->username), "%s", username);
  if (webview_return(state->window, id, 0, "\"administrator\"") !=
      WEBVIEW_ERROR_OK) {
    fprintf(stderr, "Impossible de confirmer la création de l'administrateur.\n");
  }
}

static void logout_user(const char *id, const char *request, void *argument) {
  app_state_t *state = (app_state_t *)argument;
  (void)request;

  state->role = ROLE_UNAUTHENTICATED;
  state->username[0] = '\0';
  if (webview_return(state->window, id, 0, "true") != WEBVIEW_ERROR_OK) {
    fprintf(stderr, "Impossible de confirmer la déconnexion.\n");
  }
}

static int require_administrator(app_state_t *state, const char *id) {
  if (state->role != ROLE_ADMIN) {
    report_binding_error(state->window, id,
                         "Seul un administrateur peut gérer les utilisateurs.");
    return 0;
  }
  return 1;
}

static void list_users(const char *id, const char *request, void *argument) {
  app_state_t *state = (app_state_t *)argument;
  char error[512] = {0};
  char *users;
  (void)request;

  if (!require_administrator(state, id)) {
    return;
  }
  users = database_list_users(state->database, error, sizeof(error));
  if (users == NULL) {
    report_binding_error(state->window, id, error);
    return;
  }
  if (webview_return(state->window, id, 0, users) != WEBVIEW_ERROR_OK) {
    fprintf(stderr, "Impossible de transmettre la liste des utilisateurs.\n");
  }
  free(users);
}

static void add_user(const char *id, const char *request, void *argument) {
  app_state_t *state = (app_state_t *)argument;
  char username[65];
  char password[129];
  char role[32];
  char error[512] = {0};

  if (!require_administrator(state, id)) {
    return;
  }
  if (!parse_user_fields(request, username, sizeof(username), password,
                         sizeof(password), role, sizeof(role), NULL, 0)) {
    report_binding_error(state->window, id, "Informations utilisateur invalides.");
    return;
  }
  if (!database_add_user(state->database, username, password, role, error,
                         sizeof(error))) {
    report_binding_error(state->window, id, error);
    return;
  }
  if (webview_return(state->window, id, 0, "true") != WEBVIEW_ERROR_OK) {
    fprintf(stderr, "Impossible de confirmer l'ajout de l'utilisateur.\n");
  }
}

static void update_user(const char *id, const char *request, void *argument) {
  app_state_t *state = (app_state_t *)argument;
  char current_username[65];
  char username[65];
  char password[129];
  char role[32];
  char error[512] = {0};

  if (!require_administrator(state, id)) {
    return;
  }
  if (!parse_user_fields(request, username, sizeof(username), password,
                         sizeof(password), role, sizeof(role),
                         current_username, sizeof(current_username))) {
    report_binding_error(state->window, id, "Informations utilisateur invalides.");
    return;
  }
  if (same_username(current_username, state->username) &&
      strcmp(role, "administrator") != 0) {
    report_binding_error(state->window, id,
                         "Le compte connecté doit conserver le rôle administrator.");
    return;
  }
  if (!database_update_user(state->database, current_username, username,
                            password, role, error, sizeof(error))) {
    report_binding_error(state->window, id, error);
    return;
  }
  if (same_username(current_username, state->username)) {
    snprintf(state->username, sizeof(state->username), "%s", username);
  }
  if (webview_return(state->window, id, 0, "true") != WEBVIEW_ERROR_OK) {
    fprintf(stderr, "Impossible de confirmer la modification de l'utilisateur.\n");
  }
}

static void delete_user(const char *id, const char *request, void *argument) {
  app_state_t *state = (app_state_t *)argument;
  char username[65];
  char error[512] = {0};

  if (!require_administrator(state, id)) {
    return;
  }
  if (!parse_username_request(request, username, sizeof(username))) {
    report_binding_error(state->window, id, "Utilisateur sélectionné invalide.");
    return;
  }
  if (same_username(username, state->username)) {
    report_binding_error(state->window, id,
                         "Le compte actuellement connecté ne peut pas être supprimé.");
    return;
  }
  if (!database_delete_user(state->database, username, error, sizeof(error))) {
    report_binding_error(state->window, id, error);
    return;
  }
  if (webview_return(state->window, id, 0, "true") != WEBVIEW_ERROR_OK) {
    fprintf(stderr, "Impossible de confirmer la suppression de l'utilisateur.\n");
  }
}

static int parse_json_integer(const char **text, int *value) {
  char *end;
  long parsed;

  *text = skip_json_whitespace(*text);
  errno = 0;
  parsed = strtol(*text, &end, 10);
  if (end == *text || errno == ERANGE || parsed < INT_MIN ||
      parsed > INT_MAX) {
    return 0;
  }
  *text = end;
  *value = (int)parsed;
  return 1;
}

static int parse_device_request(const char *request, int *type, int *device_id,
                                int *is_on, int *mode) {
  const char *text = skip_json_whitespace(request);

  if (*text++ != '[' || !parse_json_integer(&text, type)) {
    return 0;
  }
  text = skip_json_whitespace(text);
  if (*text++ != ',' || !parse_json_integer(&text, device_id)) {
    return 0;
  }
  text = skip_json_whitespace(text);
  if (*text++ != ',' || !parse_json_integer(&text, is_on)) {
    return 0;
  }
  text = skip_json_whitespace(text);
  if (*text++ != ',' || !parse_json_integer(&text, mode)) {
    return 0;
  }
  text = skip_json_whitespace(text);
  return *text++ == ']' && *skip_json_whitespace(text) == '\0';
}

static int parse_server_request(const char *request, char *host,
                               size_t host_size, int *port) {
  const char *text = skip_json_whitespace(request);
  size_t host_length = 0;

  if (*text++ != '[') {
    return 0;
  }
  text = skip_json_whitespace(text);
  if (*text++ != '"') {
    return 0;
  }
  while (*text != '"' && *text != '\0') {
    if ((!isdigit((unsigned char)*text) && *text != '.') ||
        host_length + 1 >= host_size) {
      return 0;
    }
    host[host_length++] = *text++;
  }
  if (*text++ != '"' || host_length == 0) {
    return 0;
  }
  host[host_length] = '\0';
  text = skip_json_whitespace(text);
  if (*text++ != ',' || !parse_json_integer(&text, port)) {
    return 0;
  }
  text = skip_json_whitespace(text);
  return *text++ == ']' && *skip_json_whitespace(text) == '\0';
}

static SOCKET open_server_socket(const char *host, int port, char *error,
                                 size_t error_size) {
  struct sockaddr_in address;
  fd_set writable;
  struct timeval connect_timeout;
  SOCKET server_socket;
  DWORD timeout = 3000;
  u_long nonblocking = 1;
  int connect_result;
  int socket_error = 0;
  int socket_error_size = sizeof(socket_error);

  memset(&address, 0, sizeof(address));
  address.sin_family = AF_INET;
  address.sin_port = htons((u_short)port);
  if (InetPtonA(AF_INET, host, &address.sin_addr) != 1) {
    snprintf(error, error_size, "L'adresse IPv4 saisie n'est pas valide.");
    return INVALID_SOCKET;
  }
  server_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (server_socket == INVALID_SOCKET) {
    snprintf(error, error_size, "Création de la connexion TCP impossible (%d).",
             WSAGetLastError());
    return INVALID_SOCKET;
  }
  if (ioctlsocket(server_socket, FIONBIO, &nonblocking) == SOCKET_ERROR) {
    socket_error = WSAGetLastError();
    closesocket(server_socket);
    snprintf(error, error_size,
             "Configuration de la connexion TCP impossible (%d).", socket_error);
    return INVALID_SOCKET;
  }
  connect_result =
      connect(server_socket, (struct sockaddr *)&address, sizeof(address));
  if (connect_result == SOCKET_ERROR) {
    socket_error = WSAGetLastError();
    if (socket_error != WSAEWOULDBLOCK && socket_error != WSAEINPROGRESS) {
      closesocket(server_socket);
      snprintf(error, error_size,
               "Connexion à %s:%d impossible (erreur réseau %d).", host, port,
               socket_error);
      return INVALID_SOCKET;
    }
    FD_ZERO(&writable);
    FD_SET(server_socket, &writable);
    connect_timeout.tv_sec = 3;
    connect_timeout.tv_usec = 0;
    connect_result = select(0, NULL, &writable, NULL, &connect_timeout);
    if (connect_result <= 0) {
      if (connect_result == 0) {
        socket_error = WSAETIMEDOUT;
      } else {
        socket_error = WSAGetLastError();
      }
      closesocket(server_socket);
      snprintf(error, error_size,
               "Connexion à %s:%d impossible (erreur réseau %d).", host, port,
               socket_error);
      return INVALID_SOCKET;
    }
    if (getsockopt(server_socket, SOL_SOCKET, SO_ERROR, (char *)&socket_error,
                   &socket_error_size) == SOCKET_ERROR) {
      socket_error = WSAGetLastError();
    }
    if (socket_error != 0) {
      closesocket(server_socket);
      snprintf(error, error_size,
               "Connexion à %s:%d impossible (erreur réseau %d).", host, port,
               socket_error);
      return INVALID_SOCKET;
    }
  }
  nonblocking = 0;
  if (ioctlsocket(server_socket, FIONBIO, &nonblocking) == SOCKET_ERROR) {
    socket_error = WSAGetLastError();
    closesocket(server_socket);
    snprintf(error, error_size,
             "Configuration de la connexion TCP impossible (%d).",
             socket_error);
    return INVALID_SOCKET;
  }
  if (setsockopt(server_socket, SOL_SOCKET, SO_SNDTIMEO, (const char *)&timeout,
                 sizeof(timeout)) == SOCKET_ERROR) {
    int socket_error = WSAGetLastError();
    closesocket(server_socket);
    snprintf(error, error_size,
             "Configuration de la connexion TCP impossible (%d).",
             socket_error);
    return INVALID_SOCKET;
  }
  return server_socket;
}

static int connect_to_server(app_state_t *state, const char *host, int port,
                             char *error, size_t error_size) {
  SOCKET server_socket = open_server_socket(host, port, error, error_size);

  if (server_socket == INVALID_SOCKET) {
    return 0;
  }
  closesocket(server_socket);
  snprintf(state->server_host, sizeof(state->server_host), "%s", host);
  state->server_port = port;
  state->server_connected = 1;
  return 1;
}

static void connect_server(const char *id, const char *request,
                           void *argument) {
  app_state_t *state = (app_state_t *)argument;
  char host[16];
  char error[512] = {0};
  int port;

  if (!require_permission(state, id, PERMISSION_SERVER)) {
    return;
  }
  if (!parse_server_request(request, host, sizeof(host), &port) ||
      port < 1 || port > 65535) {
    report_binding_error(state->window, id,
                         "Saisis une adresse IPv4 et un port entre 1 et 65535.");
    return;
  }
  state->server_connected = 0;
  if (!connect_to_server(state, host, port, error, sizeof(error))) {
    state->server_connected = 0;
    report_binding_error(state->window, id, error);
    return;
  }
  if (!database_save_server_config(state->database, host, port, error,
                                   sizeof(error))) {
    state->server_connected = 0;
    report_binding_error(state->window, id, error);
    return;
  }
  if (webview_return(state->window, id, 0, "true") != WEBVIEW_ERROR_OK) {
    fprintf(stderr, "Impossible de confirmer la connexion au serveur.\n");
  }
}

static void get_server_config(const char *id, const char *request,
                              void *argument) {
  app_state_t *state = (app_state_t *)argument;
  char error[512] = {0};
  char *config;
  (void)request;

  if (!require_permission(state, id, PERMISSION_SERVER)) {
    return;
  }
  config = database_get_server_config(state->database, error, sizeof(error));
  if (config == NULL) {
    report_binding_error(state->window, id, error);
    return;
  }
  if (webview_return(state->window, id, 0, config) != WEBVIEW_ERROR_OK) {
    fprintf(stderr, "Impossible de transmettre la configuration du serveur.\n");
  }
  free(config);
}

static void get_server_status(const char *id, const char *request,
                              void *argument) {
  app_state_t *state = (app_state_t *)argument;
  (void)request;

  if (!require_permission(state, id, PERMISSION_SERVER)) {
    return;
  }
  if (webview_return(state->window, id, 0,
                     state->server_connected ? "true" : "false") !=
      WEBVIEW_ERROR_OK) {
    fprintf(stderr, "Impossible de transmettre l'état de la connexion.\n");
  }
}

static void list_devices(const char *id, const char *request, void *argument) {
  app_state_t *state = (app_state_t *)argument;
  char error[512] = {0};
  char *devices;
  (void)request;

  if (!require_permission(state, id, PERMISSION_DEVICES)) {
    return;
  }
  devices = database_list_devices(state->database, error, sizeof(error));
  if (devices == NULL) {
    report_binding_error(state->window, id, error);
    return;
  }
  if (webview_return(state->window, id, 0, devices) != WEBVIEW_ERROR_OK) {
    fprintf(stderr, "Impossible de transmettre les équipements à l'interface.\n");
  }
  free(devices);
}

static void set_device_state(const char *id, const char *request,
                             void *argument) {
  app_state_t *state = (app_state_t *)argument;
  char error[512] = {0};
  char database_error[512] = {0};
  char actuator_ip[16];
  char actuator_input[9];
  SOCKET command_socket;
  unsigned char payload[SIMDOM_PAYLOAD_MAX_SIZE];
  size_t payload_size;
  int type;
  int device_id;
  int is_on;
  int mode;
  int sent = 0;

  if (!require_permission(state, id, PERMISSION_DEVICES)) {
    return;
  }
  if (!parse_device_request(request, &type, &device_id, &is_on, &mode) ||
      type < 0 ||
      type >= (int)(sizeof(device_tables) / sizeof(device_tables[0])) ||
      (is_on != 0 && is_on != 1) ||
      (type == 0 && mode != 0 && mode != 1) ||
      (type != 0 && mode != -1)) {
    report_binding_error(state->window, id, "Paramètres d'équipement invalides.");
    return;
  }
  if (!state->server_connected) {
    report_binding_error(state->window, id,
                         "Connecte-toi au serveur SimDom avant de piloter un équipement.");
    return;
  }
  if (!database_get_device_endpoint(state->database, type, device_id,
                                    actuator_ip, sizeof(actuator_ip),
                                    actuator_input, sizeof(actuator_input),
                                    error, sizeof(error))) {
    report_binding_error(state->window, id, error);
    return;
  }
  if (!simdom_build_payload(actuator_ip, actuator_input, type, is_on, mode,
                            payload, &payload_size)) {
    report_binding_error(state->window, id,
                         "Paramètres de trame SimDom invalides.");
    return;
  }
  command_socket = open_server_socket(state->server_host, state->server_port,
                                      error, sizeof(error));
  if (command_socket == INVALID_SOCKET) {
    state->server_connected = 0;
    report_binding_error(state->window, id, error);
    return;
  }
  while (sent < (int)payload_size) {
    int result = send(command_socket, (const char *)payload + sent,
                      (int)payload_size - sent, 0);
    if (result == SOCKET_ERROR || result == 0) {
      int socket_error = WSAGetLastError();
      closesocket(command_socket);
      state->server_connected = 0;
      snprintf(error, sizeof(error),
               "Envoi de la commande à SimDom impossible (%d).", socket_error);
      report_binding_error(state->window, id, error);
      return;
    }
    sent += result;
  }
  closesocket(command_socket);
  if (!database_set_device_state(state->database, type, device_id, is_on,
                                 mode, database_error,
                                 sizeof(database_error))) {
    snprintf(error, sizeof(error),
             "Commande envoyée à SimDom, mais la base locale n'a pas pu être "
             "mise à jour: %.400s",
             database_error);
    report_binding_error(state->window, id, error);
    return;
  }
  if (webview_return(state->window, id, 0, "true") != WEBVIEW_ERROR_OK) {
    fprintf(stderr, "Commande envoyée, mais impossible de confirmer l'opération.\n");
  }
}

#ifdef _WIN32
static void open_user_manual(const char *id, const char *request,
                             void *argument) {
  app_state_t *state = (app_state_t *)argument;
  char executable_path[MAX_PATH];
  char documents_path[MAX_PATH];
  char manual_path[MAX_PATH];
  char *last_slash;
  DWORD path_length;
  INT_PTR result;

  (void)request;
  if (state->role == ROLE_UNAUTHENTICATED) {
    report_binding_error(state->window, id,
                         "Connecte-toi avant d'utiliser l'application.");
    return;
  }

  path_length =
      GetModuleFileNameA(NULL, executable_path, (DWORD)sizeof(executable_path));
  if (path_length == 0 || path_length >= sizeof(executable_path)) {
    report_binding_error(state->window, id,
                         "Impossible de déterminer le dossier de l'application.");
    return;
  }
  last_slash = strrchr(executable_path, '\\');
  if (last_slash == NULL) {
    report_binding_error(state->window, id, "Chemin de l'application invalide.");
    return;
  }
  *last_slash = '\0';
  if (!make_path(documents_path, sizeof(documents_path), executable_path,
                 "Documents") ||
      !make_path(manual_path, sizeof(manual_path), documents_path,
                 "Manuel_utilisateur.pdf")) {
    report_binding_error(state->window, id,
                         "Le chemin du manuel utilisateur est trop long.");
    return;
  }
  if (GetFileAttributesA(manual_path) == INVALID_FILE_ATTRIBUTES) {
    report_binding_error(state->window, id,
                         "Le fichier Documents\\Manuel_utilisateur.pdf est introuvable.");
    return;
  }

  result = (INT_PTR)ShellExecuteA(NULL, "open", manual_path, NULL, NULL,
                                  SW_SHOWNORMAL);
  if (result <= 32) {
    report_binding_error(state->window, id,
                         "Impossible d'ouvrir le manuel utilisateur avec l'application PDF par défaut.");
    return;
  }
  if (webview_return(state->window, id, 0, "true") != WEBVIEW_ERROR_OK) {
    fprintf(stderr, "Le manuel est ouvert, mais impossible de confirmer l'opération.\n");
  }
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrevInst, LPSTR lpCmdLine,
                   int nCmdShow) {
  (void)hInst;
  (void)hPrevInst;
  (void)lpCmdLine;
  (void)nCmdShow;
#else
int main(void) {
#endif
  app_state_t state = {0};
  char exePath[MAX_PATH];
  char databasePath[MAX_PATH];
  char seedPath[MAX_PATH];
  char fileUrl[MAX_PATH + 16];
  char error[512] = {0};
  DWORD exePathLength;
  char *lastSlash;
  WSADATA winsock_data;

  exePathLength = GetModuleFileNameA(NULL, exePath, MAX_PATH);
  if (exePathLength == 0 || exePathLength >= MAX_PATH) {
    MessageBoxA(NULL, "Impossible de déterminer le dossier de l'application.",
                "Erreur", MB_ICONERROR | MB_OK);
    return 1;
  }
  lastSlash = strrchr(exePath, '\\');
  if (lastSlash == NULL) {
    MessageBoxA(NULL, "Chemin de l'application invalide.", "Erreur",
                MB_ICONERROR | MB_OK);
    return 1;
  }
  *lastSlash = '\0';
  if (!make_path(databasePath, sizeof(databasePath), exePath, "Database.db") ||
      !make_path(seedPath, sizeof(seedPath), exePath, "Database.sql")) {
    MessageBoxA(NULL, "Chemin de la base de données trop long.", "Erreur",
                MB_ICONERROR | MB_OK);
    return 1;
  }
  if (!database_open(&state.database, databasePath, seedPath, error,
                     sizeof(error))) {
    MessageBoxA(NULL, error, "Erreur de base de données",
                MB_ICONERROR | MB_OK);
    return 1;
  }

  if (WSAStartup(MAKEWORD(2, 2), &winsock_data) != 0) {
    database_close(state.database);
    MessageBoxA(NULL, "Initialisation du réseau TCP impossible.", "Erreur",
                MB_ICONERROR | MB_OK);
    return 1;
  }

  webview_t w = webview_create(0, NULL);
  if (w == NULL) {
    WSACleanup();
    database_close(state.database);
    MessageBoxA(NULL, "Impossible de créer la fenêtre de l'application.",
                "Erreur", MB_ICONERROR | MB_OK);
    return 1;
  }
  state.window = w;
  webview_set_title(w, "Logiciel domotique");
  webview_set_size(w, 1500, 650, WEBVIEW_HINT_NONE);

  if (webview_bind(w, "authenticate", authenticate, &state) !=
          WEBVIEW_ERROR_OK ||
  webview_bind(w, "hasUsers", has_users, &state) != WEBVIEW_ERROR_OK ||
  webview_bind(w, "initializeAdmin", initialize_admin, &state) !=
      WEBVIEW_ERROR_OK ||
  webview_bind(w, "logout", logout_user, &state) != WEBVIEW_ERROR_OK ||
  webview_bind(w, "listUsers", list_users, &state) != WEBVIEW_ERROR_OK ||
  webview_bind(w, "addUser", add_user, &state) != WEBVIEW_ERROR_OK ||
  webview_bind(w, "updateUser", update_user, &state) != WEBVIEW_ERROR_OK ||
  webview_bind(w, "deleteUser", delete_user, &state) != WEBVIEW_ERROR_OK ||
      webview_bind(w, "listDevices", list_devices, &state) != WEBVIEW_ERROR_OK ||
      webview_bind(w, "setDeviceState", set_device_state, &state) !=
          WEBVIEW_ERROR_OK ||
      webview_bind(w, "connectServer", connect_server, &state) !=
          WEBVIEW_ERROR_OK ||
      webview_bind(w, "getServerConfig", get_server_config, &state) !=
          WEBVIEW_ERROR_OK ||
      webview_bind(w, "getServerStatus", get_server_status, &state) !=
          WEBVIEW_ERROR_OK ||
      webview_bind(w, "openUserManual", open_user_manual, &state) !=
          WEBVIEW_ERROR_OK) {
    database_close(state.database);
    webview_destroy(w);
    WSACleanup();
    MessageBoxA(NULL, "Impossible de connecter l'interface à la base de données.",
                "Erreur", MB_ICONERROR | MB_OK);
    return 1;
  }
  {
    int url_length =
        snprintf(fileUrl, sizeof(fileUrl), "file:///%s/index.html", exePath);
    if (url_length < 0 || (size_t)url_length >= sizeof(fileUrl)) {
      database_close(state.database);
      webview_destroy(w);
      WSACleanup();
      MessageBoxA(NULL, "Impossible de construire l'adresse de l'interface.",
                  "Erreur", MB_ICONERROR | MB_OK);
      return 1;
    }
  }

  webview_navigate(w, fileUrl);
  webview_run(w);
  webview_destroy(w);
  database_close(state.database);
  WSACleanup();
  return 0;
}