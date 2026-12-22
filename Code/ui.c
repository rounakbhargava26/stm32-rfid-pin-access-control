#include "project.h"

#define CHARS_PER_LINE 21


//pixel wise drawing of characters
static const uint8_t font[95][5] = {
    {0x00,0x00,0x00,0x00,0x00}, {0x00,0x00,0x5F,0x00,0x00}, {0x00,0x07,0x00,0x07,0x00},
    {0x14,0x7F,0x14,0x7F,0x14}, {0x24,0x2A,0x7F,0x2A,0x12}, {0x23,0x13,0x08,0x64,0x62},
    {0x36,0x49,0x55,0x22,0x50}, {0x00,0x05,0x03,0x00,0x00}, {0x00,0x1C,0x22,0x41,0x00},
    {0x00,0x41,0x22,0x1C,0x00}, {0x14,0x08,0x3E,0x08,0x14}, {0x08,0x08,0x3E,0x08,0x08},
    {0x00,0x50,0x30,0x00,0x00}, {0x08,0x08,0x08,0x08,0x08}, {0x00,0x60,0x60,0x00,0x00},
    {0x20,0x10,0x08,0x04,0x02}, {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00},
    {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31}, {0x18,0x14,0x12,0x7F,0x10},
    {0x27,0x45,0x45,0x45,0x39}, {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E}, {0x00,0x36,0x36,0x00,0x00},
    {0x00,0x56,0x36,0x00,0x00}, {0x08,0x14,0x22,0x41,0x00}, {0x14,0x14,0x14,0x14,0x14},
    {0x00,0x41,0x22,0x14,0x08}, {0x02,0x01,0x51,0x09,0x06}, {0x32,0x49,0x79,0x41,0x3E},
    {0x7E,0x11,0x11,0x11,0x7E}, {0x7F,0x49,0x49,0x49,0x36}, {0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x22,0x1C}, {0x7F,0x49,0x49,0x49,0x41}, {0x7F,0x09,0x09,0x09,0x01},
    {0x3E,0x41,0x49,0x49,0x7A}, {0x7F,0x08,0x08,0x08,0x7F}, {0x00,0x41,0x7F,0x41,0x00},
    {0x20,0x40,0x41,0x3F,0x01}, {0x7F,0x08,0x14,0x22,0x41}, {0x7F,0x40,0x40,0x40,0x40},
    {0x7F,0x02,0x0C,0x02,0x7F}, {0x7F,0x04,0x08,0x10,0x7F}, {0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06}, {0x3E,0x41,0x51,0x21,0x5E}, {0x7F,0x09,0x19,0x29,0x46},
    {0x46,0x49,0x49,0x49,0x31}, {0x01,0x01,0x7F,0x01,0x01}, {0x3F,0x40,0x40,0x40,0x3F},
    {0x1F,0x20,0x40,0x20,0x1F}, {0x3F,0x40,0x38,0x40,0x3F}, {0x63,0x14,0x08,0x14,0x63},
    {0x07,0x08,0x70,0x08,0x07}, {0x61,0x51,0x49,0x45,0x43}, {0x00,0x7F,0x41,0x41,0x00},
    {0x02,0x04,0x08,0x10,0x20}, {0x00,0x41,0x41,0x7F,0x00}, {0x04,0x02,0x01,0x02,0x04},
    {0x40,0x40,0x40,0x40,0x40}, {0x00,0x01,0x02,0x04,0x00}, {0x20,0x54,0x54,0x54,0x78},
    {0x7F,0x48,0x44,0x44,0x38}, {0x38,0x44,0x44,0x44,0x20}, {0x38,0x44,0x44,0x48,0x7F},
    {0x38,0x54,0x54,0x54,0x18}, {0x08,0x7E,0x09,0x01,0x02}, {0x0C,0x52,0x52,0x52,0x3E},
    {0x7F,0x08,0x04,0x04,0x78}, {0x00,0x44,0x7D,0x40,0x00}, {0x20,0x40,0x44,0x3D,0x00},
    {0x7F,0x10,0x28,0x44,0x00}, {0x00,0x41,0x7F,0x40,0x00}, {0x7C,0x04,0x18,0x04,0x78},
    {0x7C,0x08,0x04,0x04,0x78}, {0x38,0x44,0x44,0x44,0x38}, {0x7C,0x14,0x14,0x14,0x08},
    {0x08,0x14,0x14,0x18,0x7C}, {0x7C,0x08,0x04,0x04,0x08}, {0x48,0x54,0x54,0x54,0x20},
    {0x04,0x3F,0x44,0x40,0x20}, {0x3C,0x40,0x40,0x20,0x7C}, {0x1C,0x20,0x40,0x20,0x1C},
    {0x3C,0x40,0x30,0x40,0x3C}, {0x44,0x28,0x10,0x28,0x44}, {0x0C,0x50,0x50,0x50,0x3C},
    {0x44,0x64,0x54,0x4C,0x44}, {0x00,0x08,0x36,0x41,0x00}, {0x00,0x00,0x7F,0x00,0x00},
    {0x00,0x41,0x36,0x08,0x00}, {0x10,0x08,0x08,0x10,0x08}
};

