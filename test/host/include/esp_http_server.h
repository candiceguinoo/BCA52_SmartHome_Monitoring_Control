#ifndef ESP_HTTP_SERVER_H
#define ESP_HTTP_SERVER_H

#include <stddef.h>
#include "esp_err.h"

typedef void *httpd_handle_t;

typedef enum {
    HTTP_GET,
    HTTP_POST
} httpd_method_t;

typedef struct httpd_req {
    size_t content_len;
} httpd_req_t;

typedef esp_err_t (*httpd_uri_func_t)(httpd_req_t *);

typedef struct {
    const char *uri;
    httpd_method_t method;
    httpd_uri_func_t handler;
    void *user_ctx;
} httpd_uri_t;

typedef struct {
    int lru_purge_enable;
    unsigned server_port;
    unsigned max_open_sockets;
    unsigned recv_wait_timeout;
    unsigned send_wait_timeout;
    unsigned stack_size;
    unsigned task_priority;
} httpd_config_t;

#define HTTPD_DEFAULT_CONFIG() ((httpd_config_t){0})
#define HTTPD_SOCK_ERR_TIMEOUT (-2)

int httpd_req_to_sockfd(httpd_req_t *request);
int httpd_req_recv(httpd_req_t *request, char *buffer, size_t length);
esp_err_t httpd_resp_set_status(httpd_req_t *request, const char *status);
esp_err_t httpd_resp_set_type(httpd_req_t *request, const char *type);
esp_err_t httpd_resp_sendstr(httpd_req_t *request, const char *message);
esp_err_t httpd_req_get_hdr_value_str(
    httpd_req_t *request,
    const char *field,
    char *value,
    size_t value_size
);
esp_err_t httpd_start(httpd_handle_t *handle, const httpd_config_t *config);
esp_err_t httpd_register_uri_handler(
    httpd_handle_t handle,
    const httpd_uri_t *uri
);
esp_err_t httpd_stop(httpd_handle_t handle);

#endif

