#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "Adafruit_ST7735_Macros.h"
#include "stm32h5xx.h"
#include "Adafruit_ST7735_API.h"
#include "Adafruit_TFTShield18_API.h"
#include "stm32h5xx_hal_rng.h"
#include "buzzer.h"
#include "game.h"

typedef struct
{
    uint32_t x;
    uint32_t y;
} Vector;

#define NUM_BUTTONS 4
#define GREEN_FLAG 1
#define BLUE_FLAG (1 << 1)
#define RED_FLAG (1 << 2)
#define YELLOW_FLAG (1 << 3)

#define GREEN_BUTTON_PORT GPIOA
#define GREEN_BUTTON_MODE GPIO_MODER_MODE6
#define GREEN_BUTTON_PUPD GPIO_PUPDR_PUPD6
#define GREEN_BUTTON_MODE_0 GPIO_MODER_MODE6_0
#define GREEN_BUTTON_MODE_1 GPIO_MODER_MODE6_1
#define GREEN_BUTTON_PUPD_0 GPIO_PUPDR_PUPD6_0
#define GREEN_BUTTON_PUPD_1 GPIO_PUPDR_PUPD6_1
#define GREEN_BUTTON_INPUT GPIO_IDR_ID6

#define BLUE_BUTTON_PORT GPIOA
#define BLUE_BUTTON_MODE GPIO_MODER_MODE7
#define BLUE_BUTTON_PUPD GPIO_PUPDR_PUPD7
#define BLUE_BUTTON_MODE_0 GPIO_MODER_MODE7_0
#define BLUE_BUTTON_MODE_1 GPIO_MODER_MODE7_1
#define BLUE_BUTTON_PUPD_0 GPIO_PUPDR_PUPD7_0
#define BLUE_BUTTON_PUPD_1 GPIO_PUPDR_PUPD7_1
#define BLUE_BUTTON_INPUT GPIO_IDR_ID7

#define RED_BUTTON_PORT GPIOB
#define RED_BUTTON_MODE GPIO_MODER_MODE10
#define RED_BUTTON_PUPD GPIO_PUPDR_PUPD10
#define RED_BUTTON_MODE_0 GPIO_MODER_MODE10_0
#define RED_BUTTON_MODE_1 GPIO_MODER_MODE10_1
#define RED_BUTTON_PUPD_0 GPIO_PUPDR_PUPD10_0
#define RED_BUTTON_PUPD_1 GPIO_PUPDR_PUPD10_1
#define RED_BUTTON_INPUT GPIO_IDR_ID10

#define YELLOW_BUTTON_PORT GPIOC
#define YELLOW_BUTTON_MODE GPIO_MODER_MODE6
#define YELLOW_BUTTON_PUPD GPIO_PUPDR_PUPD6
#define YELLOW_BUTTON_MODE_0 GPIO_MODER_MODE6_0
#define YELLOW_BUTTON_MODE_1 GPIO_MODER_MODE6_1
#define YELLOW_BUTTON_PUPD_0 GPIO_PUPDR_PUPD6_0
#define YELLOW_BUTTON_PUPD_1 GPIO_PUPDR_PUPD6_1
#define YELLOW_BUTTON_INPUT GPIO_IDR_ID6

#define TIMER_PSC 31
#define TIMER_ARR 999

// all of these are in pixels
#define BRICK_WIDTH 25
#define BRICK_HEIGHT 10
#define PADDLE_WIDTH 50
#define PADDLE_HEIGHT 5
#define BALL_SIZE 10 // its a square so height = width = size

#define BALL_INIT_POSITION ((Position) {.x = Display_width() / 2 - BALL_SIZE / 2, .y = Display_height() / 2 - BALL_SIZE / 2}) // What does this mean?
#define PADDLE_INIT_POSITION (Display_width() / 2 - PADDLE_WIDTH / 2)

#define NUM_LEVELS 2

// all of these are in ms
#define TIMER_PERIOD 1
volatile uint32_t game_clock = 0;

volatile uint32_t adc_val = 0;

