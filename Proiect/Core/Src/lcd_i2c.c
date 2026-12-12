#include "lcd_i2c.h"

#define LCD_ADRESA  (0x27 << 1)   // adresa gasita la scanare, deplasata pentru HAL
#define LCD_RS      0x01          // bitul 0: 1 = caracter, 0 = comanda
#define LCD_EN      0x04          // bitul 2: impulsul de citire
#define LCD_LUMINA  0x08          // bitul 3: lumina de fundal aprinsa

static I2C_HandleTypeDef *lcd_i2c;   // I2C-ul folosit, primit la initializare

// Trimite 4 biti (pozitiile 4-7 din "jumatate") cu un impuls pe EN
static void LCD_TrimiteJumatate(uint8_t jumatate, uint8_t rs)
{
    uint8_t date = (jumatate & 0xF0) | LCD_LUMINA | rs;
    uint8_t buf[2];
    buf[0] = date | LCD_EN;   // EN = 1: datele sunt pregatite
    buf[1] = date;            // EN = 0: afisajul le citeste acum
    HAL_I2C_Master_Transmit(lcd_i2c, LCD_ADRESA, buf, 2, 10);
}

// Trimite un octet intreg: intai bitii de sus, apoi pe cei de jos
static void LCD_TrimiteOctet(uint8_t octet, uint8_t rs)
{
    LCD_TrimiteJumatate(octet & 0xF0, rs);
    LCD_TrimiteJumatate((octet << 4) & 0xF0, rs);
}

static void LCD_Comanda(uint8_t comanda)
{
    LCD_TrimiteOctet(comanda, 0);
}

void LCD_Init(I2C_HandleTypeDef *hi2c)
{
    lcd_i2c = hi2c;
    HAL_Delay(50);                        // afisajul porneste mai greu

    // Secventa de pornire din documentatia HD44780, pentru modul pe 4 biti
    LCD_TrimiteJumatate(0x30, 0); HAL_Delay(5);
    LCD_TrimiteJumatate(0x30, 0); HAL_Delay(1);
    LCD_TrimiteJumatate(0x30, 0); HAL_Delay(1);
    LCD_TrimiteJumatate(0x20, 0); HAL_Delay(1);   // trece in modul pe 4 biti

    LCD_Comanda(0x28);   // 4 biti, 2 randuri, caractere 5x8
    LCD_Comanda(0x0C);   // afisaj pornit, fara cursor vizibil
    LCD_Comanda(0x06);   // dupa fiecare caracter, cursorul trece la dreapta
    LCD_Clear();
}

void LCD_Clear(void)
{
    LCD_Comanda(0x01);   // sterge ecranul
    HAL_Delay(2);        // stergerea dureaza aproximativ 1,5 ms
}

void LCD_SetCursor(uint8_t rand, uint8_t coloana)
{
    uint8_t adresa = (rand == 0) ? 0x00 : 0x40;   // primul rand incepe la 0x00, al doilea la 0x40
    LCD_Comanda(0x80 | (adresa + coloana));
}

void LCD_Print(const char *text)
{
    while (*text)
    {
        LCD_TrimiteOctet((uint8_t)*text, LCD_RS);
        text++;
    }
}