//keys in the keypad
static const char keys[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'0', 'F', 'E', 'D'}
};

uint8_t oled_ok    = 1;
uint8_t oled_error = 0;
uint8_t i2c_lines  = 0;
uint8_t oled_addr  = 0x78;

#define OLED_COL_OFFSET  0

//4 types of error
/*              1 = SDA or SCL is held low before anything was sent
                2 = START could not be sent (bus problem, same causes as 1)
                3 = nobody answered at 0x3C or 0x3D
                4 = timeout in the middle of sending data
                */
static void oled_fail(uint8_t err)
{
    if (oled_error == 0) {
        oled_error = err;
    }
    oled_ok = 0;
}

//9th bit is for Stop
static void i2c_send_stop(void)
{
    uint32_t start = millis();

    I2C1->CR1 |= (1UL << 9);
    while ((I2C1->CR1 & (1UL << 9)) && (millis() - start) < 2);
}


//checks whether a particular bit or combination of bits is set or not.
static uint8_t i2c_wait(uint32_t mask, uint8_t err)
{
    uint32_t start = millis();

    while (!(I2C1->SR1 & mask)) {
        if ((millis() - start) > 5) {
            i2c_send_stop();
            oled_fail(err);
            return 0;
        }
    }
    return 1;
}

//Bus recovery if an interrupt keeps the SDA low so 9 clk pulses on SCL releases any slave which was holding it
static void i2c_bus_recover(void)
{
    uint8_t i;
    volatile uint32_t w;

    GPIOB->MODER &= ~((3UL << (7 * 2)) | (3UL << (8 * 2))); ///Setting PB7 to input
    GPIOB->MODER |=  (1UL << (8 * 2)); //setting PB8 to output (general purpose mode)
    GPIOB->BSRR = (1UL << 8); // enabling PB8 (SCL) 
    for (w = 0; w < 2000; w++);
    for (i = 0; i < 9; i++) {
        GPIOB->BSRR = (1UL << (8 + 16)); //SCL low
        for (w = 0; w < 300; w++);
        GPIOB->BSRR = (1UL << 8); //SCL high
        for (w = 0; w < 300; w++);
    }
    i2c_lines = (uint8_t)((GPIOB->IDR >> 7) & 3);
}

static void i2c_init(void)
{
    //eneabling the bus peripherals
    RCC->AHB1ENR |= (1UL << 1);  
    RCC->APB1ENR |= (1UL << 21);

    //putting in open drain configuration
    GPIOB->OTYPER |= (1UL << 7) | (1UL << 8);
    GPIOB->PUPDR &= ~((3UL << (7 * 2)) | (3UL << (8 * 2))); //clearing
    GPIOB->PUPDR |=  ((1UL << (7 * 2)) | (1UL << (8 * 2))); //enabling pullup

    i2c_bus_recover();


    GPIOB->AFR[0] &= ~(0xFUL << (7 * 4));
    GPIOB->AFR[0] |=  (4UL << (7 * 4)); //using AF4
    GPIOB->AFR[1] &= ~(0xFUL << ((8 - 8) * 4));
    GPIOB->AFR[1] |=  (4UL << ((8 - 8) * 4)); 
    GPIOB->MODER &= ~((3UL << (7 * 2)) | (3UL << (8 * 2)));
    GPIOB->MODER |=  ((2UL << (7 * 2)) | (2UL << (8 * 2))); //GPIO Mode to Alternate function

    I2C1->CR1 = (1UL << 15);
    I2C1->CR1 = 0;
    I2C1->CR2 = 42; // APB clock on MHz
    I2C1->CCR = 210; // 100 kHz: 42 MHz / (2 x 100 kHz) = 210
    I2C1->TRISE = 43; //42MHz * 1us = 42+1
    I2C1->CR1 |= 1; //enabling peripheral

    if (i2c_lines != 3 || (I2C1->SR2 & (1UL << 1))) {
        oled_fail(1);
    }
}

