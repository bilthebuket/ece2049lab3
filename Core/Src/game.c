#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include "Adafruit_ST7735_Macros.h"
#include "stm32h5xx.h"
#include "Adafruit_ST7735_API.h"
#include "Adafruit_TFTShield18_API.h"
#include "stm32h5xx_hal_adc.h"
#include "stm32h5xx_hal_rcc.h"
#include "stm32h5xx_hal_rng.h"
#include "game.h"

typedef struct
{
    int32_t x;
    int32_t y;
} Vector;

#define BRICK_NORMAL 0
#define BRICK_MULTIBALL 1
#define BRICK_EXTRA_LIFE 2
#define BRICK_BIGGER_PADDLE 3
#define BRICK_SMALLER_PADDLE 4
#define BRICK_NUM_SPECIAL_TYPES 4

typedef struct
{
    Vector pos;
    uint8_t type;
} Brick;

#define NUM_BUTTONS 4
#define GREEN_FLAG 1
#define BLUE_FLAG (1 << 1)
#define RED_FLAG (1 << 2)
#define YELLOW_FLAG (1 << 3)

#define POTENTIOMETER_PORT GPIOA
#define POTENTIOMETER_PIN GPIO_PIN_0
#define POTENTIOMETER_CHANNEL ADC_CHANNEL_0
#define ADC_NUM_CODES 4096

ADC_HandleTypeDef hadc1;
bool adc1_init(void)
{
    RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADCDAC;
    PeriphClkInit.AdcDacClockSelection = RCC_ADCDACCLKSOURCE_SYSCLK;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
    {
        return false;
    }

    ADC_ChannelConfTypeDef sConfig = {0};

    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = POTENTIOMETER_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(POTENTIOMETER_PORT, &GPIO_InitStruct);


    __HAL_RCC_ADC_CLK_ENABLE();
    hadc1.Instance = ADC1;
    hadc1.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV1;
    hadc1.Init.Resolution = ADC_RESOLUTION_12B;
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
    hadc1.Init.NbrOfConversion = 1;
    hadc1.Init.ContinuousConvMode = DISABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
    hadc1.Init.DMAContinuousRequests = DISABLE;
    hadc1.Init.OversamplingMode = DISABLE;
    if (HAL_ADC_Init(&hadc1) != HAL_OK)
    {
        return false;
    }
    if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED) != HAL_OK)
    {
        return false;
    }

    sConfig.Channel = POTENTIOMETER_CHANNEL;
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_47CYCLES_5;
    sConfig.SingleDiff = ADC_SINGLE_ENDED;
    sConfig.OffsetNumber = ADC_OFFSET_NONE;
    sConfig.Offset = 0;
    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
    {
        return false;
    }

    return true;
}

uint32_t adc_read(void)
{
    uint32_t adc_value = 0;

    if (HAL_ADC_Start(&hadc1) != HAL_OK)
    {
        return 0;
    }

    /* Wait for conversion */
    if (HAL_ADC_PollForConversion(&hadc1, 100) == HAL_OK)
    {
        adc_value = HAL_ADC_GetValue(&hadc1);
    }
    else
    {
        return 0;
    }

    if (HAL_ADC_Stop(&hadc1) != HAL_OK)
    {
        return 0;
    }

    return adc_value;
}

#define GREEN_BUTTON_PORT GPIOA
#define GREEN_BUTTON_MODE GPIO_MODER_MODE6
#define GREEN_BUTTON_PUPD GPIO_PUPDR_PUPD6
#define GREEN_BUTTON_MODE_0 GPIO_MODER_MODE6_0
#define GREEN_BUTTON_MODE_1 GPIO_MODER_MODE6_1
#define GREEN_BUTTON_PUPD_0 GPIO_PUPDR_PUPD6_0
#define GREEN_BUTTON_PUPD_1 GPIO_PUPDR_PUPD6_1
#define GREEN_BUTTON_INPUT GPIO_IDR_ID6

#define GREEN_BUTTON_EXTI EXTI
#define GREEN_BUTTON_EXTI_LINE (1U << 6)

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

