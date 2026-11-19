
#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <avr/io.h>
#include <stdint.h>
#include <string.h>
#include "lib/ST7735.h"
#include "lib/LCD_GFX.h"

// SRS-04 screen update test
// PD7 = timing marker for Saleae
#define TEST_PIN PD7

// Display one simulated system state
static void update_screen(uint8_t state)
{
    char mode[]  = "MODE: HEATING  ";
    char target[] = "TARGET: 50 C";
    char fault[] = "FAULT: NONE      ";
    char temp[]  = "SIM T: 38 C";

    uint8_t target_temp = 50;
    uint8_t sim_temp = 38;
    uint16_t status_color = GREEN;

    if (state == 1) {
        strcpy(mode, "MODE: HOLD     ");
        target_temp = 55;
        sim_temp = 55;
    }
    else if (state == 2) {
        strcpy(mode, "MODE: FAULT    ");
        strcpy(fault, "FAULT: OVERHEAT  ");
        target_temp = 55;
        sim_temp = 75;
        status_color = RED;
    }

    // Convert numeric values to ASCII
    target[8] = '0' + target_temp / 10;
    target[9] = '0' + target_temp % 10;

    temp[7] = '0' + sim_temp / 10;
    temp[8] = '0' + sim_temp % 10;

    // Update only changing information
    LCD_drawString(4, 24, mode, WHITE, BLACK);
    LCD_drawString(4, 39, target, WHITE, BLACK);
    LCD_drawString(4, 54, fault, status_color, BLACK);
    LCD_drawString(4, 69, temp, YELLOW, BLACK);

    // Clear only the expression region
    LCD_drawBlock(59, 87, 101, 117, BLACK);

    if (state == 2) {
        // Fault: X eyes and sad mouth
        LCD_drawLine(68, 92, 76, 100, RED);
        LCD_drawLine(76, 92, 68, 100, RED);

        LCD_drawLine(88, 92, 96, 100, RED);
        LCD_drawLine(96, 92, 88, 100, RED);

        LCD_drawLine(68, 113, 82, 106, RED);
        LCD_drawLine(82, 106, 96, 113, RED);
    }
    else {
        // Normal eyes
        LCD_drawCircle(72, 96, 3, WHITE);
        LCD_drawCircle(92, 96, 3, WHITE);

        if (state == 0) {
            // Heating: happy face
            LCD_drawLine(68, 106, 75, 112, GREEN);
            LCD_drawLine(75, 112, 89, 112, GREEN);
            LCD_drawLine(89, 112, 96, 106, GREEN);
        }
        else {
            // Hold: neutral expression
            LCD_drawLine(70, 110, 94, 110, CYAN);
        }
    }
}

int main(void)
{
    // Timing marker output
    DDRD |= (1 << TEST_PIN);
    PORTD &= ~(1 << TEST_PIN);

    // Initialize TFT
    lcd_init();
    LCD_brightness(200);
    LCD_setScreen(BLACK);

    // Static header
    LCD_drawString(4, 5, "THERMOPAL SRS-04",
                   CYAN, BLACK);
    LCD_drawLine(0, 17, 159, 17, WHITE);

    uint8_t state = 0;

    while (1) {
        // Start timing the screen update
        PORTD |= (1 << TEST_PIN);

        update_screen(state);

        // Screen commands completed
        PORTD &= ~(1 << TEST_PIN);

        // Hold this state for 2 seconds
        Delay_ms(2000);

        // HEATING -> HOLD -> FAULT
        state++;
        if (state >= 3) {
            state = 0;
        }
    }
}
