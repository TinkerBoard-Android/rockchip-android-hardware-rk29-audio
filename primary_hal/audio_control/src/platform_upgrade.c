/*
 * Copyright (C) 2012 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/* FOR debug */
#define LOG_TAG "dsp_upgrade"

#define LOG_NDEBUG 0        /* ALOGV */
#define LOG_NIDEBUG 0       /* ALOGI */
#define LOG_NDDEBUG 0       /* ALOGD */

#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <sys/stat.h>
#include <log/log.h>
#include <openssl/md5.h>

#include "platform_upgrade.h"
#include "platform_spi2apb.h"

static uint8_t *read_buf = NULL;
static uint8_t *write_buf = NULL;

upgrade_callback_t upgrade_callback = NULL;

const char *md5_file = "md5sum.txt";
const char *boot_file = "rk2118_upgrade.bin";
const char *fw_file = "Firmware.img";

const char *const boot_file_path[] =
{
    "/vendor/firmware/dsp/",
    "/data/firmware/dsp/",
    "/etc/firmware/dsp/"
};

const char *const firmware_file_path[] =
{
    "/vendor/firmware/dsp/",
    "/data/firmware/dsp/",
    "/etc/firmware/dsp/"
};

static int32_t platform_upgrade_check_boot_exists(char *boot_path)
{
    int32_t path_num = 0;

    path_num = sizeof(boot_file_path) / sizeof(boot_file_path[0]);
    for (int i = 0; i < path_num; i++)
    {

        sprintf(boot_path, "%s%s", boot_file_path[i], boot_file);

        if (access(boot_path, F_OK) == 0)
            return 0;
    }

    if (!boot_path) boot_path[0] = '\0';

    return -ENOENT;
}

static int32_t platform_upgrade_check_firmware_exists(char *md5_path, char *fw_path)
{
    int32_t path_num = 0;

    path_num = sizeof(firmware_file_path) / sizeof(firmware_file_path[0]);
    for (int i = 0; i < path_num; i++)
    {

        sprintf(md5_path, "%s%s", firmware_file_path[i], md5_file);
        sprintf(fw_path, "%s%s", firmware_file_path[i], fw_file);

        if (access(md5_path, F_OK) == 0 && access(fw_path, F_OK) == 0)
            return 0;
    }

    if (!md5_path) md5_path[0] = '\0';
    if (!fw_path) fw_path[0] = '\0';

    return -ENOENT;
}

static int32_t platform_upgrade_check_md5(char *md5_path, char *fw_path)
{
    int32_t file_hd = -1;
    char original_hash[512];
    char calculate_hash[512];

    MD5_CTX md5_ctx;
    unsigned char buffer[1024];
    size_t bytes_read;
    unsigned char result[MD5_DIGEST_LENGTH];

    /* read md5 */
    file_hd = open(md5_path, O_RDONLY, 0);
    if (file_hd < 0)
    {
        ALOGE("open %s file err!\n", md5_path);
        return -ENOENT;
    }

    read(file_hd, original_hash, 512);
    close(file_hd);

    /* calculate md5 */
    file_hd = open(fw_path, O_RDONLY, 0);
    if (file_hd < 0)
    {
        ALOGE("open %s file err!\n", fw_path);
        return -ENOENT;
    }

    MD5_Init(&md5_ctx);

    while ((bytes_read =read(file_hd, buffer, 1024)) > 0) {
        MD5_Update(&md5_ctx, buffer, bytes_read);
    }

    close(file_hd);

    MD5_Final(result, &md5_ctx);

    for (int i = 0; i < MD5_DIGEST_LENGTH; i++) {
        sprintf(calculate_hash + (i * 2), "%02x", result[i]);
    }
    calculate_hash[MD5_DIGEST_LENGTH * 2] = '\0';

    ALOGI("original_hash: %s\n", original_hash);
    ALOGI("calculate_hash: %s\n", calculate_hash);

    if (strncmp(calculate_hash, original_hash, MD5_DIGEST_LENGTH * 2) == 0)
        return 1;
    else
        return 0;
}

uint32_t platform_upgrade_calc_hash(uint32_t *data_buf, uint32_t size)
{
    uint32_t i;
    uint32_t parity = 0x000055aa;

    size = size >> 2;
    for (i = 0; i < size; i++)
        parity += data_buf[i];

    return parity;
}

static int32_t platform_upgrade_check_reg(uint32_t reg, uint32_t flag)
{
    int32_t status = 0xFFFF;
    int32_t wait_timeout = 0;

    do{
        status = platform_spi2apb_read_reg(reg);
        if (wait_timeout++ >= WAIT_READY_TIMEOUT_MAX_COUNT)
        {
            ALOGI("status (0x%x) != (0x%x)\n", flag, status);
            return 0;
        }
        else
        {
            usleep(50 * 1000); // 50ms
        }
    }while ((status & 0xFFFF) != flag);

    return 1;
}

