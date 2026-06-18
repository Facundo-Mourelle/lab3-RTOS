UART_HandleTypeDef huart2;

#define LED1_PIN  GPIO_PIN_12
#define LED2_PIN  GPIO_PIN_13
#define LED3_PIN  GPIO_PIN_14
#define LED4_PIN  GPIO_PIN_15
#define LED_PORT  GPIOD

static TaskHandle_t xControladorHandle = NULL;
static uint8_t      ucRxByte;

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART2) return;

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    // notificar solo con comandos validos
    if (ucRxByte >= '1' && ucRxByte <= '4')
    {
        uint32_t ulValue = (uint32_t)(ucRxByte - '0');

        xTaskNotifyFromISR(xControladorHandle,
                           ulValue,
                           eSetValueWithOverwrite, // siempre setea el ultimo cmd
                           &xHigherPriorityTaskWoken);
    }

    HAL_UART_Receive_IT(&huart2, &ucRxByte, 1);

    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

static void set_leds(uint32_t cmd)
{
    HAL_GPIO_WritePin(LED_PORT,
                      LED1_PIN | LED2_PIN | LED3_PIN | LED4_PIN,
                      GPIO_PIN_RESET);

    switch (cmd)
    {
        case 0x01: HAL_GPIO_WritePin(LED_PORT, LED1_PIN, GPIO_PIN_SET); break;
        case 0x02: HAL_GPIO_WritePin(LED_PORT, LED2_PIN, GPIO_PIN_SET); break;
        case 0x03: HAL_GPIO_WritePin(LED_PORT, LED3_PIN, GPIO_PIN_SET); break;
        case 0x04: HAL_GPIO_WritePin(LED_PORT, LED4_PIN, GPIO_PIN_SET); break;
        default:   break; // comando no valido
    }
}

void vTareaControlador(void *pvParameters)
{
    uint32_t ulNotificationValue;

    HAL_UART_Receive_IT(&huart2, &ucRxByte, 1);

    for (;;)
    {
        // limpiar bits al salir
        xTaskNotifyWait(0x00,
                        0xFFFFFFFF,
                        &ulNotificationValue,
                        portMAX_DELAY);

        set_leds(ulNotificationValue);
    }
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_USART2_UART_Init();

    xTaskCreate(vTareaControlador, "Controlador", 256, NULL, 2,
                &xControladorHandle);

    configASSERT(xControladorHandle != NULL);

    osKernelInitialize();
    osKernelStart();
    while(1){
    }
}
