#include <mega328p.h>
#include <delay.h>
#include <stdio.h>
#include "uart.h"

// --- CAU HINH THONG SO ---
#define DRY_VALUE 950      
#define WET_VALUE 350      
#define MIN_MOISTURE 60    
#define EMPTY_DISTANCE 5   
#define LCD_ADDR 0x27      
#define BMP280_ADDR 0x76 

// --- CAU HINH CHAN NGOAI VI ---
#define rainDigitalPin ((PIND & (1<<2)) ? 1 : 0)
#define relayPin_ON    PORTD |= (1<<3)
#define relayPin_OFF   PORTD &= ~(1<<3)
#define trigPin_HIGH   PORTD |= (1<<4)
#define trigPin_LOW    PORTD &= ~(1<<4)
#define echoPin        ((PIND & (1<<5)) ? 1 : 0)
#define buzzerPin_ON   PORTD |= (1<<6)
#define buzzerPin_OFF  PORTD &= ~(1<<6)

// CAU HINH CHAN LED BAO NUOC O PORTB
#define redLedPin_ON    PORTB |= (1<<0)
#define redLedPin_OFF   PORTB &= ~(1<<0)
#define greenLedPin_ON  PORTB |= (1<<1)
#define greenLedPin_OFF PORTB &= ~(1<<1)

// --- HAM TOAN HOC ---
int constrain(int x, int a, int b) {
    if(x < a) return a;
    if(x > b) return b;
    return x;
}

// --- CAC HAM TWI (I2C) PHAN CUNG ---
void I2C_Start(void) { TWCR = 0xA4; while (!(TWCR & 0x80)); }
void I2C_Stop(void)  { TWCR = 0x94; delay_us(5); }
void I2C_Send(unsigned char data) { TWDR = data; TWCR = 0x84; while (!(TWCR & 0x80)); }

unsigned char I2C_Read(unsigned char ack) {
    TWCR = 0x84 | (ack ? 0x40 : 0x00); 
    while (!(TWCR & 0x80));
    return TWDR;
}

// --- CAC HAM DIEU KHIEN LCD ---
void lcd_write_nibble(unsigned char data) {
    #asm("cli") 
    I2C_Start();
    I2C_Send(LCD_ADDR << 1);          
    I2C_Send(data | 0x08 | 0x04); delay_us(2);
    I2C_Send((data | 0x08) & ~0x04); delay_us(50);
    I2C_Stop();
    #asm("sei") 
}

void lcd_send_cmd(unsigned char cmd) {
    lcd_write_nibble(cmd & 0xF0);
    lcd_write_nibble((cmd << 4) & 0xF0);
}

void lcd_send_data(unsigned char data) {
    lcd_write_nibble((data & 0xF0) | 0x01); 
    lcd_write_nibble(((data << 4) & 0xF0) | 0x01); 
}

void lcd_init_i2c(void) {
    delay_ms(50);
    lcd_write_nibble(0x30); delay_ms(5);
    lcd_write_nibble(0x30); delay_us(150);
    lcd_write_nibble(0x30); delay_us(150);
    lcd_write_nibble(0x20); delay_us(150);
    lcd_send_cmd(0x28); 
    lcd_send_cmd(0x0C); 
    lcd_send_cmd(0x06); 
    lcd_send_cmd(0x01); 
    delay_ms(2);
}

void lcd_gotoxy(unsigned char col, unsigned char row) {
    unsigned char row_offsets[] = {0x00, 0x40};
    lcd_send_cmd(0x80 | (col + row_offsets[row]));
}

void lcd_puts_ram(char *str) {
    while (*str) {
        lcd_send_data(*str++);
    }
}

// --- CAC HAM THU THAP NHIET DO BMP280 ---
unsigned int dig_T1;
int dig_T2, dig_T3;

void bmp280_write_reg(unsigned char reg, unsigned char value) {
    I2C_Start();
    I2C_Send(BMP280_ADDR << 1);
    I2C_Send(reg);
    I2C_Send(value);
    I2C_Stop();
}