static int platform_upgrade_gpio_direction(int pin, char *direction)
{
    FILE *fp;
    char path[60];

    sprintf(path, "/sys/class/gpio/gpio%d/direction", pin);

    if (chmod(path, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH) == -1) {
        ALOGE("chmod %s failed, err: %s\n", path, strerror(errno));
        return 1;
    }

    fp = fopen(path, "w");
    if (!fp) {
        ALOGE("failed to open %s, err: %s\n", path, strerror(errno));
        return -1;
    }

    fprintf(fp, "%s", direction);
    fclose(fp);

    return 0;
}

static int platform_upgrade_gpio_value(int pin, int value)
{
    FILE *fp;
    char path[60];

    sprintf(path, "/sys/class/gpio/gpio%d/value", pin);

    if (chmod(path, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH) == -1) {
        ALOGE("chmod %s failed, err: %s\n", path, strerror(errno));
        return 1;
    }

    fp = fopen(path, "w");
    if (!fp) {
        ALOGE("failed to open %s, err: %s\n", path, strerror(errno));
        return -1;
    }

    fprintf(fp, "%d", value);
    fclose(fp);

    return 0;
}

static int platform_upgrade_enter_maskroom()
{
    ALOGI("%s\n", __FUNCTION__);

    platform_upgrade_gpio_direction(MASKROOM_PIN, "out");
    platform_upgrade_gpio_direction(RESET_PIN, "out");

    platform_upgrade_gpio_value(MASKROOM_PIN, 1);
    platform_upgrade_gpio_value(RESET_PIN, 0);
    usleep(10 * 1000);
    platform_upgrade_gpio_value(RESET_PIN, 1);

    usleep(100 * 1000);

    return 0;
}

static int platform_upgrade_reset_platform()
{
    ALOGI("%s\n", __FUNCTION__);

    platform_upgrade_gpio_direction(MASKROOM_PIN, "out");
    platform_upgrade_gpio_direction(RESET_PIN, "out");

    platform_upgrade_gpio_value(MASKROOM_PIN, 0);
    platform_upgrade_gpio_value(RESET_PIN, 0);
    usleep(10 * 1000);
    platform_upgrade_gpio_value(RESET_PIN, 1);

    return 0;
}

int32_t platform_upgrade_boot_request(uint16_t cmd, uint32_t load_addr, uint32_t boot_len, uint32_t flag)
{
    int32_t ret = -1;
    boot_request_t req;

    req.flag = flag;//BOOT_FLAG_CRC | BOOT_FLAG_RUN;
    req.load_addr = load_addr;
    req.boot_len = boot_len;
    req.hash = 0;//js_hash((uint8*)data, boot_len);
    req.status = CMD_ST_BUSY;
    req.cmd = cmd;

    ALOGE("%s: cmd 0x%x addr:0x%x len %d flag %d\n", __func__, cmd, load_addr, boot_len, flag);

    ret = platform_spi2apb_write_io(TO_NS_ADDR(SPI_REQ_ADDR), (void *)&req, sizeof(boot_request_t));
    if (ret < 0)
    {
        ALOGE("spi_write_io fail addr:0x%x\n", SPI_REQ_ADDR);
        goto end;
    }

end:
    return ret;
}

int32_t platform_upgrade_spi_request(uint16_t cmd, uint32_t addr, uint32_t nsec, uint32_t flag, uint32_t hash)
{
    spi_request_t req;

    memset((void *)&req, 0, sizeof(spi_request_t));
    req.tag = 0x4B52;
    req.version = 0;
    req.head_size = sizeof(spi_request_t);

    req.buf_addr = SPI_XFER_ADDR1;
    req.lba = addr;
    req.nsec = nsec;
    req.status = CMD_ST_BUSY;
    req.cmd = cmd;

    if (flag & 0x01)
    {
        req.flag |= BOOT_FLAG_CRC;
        req.parity = hash;
    }

    return platform_spi2apb_write_io(TO_NS_ADDR(SPI_REQ_ADDR), (void *)&req, sizeof(spi_request_t));;
}

/*
 *  Programmed Chip Upgrade
 */
static int32_t platform_upgrade_flashed_ota_process(char *firmware_path)
{
    ALOGI("%s %s\n", __FUNCTION__, firmware_path);

    return 0;
}

/*
 *  platform_upgrade_fresh_downloader_boot_bin
 *
 */
