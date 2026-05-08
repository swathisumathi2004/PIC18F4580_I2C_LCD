
// PIC18F4580 Configuration Bit Settings

// 'C' source line config statements

// CONFIG1H
#pragma config OSC = HS         // Oscillator Selection bits (HS oscillator)
#pragma config FCMEN = OFF      // Fail-Safe Clock Monitor Enable bit (Fail-Safe Clock Monitor disabled)
#pragma config IESO = OFF       // Internal/External Oscillator Switchover bit (Oscillator Switchover mode disabled)

// CONFIG2L
#pragma config PWRT = OFF       // Power-up Timer Enable bit (PWRT disabled)
#pragma config BOREN = BOHW     // Brown-out Reset Enable bits (Brown-out Reset enabled in hardware only (SBOREN is disabled))
#pragma config BORV = 3         // Brown-out Reset Voltage bits (VBOR set to 2.1V)

// CONFIG2H
#pragma config WDT = OFF        // Watchdog Timer Enable bit (WDT disabled (control is placed on the SWDTEN bit))
#pragma config WDTPS = 32768    // Watchdog Timer Postscale Select bits (1:32768)

// CONFIG3H
#pragma config PBADEN = OFF     // PORTB A/D Enable bit (PORTB<4:0> pins are configured as digital I/O on Reset)
#pragma config LPT1OSC = OFF    // Low-Power Timer 1 Oscillator Enable bit (Timer1 configured for higher power operation)
#pragma config MCLRE = ON       // MCLR Pin Enable bit (MCLR pin enabled; RE3 input pin disabled)

// CONFIG4L
#pragma config STVREN = OFF     // Stack Full/Underflow Reset Enable bit (Stack full/underflow will not cause Reset)
#pragma config LVP = OFF        // Single-Supply ICSP Enable bit (Single-Supply ICSP disabled)
#pragma config BBSIZ = 1024     // Boot Block Size Select bit (1K words (2K bytes) boot block)
#pragma config XINST = OFF      // Extended Instruction Set Enable bit (Instruction set extension and Indexed Addressing mode disabled (Legacy mode))

// CONFIG5L
#pragma config CP0 = OFF        // Code Protection bit (Block 0 (000800-001FFFh) not code-protected)
#pragma config CP1 = OFF        // Code Protection bit (Block 1 (002000-003FFFh) not code-protected)
#pragma config CP2 = OFF        // Code Protection bit (Block 2 (004000-005FFFh) not code-protected)
#pragma config CP3 = OFF        // Code Protection bit (Block 3 (006000-007FFFh) not code-protected)

// CONFIG5H
#pragma config CPB = OFF        // Boot Block Code Protection bit (Boot block (000000-0007FFh) not code-protected)
#pragma config CPD = OFF        // Data EEPROM Code Protection bit (Data EEPROM not code-protected)

// CONFIG6L
#pragma config WRT0 = OFF       // Write Protection bit (Block 0 (000800-001FFFh) not write-protected)
#pragma config WRT1 = OFF       // Write Protection bit (Block 1 (002000-003FFFh) not write-protected)
#pragma config WRT2 = OFF       // Write Protection bit (Block 2 (004000-005FFFh) not write-protected)
#pragma config WRT3 = OFF       // Write Protection bit (Block 3 (006000-007FFFh) not write-protected)

// CONFIG6H
#pragma config WRTC = OFF       // Configuration Register Write Protection bit (Configuration registers (300000-3000FFh) not write-protected)
#pragma config WRTB = OFF       // Boot Block Write Protection bit (Boot block (000000-0007FFh) not write-protected)
#pragma config WRTD = OFF       // Data EEPROM Write Protection bit (Data EEPROM not write-protected)

// CONFIG7L
#pragma config EBTR0 = OFF      // Table Read Protection bit (Block 0 (000800-001FFFh) not protected from table reads executed in other blocks)
#pragma config EBTR1 = OFF      // Table Read Protection bit (Block 1 (002000-003FFFh) not protected from table reads executed in other blocks)
#pragma config EBTR2 = OFF      // Table Read Protection bit (Block 2 (004000-005FFFh) not protected from table reads executed in other blocks)
#pragma config EBTR3 = OFF      // Table Read Protection bit (Block 3 (006000-007FFFh) not protected from table reads executed in other blocks)

// CONFIG7H
#pragma config EBTRB = OFF      // Boot Block Table Read Protection bit (Boot block (000000-0007FFh) not protected from table reads executed in other blocks)

// #pragma config statements should precede project file includes.
// Use project enums instead of #define for ON and OFF.

#include <xc.h>
#include <string.h>
#define _XTAL_FREQ 20000000



