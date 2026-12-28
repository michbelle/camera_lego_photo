/**
 * @file stream_server.c
 * @brief MJPEG live-stream server on its own task and TCP socket.
 */
#include "web/stream_server.h"

#include <stdio.h>
#include <string.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"

#include "app_config.h"

static const char *TAG = "stream";

/** @brief Runtime state of the stream server. */
static struct {
    volatile bool running;
    int listen_fd;
    int client_fd;
    TaskHandle_t task;
    web_server_cbs_t cbs;
} s_srv = { .listen_fd = -1, .client_fd = -1 };

/**
 * @brief Send a whole buffer, handling partial sends.
 * @param fd  Socket.
 * @param buf Bytes to send.
 * @param len Number of bytes.
 * @return true on success.
 */
static bool stream_send_all(int fd, const void *buf, size_t len)
{
    const uint8_t *p = (const uint8_t *)buf;
    while (len > 0) {
        int n = send(fd, p, len, 0);
        if (n <= 0) {
            return false;
        }
        p += n;
        len -= (size_t)n;
    }
    return true;
}

/**
 * @brief Feed one client with MJPEG frames until it disconnects.
 * @param fd Client socket.
 */
static void stream_loop(int fd)
{
    static const char *HEAD =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: multipart/x-mixed-replace;boundary=frame\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Cache-Control: no-store\r\n"
        "\r\n";

    if (!stream_send_all(fd, HEAD, strlen(HEAD))) {
        return;
    }

    char part[96];
    while (s_srv.running) {
        const uint8_t *buf = NULL;
        size_t len = 0;

        if (s_srv.cbs.capture_jpeg == NULL ||
            s_srv.cbs.capture_jpeg(&buf, &len) != ESP_OK || buf == NULL) {
            vTaskDelay(pdMS_TO_TICKS(200));
            continue;
        }

        int n = snprintf(part, sizeof(part),
                         "\r\n--frame\r\nContent-Type: image/jpeg\r\n"
                         "Content-Length: %u\r\n\r\n", (unsigned)len);
        bool ok = stream_send_all(fd, part, (size_t)n) &&
                  stream_send_all(fd, buf, len);

        if (s_srv.cbs.capture_done) {
            s_srv.cbs.capture_done();
        }
        if (!ok) {
            ESP_LOGI(TAG, "client disconnected");
            return;
        }
    }
}

/**
 * @brief Stream server task: accept one client at a time and stream to it.
 * @param arg Unused.
 */
static void stream_task(void *arg)
{
    (void)arg;

    s_srv.listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (s_srv.listen_fd < 0) {
        ESP_LOGE(TAG, "socket() failed");
        s_srv.task = NULL;
        vTaskDelete(NULL);
        return;
    }

    int yes = 1;
    setsockopt(s_srv.listen_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(STREAM_PORT),
        .sin_addr.s_addr = htonl(INADDR_ANY),
    };
    if (bind(s_srv.listen_fd, (struct sockaddr *)&addr, sizeof(addr)) != 0 ||
        listen(s_srv.listen_fd, 2) != 0) {
        ESP_LOGE(TAG, "cannot listen on port %d", STREAM_PORT);
        close(s_srv.listen_fd);
        s_srv.listen_fd = -1;
        s_srv.task = NULL;
        vTaskDelete(NULL);
        return;
    }

    ESP_LOGI(TAG, "MJPEG stream on port %d", STREAM_PORT);

    while (s_srv.running) {
        int fd = accept(s_srv.listen_fd, NULL, NULL);
        if (fd < 0) {
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        /* Read and discard the request head; any GET works. */
        struct timeval tv = { .tv_sec = 2, .tv_usec = 0 };
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
        char req[256];
        recv(fd, req, sizeof(req) - 1, 0);

        s_srv.client_fd = fd;
        ESP_LOGI(TAG, "stream client connected");
        stream_loop(fd);
        s_srv.client_fd = -1;
        close(fd);
    }

    close(s_srv.listen_fd);
    s_srv.listen_fd = -1;
    s_srv.task = NULL;
    vTaskDelete(NULL);
}

esp_err_t stream_server_start(const web_server_cbs_t *cbs)
{
    if (s_srv.task != NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    if (cbs) {
        s_srv.cbs = *cbs;
    }
    s_srv.running = true;

    if (xTaskCreate(stream_task, "mjpeg_stream", 4096, NULL, 5, &s_srv.task)
            != pdPASS) {
        s_srv.running = false;
        s_srv.task = NULL;
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

void stream_server_stop(void)
{
    s_srv.running = false;
    if (s_srv.client_fd >= 0) {
        shutdown(s_srv.client_fd, SHUT_RDWR);
    }
    if (s_srv.listen_fd >= 0) {
        shutdown(s_srv.listen_fd, SHUT_RDWR);
    }
}

bool stream_server_is_running(void)
{
    return s_srv.task != NULL;
}