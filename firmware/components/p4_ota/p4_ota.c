// Over-the-air updates for the Waveshare ESP32-P4-WIFI6 apps. See include/p4_ota.h.
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "freertos/timers.h"
#include "esp_log.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "esp_http_server.h"
#include "esp_ota_ops.h"
#include "esp_app_desc.h"
#include "esp_system.h"
#include "mdns.h"
#include "p4_ota.h"
#include "secrets.h"

static const char *TAG = "p4_ota";
static EventGroupHandle_t s_events;
#define GOT_IP BIT0
static char s_host[32];

typedef struct { const char *ssid, *pass; } net_t;
static const net_t NETS[] = P4_WIFI_NETWORKS;
#define N_NETS ((int)(sizeof NETS / sizeof NETS[0]))
static int s_net = -1, s_fails;
static TimerHandle_t s_retry;

// The next network in the list with a password, from the start of the list when first is true
static void use_next(bool first)
{
    for (int k = 0; k < N_NETS; k++) {
        int i = first ? k : (s_net + 1 + k) % N_NETS;
        if (!NETS[i].pass[0]) continue;
        s_net = i; s_fails = 0;
        wifi_config_t wc = {0};
        strlcpy((char *)wc.sta.ssid, NETS[i].ssid, sizeof wc.sta.ssid);
        strlcpy((char *)wc.sta.password, NETS[i].pass, sizeof wc.sta.password);
        esp_wifi_set_config(WIFI_IF_STA, &wc);
        ESP_LOGI(TAG, "Wi-Fi: trying %s", NETS[i].ssid);
        return;
    }
    ESP_LOGE(TAG, "Wi-Fi: no network in secrets.h has a password");
}

static void retry(TimerHandle_t t) { esp_wifi_connect(); }
static char s_ip[16] = "-";

static void on_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        wifi_event_sta_disconnected_t *d = data;
        xEventGroupClearBits(s_events, GOT_IP);
        // not found: move on at once; anything else: three tries first
        if ((d->reason == WIFI_REASON_NO_AP_FOUND || ++s_fails >= 3) && N_NETS > 1) {
            ESP_LOGW(TAG, "Wi-Fi: %s failed (reason %d)", NETS[s_net].ssid, d->reason);
            use_next(false);
        } else {
            ESP_LOGW(TAG, "Wi-Fi: %s not connected (reason %d), trying again in 5 s", NETS[s_net].ssid, d->reason);
        }
        xTimerStart(s_retry, 0);
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *e = data;
        snprintf(s_ip, sizeof s_ip, IPSTR, IP2STR(&e->ip_info.ip));
        s_fails = 0;
        ESP_LOGI(TAG, "Wi-Fi: on %s as %s.local, %s", NETS[s_net].ssid, s_host, s_ip);
        xEventGroupSetBits(s_events, GOT_IP);
    }
}

static esp_err_t get_root(httpd_req_t *req)
{
    const esp_app_desc_t *a = esp_app_get_description();
    const esp_partition_t *run = esp_ota_get_running_partition();
    esp_ota_img_states_t st = ESP_OTA_IMG_UNDEFINED;
    esp_ota_get_state_partition(run, &st);
    char out[320];
    snprintf(out, sizeof out, "%s %s, built %s %s\nrunning from %s%s\n%s.local %s\n", a->project_name, a->version,
             a->date, a->time, run->label, st == ESP_OTA_IMG_PENDING_VERIFY ? " (not yet confirmed)" : "", s_host, s_ip);
    httpd_resp_set_type(req, "text/plain");
    return httpd_resp_sendstr(req, out);
}