#define BLUE_LED_PORT GPIOC
#define BLUE_LED_MODE GPIO_MODER_MODE10
#define BLUE_LED_PUPD GPIO_PUPDR_PUPD10
#define BLUE_LED_MODE_0 GPIO_MODER_MODE10_0
#define BLUE_LED_MODE_1 GPIO_MODER_MODE10_1
#define BLUE_LED_PUPD_0 GPIO_PUPDR_PUPD10_0
#define BLUE_LED_PUPD_1 GPIO_PUPDR_PUPD10_1
#define BLUE_LED_OUTPUT GPIO_ODR_OD10

#define RED_LED_PORT GPIOC
#define RED_LED_MODE GPIO_MODER_MODE12
#define RED_LED_PUPD GPIO_PUPDR_PUPD12
#define RED_LED_MODE_0 GPIO_MODER_MODE12_0
#define RED_LED_MODE_1 GPIO_MODER_MODE12_1
#define RED_LED_PUPD_0 GPIO_PUPDR_PUPD12_0
#define RED_LED_PUPD_1 GPIO_PUPDR_PUPD12_1
#define RED_LED_OUTPUT GPIO_ODR_OD12

#define YELLOW_LED_PORT GPIOD
#define YELLOW_LED_MODE GPIO_MODER_MODE2
#define YELLOW_LED_PUPD GPIO_PUPDR_PUPD2
#define YELLOW_LED_MODE_0 GPIO_MODER_MODE2_0
#define YELLOW_LED_MODE_1 GPIO_MODER_MODE2_1
#define YELLOW_LED_PUPD_0 GPIO_PUPDR_PUPD2_0
#define YELLOW_LED_PUPD_1 GPIO_PUPDR_PUPD2_1
#define YELLOW_LED_OUTPUT GPIO_ODR_OD2

#define TIMER_PSC 31
#define TIMER_ARR 999

// all of these are in pixels
#define BRICK_WIDTH 25
#define BRICK_HEIGHT 10
#define PADDLE_START_WIDTH 50
#define PADDLE_INCREMENT 25
#define PADDLE_HEIGHT 5
#define BALL_SIZE 10 // its a square so height = width = size

#define NUM_LEVELS 3
#define MAX_DIFFICULTY 0x40

// in ms
volatile uint32_t game_clock = 0;

volatile uint32_t adc_val = 0;
volatile bool quit = false;
RNG_HandleTypeDef* hrng_ptr;
int16_t LINE_HEIGHT = 0;
int16_t ARROW_WIDTH = 0;