static int32_t platform_upgrade_fresh_downloader_boot_bin(const char *file_path)
{
    int32_t ret = 0;
    int32_t file_bin = -1;
    int32_t total = 0,readed = 0;
    uint32_t src_addr = SPI_0471_ADDR;
    uint8_t write_data[OTA_PKT_DATA_BYTES];
    uint8_t read_data[OTA_PKT_DATA_BYTES];
    uint32_t write_hash, read_hash;

    file_bin = open(file_path, O_RDONLY, 0);
    if (file_bin < 0)
    {
        ALOGE("open %s file err!\n", file_path);
        return -ENOENT;
    }

    ALOGD("download image %s begin\n", file_path);

    while (1)
    {
        readed = read(file_bin, write_data, OTA_PKT_DATA_BYTES);
        if (readed == 0)
        {
            ALOGE("%s: read file complete\n", __func__);
            break;
        }

        ALOGD("src_addr:0x%x readed: %d\n",src_addr, readed);
        ret = platform_spi2apb_write_io(TO_NS_ADDR(src_addr), write_data, readed);
        if(ret)
        {
            ALOGE("%s write filed\n", __FUNCTION__);
            return -EIO;
        }

        ret = platform_spi2apb_read_io(TO_NS_ADDR(src_addr), read_data, readed);

        write_hash = platform_upgrade_calc_hash((uint32_t *)write_data, readed);
        read_hash = platform_upgrade_calc_hash((uint32_t *)read_data, readed);
        if (write_hash != read_hash)
        {
            ALOGE("write_hash: 0x%x  read_hash: 0x%x\n", write_hash, read_hash);
            return -EIO;
        }

        src_addr += readed;
        total += readed;
        readed = 0;

        ALOGD("== dowloading bin %d ==\n", total);
    }

    usleep(50 * 1000);
    ret = platform_upgrade_boot_request(0x0471, SPI_0471_ADDR, total, BOOT_FLAG_CRC | BOOT_FLAG_RUN);

    return 0;
}

static int32_t platform_upgrade_fresh_downloader_firmware_image(const char *file_path, upgrade_callback_t callback)
{
    int32_t ret = 0;
    uint32_t sec_addr = 0;
    uint32_t nsec = OTA_PKT_DATA_BYTES << 9;
    uint32_t readed = 0, total = 0;
    uint32_t write_hash, read_hash;

    off_t file_size = 0;
    struct stat file_stat;

    int32_t file_img = open((const char *)file_path, O_RDONLY, 0);

    if (fstat(file_img, &file_stat) == -1) {
        ALOGE("Error getting file stats");
        close(file_img);
        return 1;
    }

    file_size = file_stat.st_size;
    ALOGD("download image %s begin, size: %ld byte\n", file_path, file_size);

    while (1)
    {

        readed = read(file_img, write_buf, OTA_PKT_DATA_BYTES);
        if (readed == 0)
        {
            ALOGE("%s: read file complete\n", __func__);
            ret = 0;
            break;
        }

        ALOGI("%s: readed %d\n", __func__, readed);

        if ((readed % 512) != 0)
        {
            ALOGE("%s readed not 512 align %d\n", __func__, readed);
            ret = -1;
            goto end;
        }

        nsec = readed >> 9;
        ret = platform_spi2apb_write_io(TO_NS_ADDR(SPI_XFER_ADDR1), (void *)write_buf, nsec << 9);
        if (ret != 0)
        {
            ALOGI("platform_spi2apb_write_io fail addr:0x%x\n", SPI_XFER_ADDR1);
            goto end;
        }

        write_hash = platform_upgrade_calc_hash((uint32_t *)write_buf, nsec << 9);

#if 1
        ret = platform_spi2apb_read_io(TO_NS_ADDR(SPI_XFER_ADDR1), (void *)read_buf, nsec << 9);
        if (ret < 0)
        {
            ALOGI("platform_spi2apb_read_io fail addr:0x%x\n", SPI_XFER_ADDR1);
            goto end;
        }

        read_hash = platform_upgrade_calc_hash((uint32_t *)read_buf, nsec << 9);
        if (write_hash != read_hash)
        {
            ALOGE("crc error: 0x%x != 0x%x\n", write_hash, read_hash);
            break;
        }
#endif

        ret = platform_upgrade_spi_request(SPI_LBA_WRITE_10, sec_addr, nsec, 1, write_hash);

        /* check write flash request */
        ret = platform_upgrade_check_reg(APB_CMD_QUERY_REG2, WRITE_FLASH_DONE);
        if (ret != 1)
        {
            ALOGE("write firmware failed\n");
            return -EIO;
        }

        sec_addr += nsec;
        total += readed;
        readed = 0;

        if (callback)
        {
            float percent = (float)total / file_size;
            callback(upgrade_state_download_fw, (float)(percent * 100));
        }

        //ALOGI("== downloading %ld / %d ==\n", file_size, total);
    }

end:
    return ret;
}

/*
 *  Unprogrammed Chip Upgrade
 */