static uint8_t i2c_start(uint8_t addr)
{
    if (!oled_ok) {
        return 0;
    }
    I2C1->CR1 |= (1UL << 8); ///enabling start bit
    if (!i2c_wait(1UL << 0, 2)) return 0; //not enabled start bit yet
    I2C1->DR = addr;
    if (!i2c_wait((1UL << 1) | (1UL << 10), 4)) return 0;
    if (I2C1->SR1 & (1UL << 10)) { //acknowledge failure
        I2C1->SR1 &= ~(1UL << 10);
        i2c_send_stop();
        oled_fail(3);
        return 0;
    }
    (void)I2C1->SR1;
    (void)I2C1->SR2;
    return 1;
}

static void i2c_write(uint8_t b)
{
    if (!oled_ok) return;
    if (!i2c_wait(1UL << 7, 4)) return;  //7th bit data register empty
    I2C1->DR = b;
}

static void i2c_stop(void)
{
    if (!oled_ok) return;
    if (!i2c_wait(1UL << 2, 4)) return; //BTF: Byte transfer finished
    i2c_send_stop();
}

static uint8_t oled_probe(uint8_t addr)
{
    oled_ok = 1; 
    oled_error = 0;
    if (!i2c_start(addr)) {
        return 0;
    }
    i2c_send_stop();
    return 1;
}

static void oled_command(uint8_t c)
{
    if (!i2c_start(oled_addr)) {
        return;
    }
    i2c_write(0x00); //oled control byte
    i2c_write(c);
    i2c_stop();
}

static void oled_select_page(uint8_t page, uint8_t column) //selects that character displayed
{
    oled_command(0xB0 | page); //which page
    oled_command(0x00 | (column & 0x0F)); //lower column address
    oled_command(0x10 | (column >> 4)); //upper column address
}

static void oled_write_line(uint8_t page, const char *text)
{
    uint8_t i;
    uint8_t col;
    char c;
    uint8_t ended = 0;

    if (!oled_ok) return;
    oled_select_page(page, OLED_COL_OFFSET);
    if (!i2c_start(oled_addr)) {
        return;
    }
    //writing one line
    i2c_write(0x40);
    for (i = 0; i < CHARS_PER_LINE; i++) {
        c = ended ? ' ' : text[i];
        if (c == '\0') {
            ended = 1;
            c = ' ';
        }
        if (c < ' ' || c > '~') {
            c = '?';
        }
        for (col = 0; col < 5; col++) {
            i2c_write(font[c - ' '][col]);
        }
        i2c_write(0x00);
    }
    i2c_write(0x00);
    i2c_write(0x00);
    i2c_stop();
}

static void oled_clear_page(uint8_t page)
{
    uint8_t i;
    //deletes the entire line

    if (!oled_ok) return;
    oled_select_page(page, 0);
    if (!i2c_start(oled_addr)) {
        return;
    }
    i2c_write(0x40);
    for (i = 0; i < 132; i++) {
        i2c_write(0x00);
    }
    i2c_stop();
}