uint8_t get_button_input(void)
{
    uint8_t r = 0;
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

void update_leds(uint8_t lives)
{
    BLUE_LED_PORT->ODR &= ~BLUE_LED_OUTPUT;
    RED_LED_PORT->ODR &= ~RED_LED_OUTPUT;
    YELLOW_LED_PORT->ODR &= ~YELLOW_LED_OUTPUT;

    if (lives > 0)
    {
        BLUE_LED_PORT->ODR |= BLUE_LED_OUTPUT;
    }
    if (lives > 1)
    {
        RED_LED_PORT->ODR |= RED_LED_OUTPUT;
    }
    if (lives > 2)
    {
        YELLOW_LED_PORT->ODR |= YELLOW_LED_OUTPUT;
    }
}

void EXTI6_IRQHandler(void)
{
    if (EXTI->FPR1 & GREEN_BUTTON_EXTI_LINE)
    {
        EXTI->FPR1 = GREEN_BUTTON_EXTI_LINE;
        quit = true;
    }
}

void enable_button_interrupt(void)
{
    EXTI->IMR1 |= GREEN_BUTTON_EXTI_LINE;
    NVIC_EnableIRQ(EXTI6_IRQn);
}

void disable_button_interrupt(void)
{
    EXTI->IMR1 &= ~(GREEN_BUTTON_EXTI_LINE);
    NVIC_DisableIRQ(EXTI6_IRQn);
}

bool game_init(RNG_HandleTypeDef* hrng_ptr_val)
{
    hrng_ptr = hrng_ptr_val;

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

    EXTI->EXTICR[1] &= ~EXTI_EXTICR2_EXTI6_Msk;
    EXTI->FTSR1 |= GREEN_BUTTON_EXTI_LINE;
    EXTI->RTSR1 &= ~GREEN_BUTTON_EXTI_LINE;
    EXTI->FPR1 = GREEN_BUTTON_EXTI_LINE;
    NVIC_SetPriority(EXTI6_IRQn, 2);
    disable_button_interrupt();

    BLUE_LED_PORT->MODER &= ~BLUE_LED_MODE;
    BLUE_LED_PORT->MODER |= BLUE_LED_MODE_0;
    RED_LED_PORT->MODER &= ~RED_LED_MODE;
    RED_LED_PORT->MODER |= RED_LED_MODE_0;
    YELLOW_LED_PORT->MODER &= ~YELLOW_LED_MODE;
    YELLOW_LED_PORT->MODER |= YELLOW_LED_MODE_0;

    update_leds(0);

    Display_setCursor(0, 0);
    Display_print("<-");
    ARROW_WIDTH = Display_getCursorX();
    Display_println("");
    LINE_HEIGHT = Display_getCursorY();

    return adc1_init();
}

uint8_t do_difficulty_select(uint8_t last_button_state, uint8_t* difficulty)
{
    Display_fillScreen(ST7735_BLACK);
    Display_setCursor(0, 0);
    Display_println("Select Difficulty:");
    uint32_t last_difficulty = adc_read() / (ADC_NUM_CODES / MAX_DIFFICULTY) + 1;
    char buf[100];
    sprintf(buf, "%d", last_difficulty);
    Display_println(buf);
    Display_setCursor(0, LINE_HEIGHT);
    while (1)
    {
        uint8_t buttons = get_button_input();
        if (buttons != last_button_state)
        {
            if (buttons & GREEN_FLAG)
            {
                *difficulty = last_difficulty;
                return buttons;
            }
            last_button_state = buttons;
        }
        uint32_t adc = adc_read();
        if (adc / (ADC_NUM_CODES / MAX_DIFFICULTY) + 1 != last_difficulty)
        {
            Display_setTextColor(ST7735_BLACK);
            Display_println(buf);
            Display_setTextColor(ST7735_WHITE);
            Display_setCursor(0, LINE_HEIGHT);
            last_difficulty = adc / (ADC_NUM_CODES / MAX_DIFFICULTY) + 1;
            sprintf(buf, "%d", last_difficulty);
            Display_println(buf);
            Display_setCursor(0, LINE_HEIGHT);
        }
    }
}

void add_special_bricks(Brick* bricks, uint32_t num_bricks)
{
    if (num_bricks <= BRICK_NUM_SPECIAL_TYPES)
    {
        for (int i = 0; i < num_bricks; i++)
        {
            uint32_t rand;
            HAL_StatusTypeDef status = HAL_RNG_GenerateRandomNumber(hrng_ptr, &rand);
            if (status != HAL_OK)
            {
                return;
            }
            else if (bricks[rand % num_bricks].type == BRICK_NORMAL)
            {
                bricks[rand % num_bricks].type = i + 1;
            }
            else
            {
                i--; // if we pick a brick thats already special try again
            }
        }
    }
    for (int i = 0; i < BRICK_NUM_SPECIAL_TYPES; i++)
    {
        uint32_t rand;
        HAL_StatusTypeDef status = HAL_RNG_GenerateRandomNumber(hrng_ptr, &rand);
        if (status != HAL_OK)
        {
            return;
        }
        else if (bricks[rand % num_bricks].type == BRICK_NORMAL)
        {
            bricks[rand % num_bricks].type = i + 1;
        }
        else
        {
            i--; // if we pick a brick thats already special try again
        }
    }
}

Brick* init_level_one(uint32_t* num_bricks)
{
    Brick* r = malloc(sizeof(Brick) * 16);
    if (r != NULL)
    {
        *num_bricks = 16;
        for (int i = 0; i < 4; i++)
        {
            for (int j = 0; j < 4; j++)
            {
                r[i * 4 + j].pos.x = Display_width() / 2 + ((j - 2) * BRICK_WIDTH);
                r[i * 4 + j].pos.y = i * BRICK_HEIGHT;
                r[i * 4 + j].type = BRICK_NORMAL;
            }
        }
        add_special_bricks(r, *num_bricks);
    }
    return r;
}

Brick* init_level_two(uint32_t* num_bricks)
{
    Brick* r = malloc(sizeof(Brick) * 12);
    if (r != NULL)
    {
        *num_bricks = 12;
        for (int i = 0; i < 6; i++)
        {
            r[i].pos.x = Display_width() / 2 + ((i - 3) * BRICK_WIDTH);
            r[i].pos.y = 0;
        }
        for (int i = 0; i < 4; i++)
        {
            r[i + 6].pos.x = Display_width() / 2 + ((i - 2) * BRICK_WIDTH);
            r[i + 6].pos.y = BRICK_HEIGHT;
        }
        for (int i = 0; i < 2; i++)
        {
            r[i + 10].pos.x = Display_width() / 2 + ((i - 1) * BRICK_WIDTH);
            r[i + 10].pos.y = BRICK_HEIGHT * 2;
        }
        add_special_bricks(r, *num_bricks);
    }
    return r;
}

Brick* init_level_three(uint32_t* num_bricks)
{
    Brick* r = malloc(sizeof(Brick) * 4);
    if (r != NULL)
    {
        *num_bricks = 4;
        for (int i = 0; i < 4; i++)
        {
            r[i].pos.x = Display_width() / 2 + ((i - 2) * BRICK_WIDTH);
            r[i].pos.y = 0;
            r[i].type = BRICK_MULTIBALL;
        }
        /*
        r[0].type = BRICK_EXTRA_LIFE;
        r[1].type = BRICK_BIGGER_PADDLE;
        r[2].type = BRICK_SMALLER_PADDLE;
        r[3].type = BRICK_MULTIBALL;
        */
    }
    return r;
}

void print_arrow(int16_t row)
{
    int16_t store_x = Display_getCursorX();
    int16_t store_y = Display_getCursorY();
    Display_setCursor(Display_width() - ARROW_WIDTH, row * LINE_HEIGHT);
    Display_print("<-");
    Display_setCursor(store_x, store_y);
}

#define LEVEL_SELECT_FIRST_SELECTION_ROW 1

void print_level_select(uint8_t current_selection)
{
    Display_fillScreen(ST7735_BLACK);
    Display_setCursor(0, 0);
    Display_println("Select Level");
    Display_println("Level One");
    Display_println("Level Two");
    Display_println("Level Three");
    print_arrow(current_selection - 1 + LEVEL_SELECT_FIRST_SELECTION_ROW);
}

uint8_t do_level_select(uint8_t last_button_state, Brick* (**level_init)(uint32_t*), uint8_t* selected_level)
{
    uint8_t current_selection = 1;
    print_level_select(current_selection);
    while (1)
    {
        uint8_t button_state = get_button_input();
        if (button_state != last_button_state)
        {
            if (button_state & YELLOW_FLAG)
            {
                switch (current_selection)
                {
                    case 1:
                    {
                        *selected_level = 1;
                        *level_init = init_level_one;
                        break;
                    }
                    case 2:
                    {
                        *selected_level = 2;
                        *level_init = init_level_two;
                        break;
                    }
                    case 3:
                    {
                        *selected_level = 3;
                        *level_init = init_level_three;
                    }
                }
            }
            else if (button_state & BLUE_FLAG)
            {
                if (current_selection < NUM_LEVELS)
                {
                    Display_setTextColor(ST7735_BLACK);
                    print_arrow(current_selection - 1 + LEVEL_SELECT_FIRST_SELECTION_ROW);
                    current_selection++;
                    Display_setTextColor(ST7735_WHITE);
                    print_arrow(current_selection - 1 + LEVEL_SELECT_FIRST_SELECTION_ROW);
                }
            }
            else if (button_state & RED_FLAG)
            {
                if (current_selection > 1)
                {
                    Display_setTextColor(ST7735_BLACK);
                    print_arrow(current_selection - 1 + LEVEL_SELECT_FIRST_SELECTION_ROW);
                    current_selection--;
                    Display_setTextColor(ST7735_WHITE);
                    print_arrow(current_selection - 1 + LEVEL_SELECT_FIRST_SELECTION_ROW);
                }
            }
            else if (button_state & GREEN_FLAG)
            {
                return button_state;
            }
            last_button_state = button_state;
        }
    }
}

bool check_collision(Vector ball, Vector object, uint32_t width, uint32_t height)
{
    uint32_t smaller_height;
    uint32_t smaller_width;
    uint32_t bigger_height;
    uint32_t bigger_width;
    uint32_t smaller_x;
    uint32_t smaller_y;
    uint32_t bigger_x;
    uint32_t bigger_y;

    if (BALL_SIZE > width)
    {
        smaller_width = width;
        bigger_width = BALL_SIZE;
        smaller_x = object.x;
        bigger_x = ball.x;
    }
    else
    {
        smaller_width = BALL_SIZE;
        bigger_width = width;
        smaller_x = ball.x;
        bigger_x = object.x;
    }
    if (BALL_SIZE > height)
    {
        smaller_height = height;
        bigger_height = BALL_SIZE;
        smaller_y = object.y;
        bigger_y = ball.y;
    }
    else
    {
        smaller_height = BALL_SIZE;
        bigger_height = height;
        smaller_y = ball.y;
        bigger_y = object.y;
    }

    if
    (
        (
            (smaller_x >= bigger_x && smaller_x < bigger_x + bigger_width)
            ||
            (smaller_x + smaller_width > bigger_x && smaller_x + smaller_width <= bigger_x + bigger_width)
        )
        &&
        (
            (smaller_y >= bigger_y && smaller_y < bigger_y + bigger_height)
            ||
            (smaller_y + smaller_height > bigger_y && smaller_y + smaller_height <= bigger_y + bigger_height)           
        )
    )
    {
        return true;
    }
    return false;
}

uint8_t ball_randomize_time_to_update(uint8_t difficulty)
{
    uint32_t rand;
    HAL_StatusTypeDef status = HAL_RNG_GenerateRandomNumber(hrng_ptr, &rand);
    if (status == HAL_OK)
    {
        return difficulty + ((int32_t) (rand % 3)) - 1;
    }
    return difficulty;
}

#define MS_PER_FRAME 20
#define MS_PER_BALL_UPDATE 100
#define MAX_LIVES 3
#define LIFE_LOST_COOLDOWN 500

#define RESULT_NONE 0
#define RESULT_WIN 1
#define RESULT_LOSE 2

#define MAX_NUM_BALLS 2

typedef struct
{
    Vector position;
    Vector last_position;
    Vector velocity; // the magnitude is ms per pixel, so if difficulty = 5 it takes 5 ms (or game ticks) to move one pixel
    uint32_t x_clock;
    uint32_t y_clock;
} Ball;

void init_ball(Ball* b, uint8_t difficulty)
{
    b->position = (Vector) {.x = Display_width() / 2 - BALL_SIZE / 2, .y = Display_height() / 2 - BALL_SIZE / 2};
    b->last_position = b->position;
    b->velocity = (Vector) {.x = difficulty, .y = difficulty};
    b->x_clock = 0;
    b->y_clock = 0;
}

uint8_t do_play(uint8_t last_button_state, Brick* (*level_init)(uint32_t*), uint8_t difficulty, uint8_t* result)
{
    uint32_t num_bricks;
    Brick* bricks = (*level_init)(&num_bricks);
    if (bricks == NULL)
    {
        return last_button_state;
    }

    Ball balls[MAX_NUM_BALLS];
    uint8_t num_balls = 1;
    init_ball(&balls[0], difficulty);
    uint32_t paddle_width = PADDLE_START_WIDTH;
    int32_t paddle_position = Display_width() / 2 - paddle_width / 2;
    uint32_t last_clock = game_clock;
    uint8_t lives = MAX_LIVES;
    Display_fillScreen(ST7735_BLACK);
    for (uint32_t i = 0; i < num_bricks; i++)
    {
        Display_fillRect(bricks[i].pos.x, bricks[i].pos.y, BRICK_WIDTH, BRICK_HEIGHT, ST7735_WHITE);
    }
    Display_fillRect(paddle_position, Display_height() - PADDLE_HEIGHT, paddle_width, PADDLE_HEIGHT, ST7735_WHITE);
    Display_fillRect(balls[0].position.x, balls[0].position.y, BALL_SIZE, BALL_SIZE, ST7735_WHITE);
    update_leds(lives);
    start_timer();
    enable_button_interrupt();
    while (1)
    {
        if (quit)
        {
            free(bricks);
            update_leds(0);
            stop_timer();
            *result = RESULT_NONE;
            disable_button_interrupt();
            return get_button_input();
        }
        if (last_clock / MS_PER_FRAME != game_clock / MS_PER_FRAME)
        {
            last_clock = game_clock;

            uint32_t new_paddle_position = adc_read() / (ADC_NUM_CODES / (Display_width() - paddle_width));
            if (new_paddle_position != paddle_position)
            {
                Display_fillRect(paddle_position, Display_height() - PADDLE_HEIGHT, paddle_width, PADDLE_HEIGHT, ST7735_BLACK);
                paddle_position = new_paddle_position;
                Display_fillRect(paddle_position, Display_height() - PADDLE_HEIGHT, paddle_width, PADDLE_HEIGHT, ST7735_WHITE);
            }

            for (int b = 0; b < num_balls; b++)
            {
                if (balls[b].last_position.x != balls[b].position.x || balls[b].last_position.y != balls[b].position.y)
                {
                    Display_fillRect(balls[b].last_position.x, balls[b].last_position.y, BALL_SIZE, BALL_SIZE, ST7735_BLACK);
                    balls[b].last_position = balls[b].position;
                    Display_fillRect(balls[b].last_position.x, balls[b].last_position.y, BALL_SIZE, BALL_SIZE, ST7735_WHITE);
                }
            }
        }

        for (int b = 0; b < num_balls; b++)
        {
            if (balls[b].y_clock / abs(balls[b].velocity.y) != game_clock / abs(balls[b].velocity.y))
            {
                balls[b].y_clock = game_clock;
                balls[b].position.y += balls[b].velocity.y / abs(balls[b].velocity.y);

                if (balls[b].position.y < 0 || balls[b].position.y + BALL_SIZE >= Display_height())
                {
                    if (balls[b].position.y < 0)
                    {
                        balls[b].position.y = 0;
                    }
                    else
                    {
                        if (num_balls == 1)
                        {
                            balls[b].position.y = Display_height() - BALL_SIZE - 1;
                            lives--;
                            update_leds(lives);
                            if (lives == 0)
                            {
                                free(bricks);
                                stop_timer();
                                *result = RESULT_LOSE;
                                return get_button_input();
                            }

                            last_clock = game_clock;
                            while (last_clock / LIFE_LOST_COOLDOWN == game_clock / LIFE_LOST_COOLDOWN) {}
                            Display_fillRect(balls[b].last_position.x, balls[b].last_position.y, BALL_SIZE, BALL_SIZE, ST7735_BLACK);
                            balls[b].position = (Vector) {.x = Display_width() / 2 - BALL_SIZE / 2, .y = Display_height() / 2 - BALL_SIZE / 2};
                            balls[b].last_position = balls[b].position;
                            Display_fillRect(balls[b].last_position.x, balls[b].last_position.y, BALL_SIZE, BALL_SIZE, ST7735_WHITE);
                            last_clock = game_clock;
                            balls[b].x_clock = last_clock;
                            balls[b].y_clock = last_clock;
                            continue;
                        }
                        else
                        {
                            Display_fillRect(balls[b].last_position.x, balls[b].last_position.y, BALL_SIZE, BALL_SIZE, ST7735_BLACK);
                            for (int i = b; i < num_balls - 1; i++)
                            {
                                balls[i] = balls[i + 1];
                            }
                            num_balls--;
                            b--;
                            continue;
                        }
                    }
                    balls[b].velocity.y = ball_randomize_time_to_update(difficulty) * -1 * balls[b].velocity.y / abs(balls[b].velocity.y);
                }
                for (int i = 0; i < num_bricks; i++)
                {
                    if (check_collision(balls[b].position, bricks[i].pos, BRICK_WIDTH, BRICK_HEIGHT))
                    {
                        Display_fillRect(bricks[i].pos.x, bricks[i].pos.y, BRICK_WIDTH, BRICK_HEIGHT, ST7735_BLACK);
                        switch (bricks[i].type)
                        {
                            case BRICK_EXTRA_LIFE:
                            {
                                if (lives < MAX_LIVES)
                                {
                                    lives++;
                                    update_leds(lives);
                                }
                                break;
                            }
                            case BRICK_BIGGER_PADDLE:
                            {
                                paddle_width += PADDLE_INCREMENT;
                                paddle_position -= PADDLE_INCREMENT / 2;
                                Display_fillRect(paddle_position, Display_height() - PADDLE_HEIGHT, paddle_width, PADDLE_HEIGHT, ST7735_WHITE);
                                break;
                            }
                            case BRICK_SMALLER_PADDLE:
                            {
                                Display_fillRect(paddle_position, Display_height() - PADDLE_HEIGHT, paddle_width, PADDLE_HEIGHT, ST7735_BLACK);
                                paddle_width -= PADDLE_INCREMENT;
                                paddle_position += PADDLE_INCREMENT / 2;
                                Display_fillRect(paddle_position, Display_height() - PADDLE_HEIGHT, paddle_width, PADDLE_HEIGHT, ST7735_WHITE);
                                break;
                            }
                            case BRICK_MULTIBALL:
                            {
                                if (num_balls < MAX_NUM_BALLS)
                                {
                                    init_ball(&balls[num_balls], difficulty);
                                    num_balls++;
                                }
                                break;
                            }
                        }
                        for (int j = i; j < num_bricks - 1; j++)
                        {
                            bricks[j] = bricks[j + 1];
                        }
                        i--;
                        num_bricks--;
                        if (num_bricks == 0)
                        {
                            free(bricks);
                            stop_timer();
                            update_leds(0);
                            *result = RESULT_WIN;
                            return get_button_input();
                        }
                        balls[b].velocity.y = ball_randomize_time_to_update(difficulty) * -1 * balls[b].velocity.y / abs(balls[b].velocity.y);
                    }
                }
                if (check_collision(balls[b].position, (Vector) {.x = paddle_position, .y = Display_height() - PADDLE_HEIGHT}, paddle_width, PADDLE_HEIGHT))
                {
                    balls[b].velocity.y = ball_randomize_time_to_update(difficulty) * -1 * balls[b].velocity.y / abs(balls[b].velocity.y);
                }
            }
            if (balls[b].x_clock / abs(balls[b].velocity.x) != game_clock / abs(balls[b].velocity.x))
            {
                balls[b].x_clock = game_clock;
                balls[b].position.x += balls[b].velocity.x / abs(balls[b].velocity.x);

                if (balls[b].position.x < 0 || balls[b].position.x + BALL_SIZE >= Display_width())
                {
                    if (balls[b].position.x < 0)
                    {
                        balls[b].position.x = 0;
                    }
                    else
                    {
                        balls[b].position.x = Display_width() - BALL_SIZE - 1;
                    }
                    balls[b].velocity.x = ball_randomize_time_to_update(difficulty) * -1 * balls[b].velocity.x / abs(balls[b].velocity.x);
                }

                for (int i = 0; i < num_bricks; i++)
                {
                    if (check_collision(balls[b].position, bricks[i].pos, BRICK_WIDTH, BRICK_HEIGHT))
                    {
                        Display_fillRect(bricks[i].pos.x, bricks[i].pos.y, BRICK_WIDTH, BRICK_HEIGHT, ST7735_BLACK);
                        for (int j = i; j < num_bricks - 1; j++)
                        {
                            bricks[j] = bricks[j + 1];
                        }
                        num_bricks--;
                        if (num_bricks == 0)
                        {
                            stop_timer();
                            update_leds(0);
                            return get_button_input();
                        }
                        balls[b].velocity.x = ball_randomize_time_to_update(difficulty) * -1 * balls[b].velocity.x / abs(balls[b].velocity.x);
                    }
                }
                if (check_collision(balls[b].position, (Vector) {.x = paddle_position, .y = Display_height() - PADDLE_HEIGHT}, paddle_width, PADDLE_HEIGHT))
                {
                    balls[b].velocity.x = ball_randomize_time_to_update(difficulty) * -1 * balls[b].velocity.x / abs(balls[b].velocity.x);
                }
            }
        }
    }
}

#define SELECTION_LEVEL_SELECT 0
#define SELECTION_DIFFICULTY_SELECT 1
#define SELECTION_PLAY 2
#define NUM_SELECTIONS 3
#define HOME_FIRST_SELECTION_ROW 3

void print_home(uint8_t current_selection, uint8_t level, uint8_t difficulty, uint8_t result)
{
    Display_fillScreen(ST7735_BLACK);
    Display_setCursor(0, 0);
    Display_println("Brick Breaker");
    char buf[100];
    sprintf(buf, "Selected Level: %d", level);
    Display_println(buf);
    sprintf(buf, "Selected Difficulty: %d", difficulty);
    Display_println(buf);
    Display_println("Select Level");
    Display_println("Select Difficulty");
    Display_println("Play");
    print_arrow(HOME_FIRST_SELECTION_ROW + current_selection);

    switch (result)
    {
        case RESULT_LOSE:
        {
            Display_println("Last Game:");
            Display_println("Debilitating Defeat");
            break;
        }
        case RESULT_WIN:
        {
            Display_println("Last Game:");
            Display_println("Glorious Victory");
            break;
        }
    }
}

void game_execute(void)
{
    uint8_t last_button_state = 0;
    uint8_t current_selection = 0;
    uint8_t level = 1;
    Brick* (*level_init)(uint32_t*) = init_level_one;
    uint8_t difficulty = 50;
    uint8_t result = RESULT_NONE;
    print_home(current_selection, level, difficulty, result);
    while (1)
    {
        uint8_t button_state = get_button_input();
        if (button_state != last_button_state)
        {
            if (button_state & YELLOW_FLAG)
            {
                switch (current_selection)
                {
                    case SELECTION_LEVEL_SELECT:
                    {
                        last_button_state = do_level_select(button_state, &level_init, &level);
                        print_home(current_selection, level, difficulty, result);
                        break;
                    }
                    case SELECTION_DIFFICULTY_SELECT:
                    {
                        last_button_state = do_difficulty_select(button_state, &difficulty);
                        print_home(current_selection, level, difficulty, result);
                        break;
                    }
                    case SELECTION_PLAY:
                    {
                        quit = false;
                        last_button_state = do_play(button_state, level_init, MAX_DIFFICULTY - difficulty + 2, &result);
                        print_home(current_selection, level, difficulty, result);
                        break;
                    }
                }
            }
            else if (button_state & BLUE_FLAG)
            {
                if (current_selection < NUM_SELECTIONS - 1)
                {
                    Display_setTextColor(ST7735_BLACK);
                    print_arrow(HOME_FIRST_SELECTION_ROW + current_selection);
                    current_selection++;
                    Display_setTextColor(ST7735_WHITE);
                    print_arrow(HOME_FIRST_SELECTION_ROW + current_selection);
                }
                last_button_state = button_state;
            }
            else if (button_state & RED_FLAG)
            {
                if (current_selection > 0)
                {
                    Display_setTextColor(ST7735_BLACK);
                    print_arrow(HOME_FIRST_SELECTION_ROW + current_selection);
                    current_selection--;
                    Display_setTextColor(ST7735_WHITE);
                    print_arrow(HOME_FIRST_SELECTION_ROW + current_selection);
                }
                last_button_state = button_state;
            }
            else
            {
                last_button_state = button_state;
            }
        }
        else
        {
            last_button_state = button_state;
        }
    }
}