static int32_t platform_upgrade_fresh_ota_process(char *boot_path, char *firmware_path, upgrade_callback_t callback)
{
    int32_t ret = 0;

    ALOGI("%s\n", __FUNCTION__);

    /* entry maskroom */
    ret = platform_upgrade_enter_maskroom();

    /* maskroom mode */
    ret = platform_upgrade_check_reg(APB_CMD_QUERY_REG2, MASKROOM_MODE);
    if (ret != 1)
    {
        ALOGE("check maskroom failed\n");
        return -EIO;
    }

    if (callback)
        callback(upgrade_state_download_bin, 0);

    /* download boot program */
    ret = platform_upgrade_fresh_downloader_boot_bin(boot_path);
    if (ret)
    {
        ALOGE("downalod boot bin failed, ret:%d\n", ret);
        return ret;
    }

    /* boot program is ready */
    ret = platform_upgrade_check_reg(APB_CMD_QUERY_REG2, BOOT_IS_READY);
    if (ret != 1)
    {
        ALOGE("boot loader program failed, ret:%d\n", ret);
        return ret;
    }

    if (callback)
        callback(upgrade_state_download_fw, 0);

    /* download main program */
    ret = platform_upgrade_fresh_downloader_firmware_image(firmware_path, callback);
    if (ret)
    {
        ALOGE("downalod firmware image failed, ret:%d\n", ret);
        return ret;
    }

    if (callback)
        callback(upgrade_state_download_sucess, 0);

    /* reset platform */
    ret = platform_upgrade_reset_platform();

    return 0;
}

static bool platform_upgrade_request_breath()
{
    return false;
}

int32_t platform_upgrade_process(void)
{
    int32_t ret = 0;
    char md5_path[128] = {0};
    char boot_path[128] = {0};
    char fw_path[128] = {0};
    upgrade_callback_t callback = upgrade_callback;

    struct timeval start, end;
    double used_time;

    ALOGD("%s", __FUNCTION__);

    /* check fresh or flashed */
    ret = platform_upgrade_request_breath();

    gettimeofday(&start, NULL);

    if (ret == false)
    {

        if (callback)
            callback(upgrade_state_check_file, 0);

        ret = platform_upgrade_check_boot_exists(boot_path);
        if (ret)
        {
            if (callback)
                callback(upgrade_state_check_file_failed, 0);

            ALOGE("can't find boot bin, ret:%d\n", ret);
            return ret;
        }

        ret = platform_upgrade_check_firmware_exists(md5_path, fw_path);
        if (ret)
        {
            if (callback)
                callback(upgrade_state_check_file_failed, 0);

            ALOGE("can't find image or hash file, ret:%d\n", ret);
            return ret;
        }

        ret = platform_upgrade_check_md5(md5_path, fw_path);
        if (ret != 1)
        {
            if (callback)
                callback(upgrade_state_check_hash_failed, 0);

            ALOGE("md5 mismatch\n");
            return -ENOENT;
        }

        ret = platform_upgrade_fresh_ota_process(boot_path, fw_path, callback);
        if (ret != 0)
        {
            if (callback)
                callback(upgrade_state_download_failed, 0);

            return ret;
        }
    }
    else
    {
        ret = platform_upgrade_check_firmware_exists(md5_path, fw_path);
        if (ret)
        {
            ALOGE("can't find image or hash, ret:%d\n", ret);
            return ret;
        }

        ret = platform_upgrade_check_md5(md5_path, fw_path);
        if (ret != 0)
        {
            ALOGE("md5 mismatch\n");
            return -ENOENT;
        }

        ret = platform_upgrade_flashed_ota_process(fw_path);
    }

    gettimeofday(&end, NULL);
    used_time = (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1000000.0;
    ALOGI("upgrade time taken: %f seconds\n", used_time);

    platform_upgrade_deinit();
    return 0;
}

int32_t platform_upgrade_init(upgrade_callback_t       callback)
{
    int ret = 0;

    ALOGD("%s", __FUNCTION__);

    read_buf = calloc(1, sizeof(struct upgrade_packet));
    if (read_buf == NULL)
    {
        ret =  -ENOMEM;
        ALOGE("malloc read_buf fail\n");
        goto err;
    }

    write_buf = calloc(1, sizeof(struct upgrade_packet));
    if (write_buf == NULL)
    {
        ret =  -ENOMEM;
        ALOGE("malloc write_buf fail\n");
        goto err;
    }

    if (callback != NULL)
        upgrade_callback = callback;

    return 0;

err:
    if (read_buf) free (read_buf);
    if (write_buf) free (write_buf);

    return ret;
}

int32_t platform_upgrade_deinit(void)
{
    int ret = 0;

    upgrade_callback = NULL;

    if (read_buf) free (read_buf);
    if (write_buf) free (write_buf);

    return ret;
}