void bmp280_init(void) {
    I2C_Start();
    I2C_Send(BMP280_ADDR << 1);
    I2C_Send(0x88);
    I2C_Start(); 
    I2C_Send((BMP280_ADDR << 1) | 1); 
    dig_T1 = I2C_Read(1) | (I2C_Read(1) << 8);
    dig_T2 = I2C_Read(1) | (I2C_Read(1) << 8);
    dig_T3 = I2C_Read(1) | (I2C_Read(0) << 8); 
    I2C_Stop();

    bmp280_write_reg(0xF4, 0x23); 
}

int bmp280_get_temp(void) {
    long adc_T, var1, var2, t_fine, T;
    unsigned long msb, lsb, xlsb;

    I2C_Start();
    I2C_Send(BMP280_ADDR << 1);
    I2C_Send(0xFA);
    I2C_Start();
    I2C_Send((BMP280_ADDR << 1) | 1);
    msb = I2C_Read(1);
    lsb = I2C_Read(1);
    xlsb = I2C_Read(0);
    I2C_Stop();

    adc_T = (msb << 12) | (lsb << 4) | (xlsb >> 4);

    var1 = ((((adc_T >> 3) - ((long)dig_T1 << 1))) * ((long)dig_T2)) >> 11;
    var2 = (((((adc_T >> 4) - ((long)dig_T1)) * ((adc_T >> 4) - ((long)dig_T1))) >> 12) * ((long)dig_T3)) >> 14;
    t_fine = var1 + var2;
    T = (t_fine * 5 + 128) >> 8;

    return (int)(T / 100); 
}

// --- KHOI TAO ADC NOI SU DUNG MA HEX ---
void ADC_QuickInit(void) {
    ADMUX = 0x40;  
    ADCSRA = 0x87; 
}

unsigned int ADC_QuickRead(void) {
    ADCSRA |= 0x40; 
    while (ADCSRA & 0x40); 
    return ADCW;
}

