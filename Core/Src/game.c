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
    int32_t x;
    int32_t y;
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

#define BALL_INIT_POSITION ((Position) {.x = Display_width() / 2 - BALL_SIZE / 2, .y = Display_height() / 2 - BALL_SIZE / 2})
#define PADDLE_INIT_POSITION (Display_width() / 2 - PADDLE_WIDTH / 2)

#define NUM_LEVELS 2

// in ms
volatile uint32_t game_clock = 0;

volatile uint32_t adc_val = 0;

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

uint8_t do_difficulty_select(uint8_t last_button_state, uint8_t* difficulty)
{
    return last_button_state;
}

Vector* init_level_one(uint32_t* num_bricks)
{
    Vector* r = malloc(sizeof(Vector) * 16);
    if (r != NULL)
    {
        *num_bricks = 16;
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

Vector* init_level_two(uint32_t* num_bricks)
{
    Vector* r = malloc(sizeof(Vector) * 12);
    if (r != NULL)
    {
        *num_bricks = 12;
        for (int i = 0; i < 6; i++)
        {
            r[i].x = Display_width() / 2 + ((i - 3) * BRICK_WIDTH);
            r[i].y = 0;
        }
        for (int i = 0; i < 4; i++)
        {
            r[i].x = Display_width() / 2 + ((i - 2) * BRICK_WIDTH);
            r[i].y = BRICK_HEIGHT;
        }
        for (int i = 0; i < 2; i++)
        {
            r[i].x = Display_width() / 2 + ((i - 1) * BRICK_WIDTH);
            r[i].y = BRICK_HEIGHT * 2;
        }
    }
    return r;
}

void print_level_select(uint8_t current_selection)
{
    Display_fillScreen(ST7735_BLACK);
    Display_setCursor(0, 0);
    Display_println("Select Level");
    if (current_selection == 1)
    {
        Display_println("Level One <-");
        Display_println("Level Two"); 
    }
    else
    {
        Display_println("Level One");
        Display_println("Level Two <-");
    }
}

uint8_t do_level_select(uint8_t last_button_state, Vector* (**level_init)(uint32_t*))
{
    uint8_t current_selection = 1;
    print_level_select(current_selection);
    while (1)
    {
        uint8_t button_state = get_button_input();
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
            if (current_selection < NUM_LEVELS)
            {
                current_selection++;
                print_level_select(current_selection);
            }
        }
        else if (button_state & RED_FLAG)
        {
            if (current_selection > 1)
            {
                current_selection--;
                print_level_select(current_selection);
            }
        }
        else if (button_state & GREEN_FLAG)
        {
            return button_state;
        }
        last_button_state = button_state;
    }
}

bool check_collision(Vector ball, Vector object, uint32_t width, uint32_t height, Vector* velocity)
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
        (*velocity).x *= -1;
        (*velocity).y *= -1;
        return true;
    }
    return false;
}

#define MS_PER_FRAME 20

