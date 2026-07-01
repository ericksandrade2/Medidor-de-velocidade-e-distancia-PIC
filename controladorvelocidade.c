/*
 * Velocímetro e Odômetro para PIC16F877A
 * Modificado para roda com 4cm de raio.
 */

#define _XTAL_FREQ 10000000

// Pinos do LCD
#define RS RD2
#define EN RD3
#define D4 RD4
#define D5 RD5
#define D6 RD6
#define D7 RD7

// Pino do sensor de giro
#define D0 RB0

#include <xc.h>

// Configuração do PIC (Fuses)
#pragma config FOSC = HS        // Cristal de alta velocidade
#pragma config WDTE = OFF       // Desliga o Watchdog Timer
#pragma config PWRTE = ON       // Liga o temporizador de inicialização
#pragma config BOREN = ON       // Liga o reset por queda de tensão
#pragma config LVP = OFF        // Desliga gravação em baixa tensão
#pragma config CPD = OFF        // Desliga proteção da EEPROM
#pragma config WRT = OFF        // Desliga proteção de escrita
#pragma config CP = OFF         // Desliga proteção de código

// Variáveis de tempo e velocidade
int speed = 0;
int milli_sec = 0;
int rpm = 0;

// Variáveis para quebrar os números no display
int c1, c2, c3;
int d1, d2, d3;

// Variáveis da distância
float distance = 0.0;    // Guarda o valor quebrado (ex: 1.25 metros)
int d_inteiro = 0;       // Guarda o valor inteiro (ex: 1 metro) para o LCD

// ----- Funções do LCD -----

void Lcd_SetBit(char data_bit) 
{
    if(data_bit & 1) D4 = 1; else D4 = 0;
    if(data_bit & 2) D5 = 1; else D5 = 0;
    if(data_bit & 4) D6 = 1; else D6 = 0;
    if(data_bit & 8) D7 = 1; else D7 = 0;
}

void Lcd_Cmd(char a)
{
    RS = 0;            
    Lcd_SetBit(a); 
    EN  = 1;          
    __delay_ms(4);
    EN  = 0;         
}

void Lcd_Clear()
{
    Lcd_Cmd(0); 
    Lcd_Cmd(1); 
}

void Lcd_Set_Cursor(char a, char b)
{
    char temp, z, y;
    if(a == 1)
    {
        temp = 0x80 + b - 1; 
        z = temp >> 4; 
        y = temp & 0x0F; 
        Lcd_Cmd(z); 
        Lcd_Cmd(y); 
    }
    else if(a == 2)
    {
        temp = 0xC0 + b - 1;
        z = temp >> 4; 
        y = temp & 0x0F; 
        Lcd_Cmd(z); 
        Lcd_Cmd(y); 
    }
}

void Lcd_Start()
{
    Lcd_SetBit(0x00);
    for(int i = 1065244; i <= 0; i--) NOP();  
    Lcd_Cmd(0x03);
    __delay_ms(5);
    Lcd_Cmd(0x03);
    __delay_ms(11);
    Lcd_Cmd(0x03); 
    Lcd_Cmd(0x02); 
    Lcd_Cmd(0x02); 
    Lcd_Cmd(0x08); 
    Lcd_Cmd(0x00); 
    Lcd_Cmd(0x0C); 
    Lcd_Cmd(0x00); 
    Lcd_Cmd(0x06);
}

void Lcd_Print_Char(char data)  
{
    char Lower_Nibble, Upper_Nibble;
    Lower_Nibble = data & 0x0F;
    Upper_Nibble = data & 0xF0;
    RS = 1;             
    Lcd_SetBit(Upper_Nibble >> 4);             
    EN = 1;
    for(int i = 2130483; i <= 0; i--) NOP(); 
    EN = 0;
    Lcd_SetBit(Lower_Nibble); 
    EN = 1;
    for(int i = 2130483; i <= 0; i--) NOP();
    EN = 0;
}

void Lcd_Print_String(char *a)
{
    int i;
    for(i = 0; a[i] != '\0'; i++)
        Lcd_Print_Char(a[i]);  
}

// ----- Fim das Funções do LCD -----


// ----- Interrupção -----
void interrupt speed_isr()
{
    // Conta os milissegundos usando o estouro do Timer0
    if(TMR0IF == 1) 
    {  
        TMR0IF = 0;       
        milli_sec++;
    } 
    
    // Calcula velocidade e distância quando a roda dá 1 volta (pino RB0 acionado)
    if (INTF == 1)
    {
        rpm = (1000 / milli_sec) * 60;
        speed = rpm * 0.0075; // Fator de velocidade para roda de 4cm
        
        INTF = 0;          
        milli_sec = 0;  
        
        distance = distance + 0.1256; // Soma a circunferência exata da roda
    }
}

// ----- Programa Principal -----
int main()
{
    TRISD = 0x00; // Define o PORTD como saída para o LCD
    TRISB0 = 1;   // Define o RB0 como entrada para o sensor
    
    OPTION_REG = 0b00000101;  // Configura Timer0 e liga resistores Pull-Up
    TMR0 = 100;       
    
    // Liga as chaves de interrupção
    TMR0IE = 1;       
    GIE = 1;          
    PEIE = 1;         
    INTE = 1;         
    
    Lcd_Start();
    
    while(1)
    { 
        // Quebra a velocidade para exibir no LCD
        c1 = (speed / 100) % 10;
        c2 = (speed / 10) % 10;
        c3 = (speed / 1) % 10;
        
        // Remove a parte decimal para extrair as dezenas e centenas da distância
        d_inteiro = (int)distance; 
        
        // Quebra a distância (agora inteira) para exibir no LCD
        d1 = (d_inteiro / 100) % 10;
        d2 = (d_inteiro / 10) % 10;
        d3 = (d_inteiro / 1) % 10;
        
        // Zera a velocidade se a roda ficar parada por mais de 1 segundo
        if (milli_sec > 1000)
        {
            speed = 0;
        }
        
        // Tela Linha 1
        Lcd_Set_Cursor(1,1);
        Lcd_Print_String("Vel(km/hr): ");
        Lcd_Print_Char(c1 + '0');
        Lcd_Print_Char(c2 + '0');
        Lcd_Print_Char(c3 + '0');
        
        // Tela Linha 2
        Lcd_Set_Cursor(2,1);
        Lcd_Print_String("Dist(m): ");
        Lcd_Print_Char(d1 + '0');
        Lcd_Print_Char(d2 + '0');
        Lcd_Print_Char(d3 + '0');
    }
    return 0;
}
