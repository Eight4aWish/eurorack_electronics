idf_component_register(SRCS "p4_ota.c"
                       INCLUDE_DIRS "include"
                       PRIV_REQUIRES nvs_flash esp_netif esp_event esp_wifi esp_http_server app_update esp_app_format)