uint8_t do_play(uint8_t last_button_state, Vector* (*level_init)(uint32_t*), uint8_t difficulty)
{
    uint32_t num_bricks;
    Vector* bricks = (*level_init)(&num_bricks);
    if (bricks == NULL)
    {
        return last_button_state;
    }
    Vector ball_position = (Vector) {.x = Display_width() / 2 - BALL_SIZE / 2, .y = Display_height() / 2 - BALL_SIZE / 2};
    Vector ball_velocity = (Vector) {.x = difficulty, .y = difficulty};
    int32_t paddle_position = Display_width() / 2 - PADDLE_WIDTH / 2;
    uint32_t last_clock = game_clock;
    Display_fillScreen(ST7735_BLACK);
    for (uint32_t i = 0; i < num_bricks; i++)
    {
        Display_fillRect(bricks[i].x, bricks[i].y, BRICK_WIDTH, BRICK_HEIGHT, ST7735_WHITE);
    }
    Display_fillRect(paddle_position, Display_height() - PADDLE_HEIGHT, PADDLE_WIDTH, PADDLE_HEIGHT, ST7735_WHITE);
    Display_fillRect(ball_position.x, ball_position.y, BALL_SIZE, BALL_SIZE, ST7735_WHITE);
    start_timer();
    while (1)
    {
        if (last_clock / MS_PER_FRAME != game_clock / MS_PER_FRAME)
        {
            last_clock = game_clock;

            Display_fillRect(ball_position.x, ball_position.y, BALL_SIZE, BALL_SIZE, ST7735_BLACK);
            ball_position.x += ball_velocity.x;
            ball_position.y += ball_velocity.y;

            if (ball_position.x < 0 || ball_position.x + BALL_SIZE >= Display_width())
            {
                if (ball_position.x < 0)
                {
                    ball_position.x = 0;
                }
                else
                {
                    ball_position.x = Display_width() - BALL_SIZE - 1;
                }
                ball_velocity.x *= -1;
            }
            if (ball_position.y < 0 || ball_position.y + BALL_SIZE >= Display_height())
            {
                if (ball_position.y < 0)
                {
                    ball_position.y = 0;
                }
                else
                {
                    ball_position.y = Display_height() - BALL_SIZE - 1;
                }
                ball_velocity.y *= -1;
            }

            for (int i = 0; i < num_bricks; i++)
            {
                if (check_collision(ball_position, bricks[i], BRICK_WIDTH, BRICK_HEIGHT, &ball_velocity))
                {
                    Display_fillRect(bricks[i].x, bricks[i].y, BRICK_WIDTH, BRICK_HEIGHT, ST7735_BLACK);
                    for (int j = i; j < num_bricks - 1; j++)
                    {
                        bricks[j] = bricks[j + 1];
                    }
                    num_bricks--;
                }
            }
            check_collision(ball_position, (Vector) {.x = paddle_position, .y = Display_height() - PADDLE_HEIGHT}, PADDLE_WIDTH, PADDLE_HEIGHT, &ball_velocity);
            Display_fillRect(ball_position.x, ball_position.y, BALL_SIZE, BALL_SIZE, ST7735_WHITE);
        }
    }
}

#define SELECTION_LEVEL_SELECT 0
#define SELECTION_DIFFICULTY_SELECT 1
#define SELECTION_PLAY 2
#define NUM_SELECTIONS 3

void print_home(uint8_t current_selection)
{
    Display_fillScreen(ST7735_BLACK);
    Display_setCursor(0, 0);
    Display_println("Brick Breaker");
    if (current_selection == SELECTION_LEVEL_SELECT)
    {
        Display_println("Select Level <-");
    }
    else
    {
        Display_println("Select Level");
    }
    if (current_selection == SELECTION_DIFFICULTY_SELECT)
    {
        Display_println("Select Difficulty <-");
    }
    else
    {
        Display_println("Select Difficulty");
    }
    if (current_selection == SELECTION_PLAY)
    {
        Display_println("Play <-");
    }
    else
    {
        Display_println("Play");
    }
}

void game_execute(void)
{
    uint8_t last_button_state = 0;
    uint8_t current_selection = 0;
    Vector* (*level_init)(uint32_t*) = init_level_one;
    uint8_t difficulty = 2;
    print_home(current_selection);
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
                        last_button_state = do_level_select(button_state, &level_init);
                        print_home(current_selection);
                        break;
                    }
                    case SELECTION_DIFFICULTY_SELECT:
                    {
                        last_button_state = do_difficulty_select(button_state, &difficulty);
                        print_home(current_selection);
                        break;
                    }
                    case SELECTION_PLAY:
                    {
                        last_button_state = do_play(button_state, level_init, difficulty);
                        print_home(current_selection);
                        break;
                    }
                }
            }
            else if (button_state & BLUE_FLAG)
            {
                if (current_selection < NUM_SELECTIONS - 1)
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
