#include "project.h"
#include <stdio.h>

#define PN532_GET_FIRMWARE   0x02
#define PN532_SAM_CONFIG     0x14
#define PN532_RF_CONFIG      0x32
#define PN532_LIST_TARGET    0x4A
#define PN532_POWER_DOWN     0x16

#define SS_PORT              GPIOB
#define SS_PIN               12
#define SS_PORT_CLOCK        (1UL << 1)

#define RETRY_PERIOD_MS      3000
#define FAILS_BEFORE_RESET   3

uint8_t rfid_ok = 0;
uint32_t rfid_no_ack = 0;
uint32_t rfid_no_reply = 0;
uint32_t rfid_bad_reply = 0;
uint32_t rfid_no_card = 0;
uint32_t rfid_cards = 0;
uint32_t rfid_resets = 0;
uint8_t  rfid_last_status = 0;
uint8_t  rfid_ack_raw[6];

static uint8_t reply[64];
static uint8_t fail_streak = 0;
static uint32_t last_retry_ms = 0;

static void spi_init(void)
{
    RCC->AHB1ENR |= (1UL << 1) | SS_PORT_CLOCK;
    RCC->APB1ENR |= (1UL << 14);

    GPIOB->MODER &= ~((3UL << (13 * 2)) | (3UL << (14 * 2)) | (3UL << (15 * 2)));
    GPIOB->MODER |=  ((2UL << (13 * 2)) | (2UL << (14 * 2)) | (2UL << (15 * 2)));
    GPIOB->AFR[1] &= ~0xFFF00000UL;
    GPIOB->AFR[1] |=  0x55500000UL;

    GPIOB->PUPDR &= ~(3UL << (14 * 2));
    GPIOB->PUPDR |=  (1UL << (14 * 2));

    SS_PORT->BSRR = (1UL << SS_PIN);
    SS_PORT->OTYPER &= ~(1UL << SS_PIN);
    SS_PORT->MODER &= ~(3UL << (SS_PIN * 2));
    SS_PORT->MODER |=  (1UL << (SS_PIN * 2));

    SPI2->CR1 = 0;
    SPI2->CR1 = 0x03AC;
    SPI2->CR1 |= 0x0040;
}

static uint8_t spi_transfer(uint8_t b)
{
    while (!(SPI2->SR & 0x02));
    SPI2->DR = b;
    while (!(SPI2->SR & 0x01));
    return (uint8_t)SPI2->DR;
}

static void cs_low(void)  { SS_PORT->BSRR = (1UL << (SS_PIN + 16)); }
static void cs_high(void) { SS_PORT->BSRR = (1UL << SS_PIN); }

static void cs_settle(void)
{
    volatile uint32_t w;
    for (w = 0; w < 1500; w++);
}

static void send_abort(void)
{
    cs_low();
    delay_ms(1);
    spi_transfer(0x01);
    spi_transfer(0x00); spi_transfer(0x00); spi_transfer(0xFF);
    spi_transfer(0x00); spi_transfer(0xFF); spi_transfer(0x00);
    cs_high();
    delay_ms(1);
}

static void write_command(uint8_t cmd, const uint8_t *data, uint8_t n)
{
    uint8_t len = n + 2;
    uint8_t sum = 0xD4 + cmd;
    uint8_t i;

    cs_low();
    delay_ms(2);
    spi_transfer(0x01);
    spi_transfer(0x00);
    spi_transfer(0x00);
    spi_transfer(0xFF);
    spi_transfer(len);
    spi_transfer((uint8_t)(0x100 - len));
    spi_transfer(0xD4);
    spi_transfer(cmd);
    for (i = 0; i < n; i++) {
        spi_transfer(data[i]);
        sum += data[i];
    }
    spi_transfer((uint8_t)(0x100 - sum));
    spi_transfer(0x00);
    cs_high();
}

static uint8_t wait_ready(uint32_t timeout_ms)
{
    uint32_t start = millis();

    while (1) {
        cs_low();
        cs_settle();
        spi_transfer(0x02);
        rfid_last_status = spi_transfer(0x00);
        cs_high();
        if (rfid_last_status & 0x01) {
            return 1;
        }
        if ((millis() - start) >= timeout_ms) {
            return 0;
        }
        delay_ms(1);
    }
}