uint8_t get_button_input(void)
{
    uint8_t r = 0;                                              // telling STM to read inputs at and what each input would mean 
    if (GREEN_BUTTON_PORT->IDR & GREEN_BUTTON_INPUT)
    {
        r |= GREEN_FLAG;
    }
    if (BLUE_BUTTON_PORT->IDR & BLUE_BUTTON_INPUT)
    {
        r |= BLUE_FLAG;
    }
    if (RED_BUTTON_PORT->IDR & RED_BUTTON_INPUT)
    {
        r |= RED_FLAG;
    }
    if (YELLOW_BUTTON_PORT->IDR & YELLOW_BUTTON_INPUT)
    {
        r |= YELLOW_FLAG;
    }
    return r;
}

void start_timer(void)
{
    // enable TIM2's clock (|= : other APB1 peripherals are already on)
    RCC->APB1LENR |= RCC_APB1LENR_TIM2EN;

    TIM2->PSC  = TIMER_PSC;
    TIM2->ARR  = TIMER_ARR;
    TIM2->EGR  = TIM_EGR_UG;      // load PSC now (also sets UIF:
                                  // the first interrupt arrives right away)
    TIM2->DIER = TIM_DIER_UIE;    // update interrupt enabled
    NVIC_EnableIRQ(TIM2_IRQn);    // TIM2's interrupt line enabled in the NVIC
    TIM2->CR1  = TIM_CR1_CEN;     // start counting
}

void stop_timer(void)
{
    TIM2->CR1 &= ~TIM_CR1_CEN;    // stop counting
    NVIC_DisableIRQ(TIM2_IRQn);
}

// The name must match the vector table in startup_stm32h533xx.s exactly.
void TIM2_IRQHandler(void)
{
    TIM2->SR &= ~TIM_SR_UIF;       // clear the update flag: write 0, don't modify
    game_clock++;
}

void game_init(void)
{
    BLUE_BUTTON_PORT->MODER &= ~BLUE_BUTTON_MODE;
    BLUE_BUTTON_PORT->PUPDR &= ~BLUE_BUTTON_PUPD;
    BLUE_BUTTON_PORT->PUPDR |= BLUE_BUTTON_PUPD_1;
    GREEN_BUTTON_PORT->MODER &= ~GREEN_BUTTON_MODE;
    GREEN_BUTTON_PORT->PUPDR &= ~GREEN_BUTTON_PUPD;
    GREEN_BUTTON_PORT->PUPDR |= GREEN_BUTTON_PUPD_1;
    RED_BUTTON_PORT->MODER &= ~RED_BUTTON_MODE;
    RED_BUTTON_PORT->PUPDR &= ~RED_BUTTON_PUPD;
    RED_BUTTON_PORT->PUPDR |= RED_BUTTON_PUPD_1;
    YELLOW_BUTTON_PORT->MODER &= ~YELLOW_BUTTON_MODE;
    YELLOW_BUTTON_PORT->PUPDR &= ~YELLOW_BUTTON_PUPD;
    YELLOW_BUTTON_PORT->PUPDR |= YELLOW_BUTTON_PUPD_1;
}

Vector* init_level_one(void)                                            // memory allocation for space in program but I don't understand each line in loop;
{
    Vector* r = malloc(sizeof(Vector) * 16);
    if (r != NULL)
    {
        for (int i = 0; i < 4; i++)
        {
            for (int j = 0; j < 4; j++)
            {
                r[i * 4 + j].x = Display_width() / 2 + ((j - 2) * BRICK_WIDTH);
                r[i * 4 + j].y = i * BRICK_HEIGHT;
            }
        }
    }
    return r;
}

Vector* init_level_two(void)
{
    Vector* r = malloc(sizeof(Vector) * 12);
    if (r != NULL)  // is this suposed to be r !== NULL?
    {
        for (int i = 0; i < 6; i++)
        {
            r[i].x = Display_width() / 2 + ((j - 3) * BRICK_WIDTH);
            r[i].y = 0;
        }
        for (int i = 0; i < 4; i++)
        {
            r[i].x = Display_width() / 2 + ((j - 2) * BRICK_WIDTH);
            r[i].y = BRICK_HEIGHT;
        }
        for (int i = 0; i < 2; i++)
        {
            r[i].x = Display_width() / 2 + ((j - 1) * BRICK_WIDTH);
            r[i].y = BRICK_HEIGHT * 2;
        }
    }
    return r;
}