// ===== I2C LCD ADDRESS =====
// Change this based on scanner result
#define LCD_ADDR 0x4E   // (0x27 << 1)
// #define LCD_ADDR 0x7E // (0x3F << 1)

// ===== I2C FUNCTIONS =====
void I2C_Wait()
{
    while((SSPCON2 & 0x1F) || (SSPSTAT & 0x04));
}

void I2C_Start()
{
    I2C_Wait();
    SEN = 1;
}

void I2C_Stop()
{
    I2C_Wait();
    PEN = 1;
}

void I2C_Write(unsigned char data)
{
    I2C_Wait();
    SSPBUF = data;
    while(!SSPSTATbits.BF);
    while(SSPCON2bits.ACKSTAT); // wait for ACK
}

void I2C_Init()
{
    TRISC3 = 1; // SCL
    TRISC4 = 1; // SDA

    SSPSTAT = 0x80;
    SSPCON1 = 0x28;
    SSPADD = 49; // 100kHz @ 20MHz
}

// ===== LCD LOW LEVEL =====
void LCD_SendNibble(unsigned char data)
{
    I2C_Start();
    I2C_Write(LCD_ADDR);

    I2C_Write(data | 0x04); // EN = 1
    __delay_us(1);
    I2C_Write(data & ~0x04); // EN = 0

    I2C_Stop();
}

void LCD_SendByte(unsigned char value, unsigned char mode)
{
    unsigned char high = value & 0xF0;
    unsigned char low  = (value << 4) & 0xF0;

    LCD_SendNibble(high | mode | 0x08); // Backlight ON
    LCD_SendNibble(low  | mode | 0x08);
}

// ===== LCD COMMAND / DATA =====
void LCD_Command(unsigned char cmd)
{
    LCD_SendByte(cmd, 0x00); // RS = 0
    __delay_ms(2);
}

void LCD_Char(unsigned char data)
{
    LCD_SendByte(data, 0x01); // RS = 1
}

// ===== LCD INIT =====
void LCD_Init()
{
    __delay_ms(50);

    LCD_SendNibble(0x30);
    __delay_ms(5);
    LCD_SendNibble(0x30);
    __delay_us(100);
    LCD_SendNibble(0x30);
    LCD_SendNibble(0x20); // 4-bit mode

    LCD_Command(0x28); // 2 line, 5x7
    LCD_Command(0x0C); // display ON
    LCD_Command(0x06); // cursor move
    LCD_Command(0x01); // clear
    __delay_ms(2);
}

// ===== PRINT STRING =====
void LCD_String(const char *str)
{
    while(*str)
        LCD_Char(*str++);
}

// ===== MAIN =====
void main()
{
    ADCON1 = 0x0F; // Digital pins

    I2C_Init();
    LCD_Init();

    LCD_Command(0x82); // First line
    LCD_String("AUTO TRICKS");

//    LCD_Command(0xC0); // Second line
//    LCD_String("I2C_4BIT_MODE");

    while(1);
    
 //////////////////////////////////////////////////////////////////   
    
//LCD_String("HELLO WORLD   ");   
//while(1)
//{
//    //LCD_Command(0x18);  // shift display left
//    LCD_Command(0x1C);  // shift display right
//    __delay_ms(300);     // control speed
//}
    
//////////////////////////////////////////////////////////////////
    
//while(1)
//{
//    // Show on upper line
//    LCD_Command(0x83);  // Line 1
//    LCD_String("HELLO WORLD");
//    
//    LCD_Command(0xC0);  // Clear line 2 (optional)
//    LCD_String("                ");  
//
//    __delay_ms(2000);    // 2 seconds
//
//    // Show on lower line
//    LCD_Command(0x01);  // Clear display
//
//    LCD_Command(0xC0);  // Line 2
//    LCD_String("EMBEDDED PROJECT");
//
//    __delay_ms(2000);    // 2 seconds
//
//    LCD_Command(0x01);  // Clear before repeat
//}
    
//char line1[] = "HELLO WORLD SCROLLING DEMO   ";
//char line2[] = "EMBEDDED SYSTEM PROJECT     ";
//
//int i = 0;
//int j = (int)strlen(line2) - 16;
//
//while(1)
//{
//    // Upper line ? LEFT
//    LCD_Command(0x80);
//    for(int k = 0; k < 16; k++)
//    {
//        LCD_Char(line1[i + k]);
//    }
//
//    // Lower line ? RIGHT
//    LCD_Command(0xC0);
//    for(int k = 0; k < 16; k++)
//    {
//        LCD_Char(line2[j + k]);
//    }
//
//    __delay_ms(300);
//
//    i++;
//    j--;
//
//    if(i >= strlen(line1) - 16) i = 0;
//    if(j <= 0) j = strlen(line2) - 16;
//}
}