static uint8_t read_ack(void)
{
    const uint8_t ack[6] = {0x00, 0x00, 0xFF, 0x00, 0xFF, 0x00};
    uint8_t ok = 1;
    uint8_t i;

    cs_low();
    cs_settle();
    spi_transfer(0x03);
    for (i = 0; i < 6; i++) {
        rfid_ack_raw[i] = spi_transfer(0x00);
        if (rfid_ack_raw[i] != ack[i]) {
            ok = 0;
        }
    }
    cs_high();
    return ok;
}

static uint8_t read_reply(void)
{
    uint8_t len;
    uint8_t i;

    cs_low();
    cs_settle();
    spi_transfer(0x03);
    spi_transfer(0x00);
    spi_transfer(0x00);
    if (spi_transfer(0x00) != 0xFF) {
        cs_high();
        return 0;
    }
    len = spi_transfer(0x00);
    spi_transfer(0x00);
    for (i = 0; i < len; i++) {
        uint8_t b = spi_transfer(0x00);
        if (i < sizeof(reply)) {
            reply[i] = b;
        }
    }
    spi_transfer(0x00);
    spi_transfer(0x00);
    cs_high();

    if (len > sizeof(reply)) {
        len = sizeof(reply);
    }
    if (len < 2 || reply[0] != 0xD5) {
        return 0;
    }
    return len;
}

static uint8_t pn532_command(uint8_t cmd, const uint8_t *data, uint8_t n, uint32_t timeout_ms)
{
    uint8_t len;

    write_command(cmd, data, n);
    if (!wait_ready(10) || !read_ack()) {
        rfid_no_ack++;
        return 0;
    }
    if (!wait_ready(timeout_ms)) {
        rfid_no_reply++;
        send_abort();
        return 0;
    }
    len = read_reply();
    if (len == 0 || reply[1] != (uint8_t)(cmd + 1)) {
        rfid_bad_reply++;
        return 0;
    }
    return len;
}

static void print_link_diagnosis(void)
{
    uint8_t i;
    uint8_t all00 = 1;
    uint8_t allFF = 1;

    printf("RFID: last status byte = 0x%02X, last ACK bytes =", rfid_last_status);
    for (i = 0; i < 6; i++) {
        printf(" %02X", rfid_ack_raw[i]);
        if (rfid_ack_raw[i] != 0x00) all00 = 0;
        if (rfid_ack_raw[i] != 0xFF) allFF = 0;
    }
    printf("  (expected 00 00 FF 00 FF 00)\n");

    if ((rfid_last_status & 0x01) == 0) {
        printf("RFID: the PN532 never said 'ready'. Check: DIP switches = SPI (switch 1 OFF,\n");
        printf("      switch 2 ON, then unplug/replug the USB), VCC on 5V, GND shared, and the\n");
        printf("      8-pin header: SCK->PB13, MSO->PB14, MOSI->PB15, SS->PB12.\n");
    } else if (allFF) {
        printf("RFID: MISO reads all 1s: the PN532 is not driving MISO. Check the MSO->PB14 and\n");
        printf("      SS->PB12 wires, the DIP switches (SPI), and VCC on 5V.\n");
    } else if (all00) {
        printf("RFID: MISO reads all 0s: PN532 not driving MISO (wrong mode or no power).\n");
    } else {
        printf("RFID: bytes arrive but are wrong: check GND, SCK/MOSI not swapped, shorter wires.\n");
    }
}

static uint8_t pn532_configure(void)
{
    const uint8_t sam[3] = {0x01, 0x14, 0x01};
    const uint8_t retries[4] = {0x05, 0xFF, 0x01, 0x02};

    if (!pn532_command(PN532_SAM_CONFIG, sam, 3, 100)) return 0;
    if (!pn532_command(PN532_RF_CONFIG, retries, 4, 100)) return 0;
    return 1;
}