void print_level_select(uint8_t current_selection)
{
    Display_fillScreen(ST7735_BLACK);
    Display_setCursor(0, 0);
    Display_print("Select Level");
    Display_setCursor(0,1);
    Display_print("Level One");
    Display_setCursor(0,2);
    Display_print("Level Two");
    switch (current_selection)
    {
        case 1:
        {
            Display_setCursor(0,1);
            Display_print("Level One <-");
            break;
        }
        case 2:
        {
            Display_setCursor(0,2);
            Display_print("Level Two <-");
            break;
        }
    }
}

uint8_t do_level_select(uint8_t last_button_state, Vector* (**level_init)(void))
{
    uint8_t current_selection = 1;
    print_level_select(current_selection);
    while (1)
    {
        uint8_t button_state = get_button_input();                  //buttonsate = get_button_input? why is get button needed?
        if (button_state & YELLOW_FLAG)                             
        {
            switch (current_selection)
            {
                case 1:
                {
                    *level_init = init_level_one;
                    break;
                }
                case 2:
                {
                    *level_init = init_level_two;
                    break;
                }
            }
        }
        else if (button_state & BLUE_FLAG)
        {
            if (current_selection < NUM_LEVELS - 1) // let's say there's 5 levels; if on lvl 4 or lower 
            {
                current_selection++;                 // auto increase level after pressing blue flag  
                print_home(current_selection);       // print current level 
            }
        }
        else if (button_state & RED_FLAG)           
        {
            if (current_selection > 0)
            {
                current_selection--;                // unary operator; decreases level if selecting red button pressed
                print_home(current_selection);
            }
        }
        else if (button_state & GREEN_FLAG)
        {
            return button_state;                //this button does nothing?
        }
        last_button_state = button_state;       // why is this statement needed?
    }
}

#define SELECTION_LEVEL_SELECT 0
#define SELECTION_DIFFICULTY_SELECT 1
#define SELECTION_PLAY 2
#define NUM_SELECTIONS 3                // each button prompts a diff.f eature of the game to mod

void print_home(uint8_t current_selection)   // what does this mean?
{
    Display_fillScreen(ST7735_BLACK);
    Display_setCursor(0, 0);                                    
    Display_print("Brick Breaker");                     
    Display_setCursor(0,1);                         // one of the buttons responsible for correspinting dispaly print
    Display_print("Select Level");
    Display_setCursor(0,2);
    Display_print("Select Difficulty");
    Display_setCursor(0,3);
    Display_print("Play");
    switch (current_selection)
    {
        case SELECTION_LEVEL_SELECT:
        {
            Display_setCursor(0,1);
            Display_print("Select Level <-");
            break;
        }
        case SELECTION_DIFFICULTY_SELECT:
        {
            Display_setCursor(0,2);
            Display_print("Select Difficulty <-");
            break;
        }
        case SELECTION_PLAY:
        {
            Display_setCursor(0,3);
            Display_print("Play <-");
            break;
        }
    }
}

void game_execute(void)
{
    uint8_t last_button_state = 0;
    uint8_t current_selection = 0;
    Vector* (*level_init)(void) = init_level_one;      // what does this mean?
    uint8_t difficulty = 0xFF / 2;
    print_home(current_selection);
    while (1)
    {
        uint8_t button_state = get_button_input();
        if (button_state != last_button_state)
        {
            if (button_state & YELLOW_FLAG)    // not sure if I fully undertand this statement is this sayign that the lellow button can handle all cases nested
            {
                switch (current_selection)
                {
                    case SELECTION_LEVEL_SELECT:
                    {
                        last_button_state = do_level_select(button_state, &level_init);
                        break;
                    }
                    case SELECTION_DIFFICULTY_SELECT:
                    {
                        last_button_state = do_difficulty_select(button_state, &difficulty);
                        break;
                    }
                    case SELECTION_PLAY:
                    {
                        last_button_state = do_play(button_state, level_init, difficulty);
                        break;
                    }
                }
            }
            else if (button_state & BLUE_FLAG)
            {
                if (current_selection < NUM_SELECTIONS - 1)   // *what is num slections?
                {
                    current_selection++;
                    print_home(current_selection);
                }
                last_button_state = button_state;
            }
            else if (button_state & RED_FLAG)
            {
                if (current_selection > 0)
                {
                    current_selection--;
                    print_home(current_selection);
                }
                last_button_state = button_state;
            }
        }
        else
        {
            last_button_state = button_state;
        }
    }
}