static esp_err_t post_update(httpd_req_t *req)
{
    char key[96] = "";
    if (httpd_req_get_hdr_value_str(req, "X-OTA-Key", key, sizeof key) != ESP_OK || strcmp(key, P4_OTA_KEY) != 0) {
        httpd_resp_set_status(req, "403 Forbidden");
        return httpd_resp_sendstr(req, "wrong or missing X-OTA-Key\n");
    }
    const esp_partition_t *dst = esp_ota_get_next_update_partition(NULL);
    if (!dst) { httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "no OTA partition: flash once by USB with an OTA table\n"); return ESP_FAIL; }
    if (req->content_len > dst->size) { httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "image larger than the partition\n"); return ESP_FAIL; }
    ESP_LOGI(TAG, "update: %d bytes into %s", req->content_len, dst->label);
    esp_ota_handle_t h;
    esp_err_t err = esp_ota_begin(dst, OTA_WITH_SEQUENTIAL_WRITES, &h);
    if (err != ESP_OK) { httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, esp_err_to_name(err)); return ESP_FAIL; }
    static char buf[8192];
    int left = req->content_len;
    while (left > 0) {
        int n = httpd_req_recv(req, buf, left < (int)sizeof buf ? left : (int)sizeof buf);
        if (n == HTTPD_SOCK_ERR_TIMEOUT) continue;
        if (n <= 0) { esp_ota_abort(h); ESP_LOGE(TAG, "update: the upload broke off"); return ESP_FAIL; }
        if ((err = esp_ota_write(h, buf, n)) != ESP_OK) { esp_ota_abort(h); httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, esp_err_to_name(err)); return ESP_FAIL; }
        left -= n;
    }
    if ((err = esp_ota_end(h)) != ESP_OK) {  // checks the image's header, chip and SHA-256
        ESP_LOGE(TAG, "update: image rejected, %s", esp_err_to_name(err));
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, err == ESP_ERR_OTA_VALIDATE_FAILED ? "image failed its checks\n" : esp_err_to_name(err));
        return ESP_FAIL;
    }
    esp_ota_set_boot_partition(dst);
    httpd_resp_sendstr(req, "OK: written and checked, restarting\n");
    ESP_LOGI(TAG, "update: done, restarting into %s", dst->label);
    vTaskDelay(pdMS_TO_TICKS(500));
    esp_restart();
    return ESP_OK;
}

static void ota_task(void *arg)
{
    xEventGroupWaitBits(s_events, GOT_IP, pdFALSE, pdTRUE, portMAX_DELAY);

    if (mdns_init() == ESP_OK) {
        mdns_hostname_set(s_host);
        mdns_service_add(NULL, "_http", "_tcp", 80, NULL, 0);
    }

    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.stack_size = 8192;
    cfg.recv_wait_timeout = 15;
    httpd_handle_t srv = NULL;
    if (httpd_start(&srv, &cfg) != ESP_OK) { ESP_LOGE(TAG, "the HTTP server did not start"); vTaskDelete(NULL); }
    httpd_uri_t root = {.uri = "/", .method = HTTP_GET, .handler = get_root};
    httpd_uri_t upd = {.uri = "/update", .method = HTTP_POST, .handler = post_update};
    httpd_register_uri_handler(srv, &root);
    httpd_register_uri_handler(srv, &upd);

    const esp_partition_t *run = esp_ota_get_running_partition();
    esp_ota_img_states_t st;
    if (esp_ota_get_state_partition(run, &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY) {
        esp_ota_mark_app_valid_cancel_rollback();
        ESP_LOGI(TAG, "this update can take the next one: kept");
    }
    ESP_LOGI(TAG, "ready: http://%s.local/ (%s), running from %s", s_host, s_ip, run->label);
    vTaskDelete(NULL);
}

esp_err_t p4_ota_start(const char *hostname)
{
    strlcpy(s_host, hostname, sizeof s_host);
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) { nvs_flash_erase(); err = nvs_flash_init(); }
    if (err != ESP_OK) return err;
    s_events = xEventGroupCreate();
    ESP_ERROR_CHECK(esp_netif_init());
    err = esp_event_loop_create_default();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) return err;
    esp_netif_t *sta = esp_netif_create_default_wifi_sta();
    esp_netif_set_hostname(sta, s_host);

    wifi_init_config_t wcfg = WIFI_INIT_CONFIG_DEFAULT();
    if ((err = esp_wifi_init(&wcfg)) != ESP_OK) { ESP_LOGE(TAG, "Wi-Fi: the C6 did not start (%s)", esp_err_to_name(err)); return err; }
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_event, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_event, NULL);
    esp_wifi_set_mode(WIFI_MODE_STA);
    // GB, as ClkLinkRec: the default world-safe setting scans channels 12 and 13 only passively
    if ((err = esp_wifi_set_country_code("GB", false)) != ESP_OK) ESP_LOGW(TAG, "Wi-Fi: country not set (%s)", esp_err_to_name(err));
    s_retry = xTimerCreate("wifi_retry", pdMS_TO_TICKS(5000), pdFALSE, NULL, retry);
    use_next(true);
    esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
    if ((err = esp_wifi_start()) != ESP_OK) return err;
    xTaskCreate(ota_task, "p4_ota", 6144, NULL, 4, NULL);
    return ESP_OK;
}