static uint8_t pn532_connect(uint8_t verbose)
{
    uint8_t len = 0;
    uint8_t attempt;

    cs_low();
    delay_ms(3);
    cs_high();
    delay_ms(5);
    for (attempt = 1; attempt <= 4; attempt++) {
        len = pn532_command(PN532_GET_FIRMWARE, 0, 0, 100);
        if (len >= 6) break;
        send_abort();
        delay_ms(20);
    }

    rfid_ok = (len >= 6 && reply[2] == 0x32) ? 1 : 0;
    if (verbose) {
        if (rfid_ok) {
            printf("RFID: PN532 found over SPI (IC 0x%02X), firmware %d.%d, after %d attempt(s)\n",
                   reply[2], reply[3], reply[4], attempt);
        } else if (len > 0) {
            printf("RFID: got a reply but IC = 0x%02X, not 0x32. Check SPI mode / LSB first\n", reply[2]);
        } else {
            printf("RFID: PN532 NOT answering over SPI after 4 attempts.\n");
            print_link_diagnosis();
        }
    }
    if (!rfid_ok) {
        return 0;
    }

    if (!pn532_configure()) {
        rfid_ok = 0;
        if (verbose) printf("RFID: SAMConfiguration / RFConfiguration FAILED\n");
        return 0;
    }
    if (verbose) printf("RFID: SAMConfiguration + RFConfiguration OK, ready for cards\n");
    return 1;
}

void rfid_init(void)
{
    spi_init();
    delay_ms(100);
    pn532_connect(1);
    last_retry_ms = millis();
}

void rfid_power(uint8_t on)
{
    const uint8_t wake_on_spi[1] = {0x20};

    if (on) {
        RCC->APB1ENR |= (1UL << 14);
        if (pn532_connect(0)) {
            printf("RFID: PN532 awake and ready\n");
        } else {
            printf("RFID: PN532 did not wake up (it will be retried every 3 s)\n");
        }
        last_retry_ms = millis();
    } else {
        if (rfid_ok) {
            if (pn532_command(PN532_POWER_DOWN, wake_on_spi, 1, 50)) {
                printf("RFID: PN532 in power-down mode\n");
            }
        }
        while (SPI2->SR & (1UL << 7));
        RCC->APB1ENR &= ~(1UL << 14);
    }
}

uint8_t rfid_read_uid(uint8_t *uid)
{
    const uint8_t list[2] = {0x01, 0x00};
    uint8_t len;
    uint8_t uid_len;
    uint8_t i;

    if (!rfid_ok) {
        if ((millis() - last_retry_ms) < RETRY_PERIOD_MS) {
            return 0;
        }
        last_retry_ms = millis();
        if (pn532_connect(0)) {
            printf("RFID: PN532 is answering again, set up again\n");
        } else {
            printf("RFID: PN532 still not answering (status 0x%02X, ACK %02X %02X %02X %02X %02X %02X)\n",
                   rfid_last_status, rfid_ack_raw[0], rfid_ack_raw[1], rfid_ack_raw[2],
                   rfid_ack_raw[3], rfid_ack_raw[4], rfid_ack_raw[5]);
            return 0;
        }
    }

    len = pn532_command(PN532_LIST_TARGET, list, 2, 300);
    if (len == 0) {
        fail_streak++;
        if (fail_streak >= FAILS_BEFORE_RESET) {
            fail_streak = 0;
            rfid_resets++;
            printf("RFID: %d failed polls in a row (PN532 reset? weak supply?), setting it up again\n",
                   FAILS_BEFORE_RESET);
            if (!pn532_connect(0)) {
                last_retry_ms = millis();
            }
        }
        return 0;
    }
    fail_streak = 0;

    if (len < 8 || reply[2] == 0) {
        rfid_no_card++;
        return 0;
    }
    rfid_cards++;
    uid_len = reply[7];
    if (uid_len > 7) {
        uid_len = 7;
    }
    if (8 + uid_len > len) {
        rfid_bad_reply++;
        return 0;
    }
    for (i = 0; i < uid_len; i++) {
        uid[i] = reply[8 + i];
    }
    return uid_len;
}