static void oled_init(void)
{
    const uint8_t init_cmds[] = {
        // display off
        0xAE,        // display off
        0xD5, 0x80,  // clock divide ratio
        0xA8, 0x3F,  // multiplex = 64 rows
        0xD3, 0x00,  // no display offset
        0x40,        // start line 0
        0x8D, 0x14,  // charge pump on (makes the panel voltage from 3V)
        0x20, 0x02,  // page addressing mode
        0xA1,        // mirror columns, so text is not backwards
        0xC8,        // scan rows from bottom, so text is not upside down
        0xDA, 0x12,  // COM pin layout for 128x64
        0x81, 0xCF,  // contrast
        0xD9, 0xF1,  // pre-charge period
        0xDB, 0x40,  // VCOMH level
        0xA4,        // show RAM contents
        0xA6,        // normal (not inverted)
        0xAF         // display on
        
    };
    uint8_t i;

    delay_ms(100);
    if (!oled_ok) {
        return;
    }
    //I2C address is 0x3C and 0x3D
    oled_addr = 0x78;
    if (!oled_probe(oled_addr)) {
        oled_addr = 0x7A;
        if (!oled_probe(oled_addr)) { 
            oled_addr = 0;
            return;
        }
    }

    for (i = 0; i < sizeof(init_cmds); i++) {
        oled_command(init_cmds[i]);
    }
    for (i = 0; i < 8; i++) {
        oled_clear_page(i);
    }
}

void oled_show(const char *line1, const char *line2)
{
    oled_write_line(2, line1);
    oled_write_line(5, line2);
}

    static void keypad_init(void)
    {
        RCC->AHB1ENR |= (1UL << 4);

        GPIOE->MODER &= ~((3UL << (7 * 2)) | (3UL << (8 * 2)) | (3UL << (9 * 2)) | (3UL << (10 * 2))); //configured as outupt (PE7-PE10)
        GPIOE->MODER |=  ((1UL << (7 * 2)) | (1UL << (8 * 2)) | (1UL << (9 * 2)) | (1UL << (10 * 2)));
        GPIOE->BSRR = (0xFUL << 7); //All columns to high

        GPIOE->MODER &= ~((3UL << (11 * 2)) | (3UL << (12 * 2)) | (3UL << (13 * 2)) | (3UL << (14 * 2))); //configured as input (PE11-PE14)
        GPIOE->PUPDR &= ~((3UL << (11 * 2)) | (3UL << (12 * 2)) | (3UL << (13 * 2)) | (3UL << (14 * 2)));
        GPIOE->PUPDR |=  ((1UL << (11 * 2)) | (1UL << (12 * 2)) | (1UL << (13 * 2)) | (1UL << (14 * 2))); //pull up to high
    }

    static char keypad_scan(void)
    {
        uint8_t c;
        uint8_t r;
        uint32_t rows;
        volatile uint32_t wait;

        for (c = 0; c < 4; c++) {
            GPIOE->BSRR = (0xFUL << 7);
            GPIOE->BSRR = (1UL << (7 + c + 16)); //checks which row becomes low when a columns is set to low
            for (wait = 0; wait < 100; wait++);
            rows = (GPIOE->IDR >> 11) & 0xF;
            for (r = 0; r < 4; r++) {
                if (!(rows & (1UL << r))) {
                    GPIOE->BSRR = (0xFUL << 7);
                    return keys[r][c];
                }
            }
        }
        GPIOE->BSRR = (0xFUL << 7);
        return 0;
    }

/* Debounced key: returns a key once, when it has been held steadily for 20 ms.
   Holding it down does not repeat it. Returns 0 the rest of the time. */
    char keypad_get_key(void)
    {
        static char last_read = 0;
        static char reported  = 0;
        static uint32_t changed_at = 0;
        char now = keypad_scan();

        if (now != last_read) {
            last_read = now;
            changed_at = millis();
            return 0;
        }
        if ((millis() - changed_at) >= 20 && now != reported) {
            reported = now;
            return now;
        }
        return 0;
    }

void ui_init(void)
{
    i2c_init();
    keypad_init();
    oled_init();
}

void ui_power(uint8_t on)
{
    if (on) {
        RCC->APB1ENR |= (1UL << 21);
        oled_command(0x8D);
        oled_command(0x14);
        oled_command(0xAF);
    } else {
        oled_command(0xAE);
        oled_command(0x8D); // charge pump off
        oled_command(0x10);  // I2C1 clock off
        RCC->APB1ENR &= ~(1UL << 21);
        GPIOE->BSRR = (0xFUL << 7);
    }
}