// --- DEM THOI GIAN MILLIS ---
volatile unsigned long timer0_millis = 0;
interrupt [TIM0_COMPA] void timer0_compa_isr(void) { timer0_millis++; }
unsigned long millis(void) { unsigned long m; #asm("cli") m = timer0_millis; #asm("sei") return m; }

// --- DOC CAM BIEN SIEU AM GOC ---
int get_ultrasonic_distance_raw(void) {
    unsigned int tcnt_val;
    unsigned long echo_time;
    trigPin_LOW; delay_us(2);
    trigPin_HIGH; delay_us(10);
    trigPin_LOW;

    TCCR1A = 0x00; TCNT1H = 0; TCNT1L = 0; TCCR1B = 0x02; 

    while(echoPin == 0) {
        tcnt_val = TCNT1L; tcnt_val |= (TCNT1H << 8);
        if (tcnt_val > 40000) { TCCR1B = 0; return 0; } 
    }

    TCNT1H = 0; TCNT1L = 0; 
    while(echoPin == 1) {
        tcnt_val = TCNT1L; tcnt_val |= (TCNT1H << 8);
        if (tcnt_val > 40000) { TCCR1B = 0; return 0; }
    }

    TCCR1B = 0; 
    tcnt_val = TCNT1L; tcnt_val |= (TCNT1H << 8);
    echo_time = tcnt_val / 2; 
    
    return echo_time / 58; 
}

// --- HAM LOC TRUNG VI CHO SIEU AM ---
int get_ultrasonic_distance(void) {
    int samples[5];
    int i, j, temp;

    for(i = 0; i < 5; i++) {
        samples[i] = get_ultrasonic_distance_raw();
        delay_ms(10); 
    }

    for(i = 0; i < 4; i++) {
        for(j = i + 1; j < 5; j++) {
            if(samples[i] > samples[j]) {
                temp = samples[i];
                samples[i] = samples[j];
                samples[j] = temp;
            }
        }
    }
    return samples[2];
}

void main(void) {
    unsigned long currentMillis, lastBTTime = 0;
    unsigned char isWatering = 0;
    int distance, soilRaw, moisturePercent, rainVal, tempC;
    
    char uart_buffer[45];
    char lcd_buffer[20]; 

    // --- KHOI TAO CHAN IO ---
    DDRD = (1<<1) | (1<<3) | (1<<4) | (1<<6); 
    PORTD = (1<<2) | (1<<5);         
    
    DDRB |= (1<<0) | (1<<1);
    
    relayPin_OFF; buzzerPin_OFF;
    redLedPin_OFF; greenLedPin_OFF;

    // Khoi tao ngat Timer0 cho ham Millis()
    TCCR0A=0x02; TCCR0B=0x03; OCR0A=0xF9; TIMSK0=0x02;
    
    // Khoi tao TWI (I2C)
    TWSR = 0x00; TWBR = 72; TWCR = 0x04; 
    uart_init(9600); 
    ADC_QuickInit();
    #asm("sei") 
    
    lcd_init_i2c();
    delay_ms(100);
    
    bmp280_init(); 
    delay_ms(50);

    while (1) {
        currentMillis = millis();
        distance = get_ultrasonic_distance();
        tempC = bmp280_get_temp();
        
        // LOGIC CANH BAO NUOC BE
        if (distance > EMPTY_DISTANCE || distance == 0) {
            buzzerPin_ON; redLedPin_ON; greenLedPin_OFF;
        } else {
            buzzerPin_OFF; redLedPin_OFF; greenLedPin_ON;
        }

        soilRaw = ADC_QuickRead(); 
        rainVal = rainDigitalPin;

        moisturePercent = constrain((long)(DRY_VALUE - soilRaw) * 100L / (DRY_VALUE - WET_VALUE), 0, 100);

        // --- [DA CAP NHAT] LOGIC DIEU KHIEN BOM THEO THOI GIAN THUC ---
        if (isWatering) {
            // Neu dang bom ma dat da du am, hoac troi mua, hoac be can nuoc -> NGAT BOM NGAY
            if (moisturePercent >= MIN_MOISTURE || rainVal == 0 || distance > EMPTY_DISTANCE || distance == 0) {
                relayPin_OFF; 
                isWatering = 0; 
            }
        } 
        else {
            // Neu dang tat bom ma dat kho, troi khong mua, be con nuoc -> KHAN CAP BAT BOM
            if (moisturePercent < MIN_MOISTURE && rainVal != 0 && distance <= EMPTY_DISTANCE && distance > 0) {
                relayPin_ON; 
                isWatering = 1; 
            }
        }

        // --- IN LEN LCD ---
        if (rainVal == 0) {
            sprintf(lcd_buffer, "A:%02d%% T:%02dC MUA ", moisturePercent, tempC);
        } else {
            sprintf(lcd_buffer, "A:%02d%% T:%02dC NANG", moisturePercent, tempC);
        }
        lcd_gotoxy(0, 0);
        lcd_puts_ram(lcd_buffer);
        
        if (distance > EMPTY_DISTANCE || distance == 0) {
            sprintf(lcd_buffer, "D:%02dcm BE CAN   ", distance);
        } else if (isWatering) {
            sprintf(lcd_buffer, "D:%02dcm BOM:TUOI ", distance);
        } else {
            sprintf(lcd_buffer, "D:%02dcm BOM:OFF  ", distance);
        }
        lcd_gotoxy(0, 1);
        lcd_puts_ram(lcd_buffer);

        // GUI BLUETOOTH DUNG THU VIEN UART.H 
        if (currentMillis - lastBTTime >= 2000) {
            lastBTTime = currentMillis;
            
            sprintf(uart_buffer, "Am:%d%% | Nhiet do:%dC | ", moisturePercent, tempC);
            uart_putstring(uart_buffer);
            
            if (rainVal == 0) uart_putstring("Mua:Co | ");
            else uart_putstring("Mua:Khong | ");
            
            if (distance > EMPTY_DISTANCE || distance == 0) uart_putstring("Nuoc:CAN | ");
            else uart_putstring("Nuoc:OK | ");
            
            if (isWatering) uart_putstring("Bom:ON \n");
            else uart_putstring("Bom:OFF\n");
        }
        
        delay_ms(100); 
    }
}