// P4 SD check: can the Waveshare ESP32-P4-WIFI6 mount its microSD card, list it, write and read it back?
// Card power: Q1 (SI2301, P-channel) from ESP_3V3, gate on GPIO45, so low = on (Waveshare schematic).
// Card I/O: SDMMC slot 0 on GPIO39-44, in the I/O bank powered by on-chip LDO channel 4, held at 3.3 V; no UHS-I.
#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/unistd.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "driver/sdmmc_host.h"
#include "driver/gpio.h"
#include "sd_pwr_ctrl_by_on_chip_ldo.h"

#define MNT "/sdcard"
#define TEST_FILE MNT "/SDCHECK.BIN"
#define CHUNK (32 * 1024)
#define TOTAL (8 * 1024 * 1024)

static uint8_t buf[CHUNK];

static void fill(uint8_t *b, uint32_t seed) { for (int i = 0; i < CHUNK; i++) b[i] = (uint8_t)(seed * 131u + i * 7u); }

void app_main(void)
{
    printf("\n=== P4 SD CHECK ===\n");
    gpio_config_t pw = {.pin_bit_mask = 1ULL << 45, .mode = GPIO_MODE_OUTPUT};
    gpio_config(&pw);
    gpio_set_level(GPIO_NUM_45, 0);
    vTaskDelay(pdMS_TO_TICKS(100));

    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    host.slot = SDMMC_HOST_SLOT_0;
    host.max_freq_khz = SDMMC_FREQ_HIGHSPEED;
    sd_pwr_ctrl_ldo_config_t ldo = {.ldo_chan_id = 4};
    sd_pwr_ctrl_handle_t pwr = NULL;
    if (sd_pwr_ctrl_new_on_chip_ldo(&ldo, &pwr) != ESP_OK) { printf("RESULT: FAIL (LDO 4)\n"); return; }
    host.pwr_ctrl_handle = pwr;

    sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
    slot.width = 4;
    slot.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;

    esp_vfs_fat_sdmmc_mount_config_t mc = {.format_if_mount_failed = false, .max_files = 4};
    sdmmc_card_t *card = NULL;
    esp_err_t err = esp_vfs_fat_sdmmc_mount(MNT, &host, &slot, &mc, &card);
    if (err != ESP_OK) { printf("RESULT: FAIL mount: %s (0x%x)\n", esp_err_to_name(err), err); return; }
    sdmmc_card_print_info(stdout, card);
    printf("bus: %d-bit, %d kHz\n", slot.width, card->real_freq_khz);

    uint64_t total = 0, freeb = 0;
    esp_vfs_fat_info(MNT, &total, &freeb);
    printf("FAT: %.2f GB total, %.2f GB free\n", total / 1e9, freeb / 1e9);

    printf("root:\n");
    DIR *d = opendir(MNT);
    if (d) { struct dirent *e; while ((e = readdir(d))) printf("  %s%s\n", e->d_name, e->d_type == DT_DIR ? "/" : ""); closedir(d); }

    FILE *f = fopen(TEST_FILE, "wb");
    if (!f) { printf("RESULT: FAIL open for write\n"); return; }
    int64_t t0 = esp_timer_get_time();
    for (uint32_t n = 0; n < TOTAL / CHUNK; n++) { fill(buf, n); if (fwrite(buf, 1, CHUNK, f) != CHUNK) { printf("RESULT: FAIL write\n"); fclose(f); return; } }
    fflush(f); fsync(fileno(f)); fclose(f);
    double tw = (esp_timer_get_time() - t0) / 1e6;

    static uint8_t want[CHUNK];
    f = fopen(TEST_FILE, "rb");
    if (!f) { printf("RESULT: FAIL open for read\n"); return; }
    t0 = esp_timer_get_time();
    int bad = 0;
    for (uint32_t n = 0; n < TOTAL / CHUNK; n++) {
        if (fread(buf, 1, CHUNK, f) != CHUNK) { bad = -1; break; }
        fill(want, n);
        if (memcmp(buf, want, CHUNK)) bad++;
    }
    fclose(f);
    double tr = (esp_timer_get_time() - t0) / 1e6;
    unlink(TEST_FILE);
    printf("write 8 MB: %.2f s, %.2f MB/s\n", tw, TOTAL / 1e6 / tw);
    printf("read  8 MB: %.2f s, %.2f MB/s, %s\n", tr, TOTAL / 1e6 / tr, bad ? "MISMATCH" : "matches");
    printf("test file deleted\n");
    esp_vfs_fat_sdcard_unmount(MNT, card);
    printf("RESULT: %s\n", bad ? "FAIL readback" : "PASS");
}
