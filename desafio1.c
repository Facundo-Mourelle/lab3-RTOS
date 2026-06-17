#define LED_PORT GPIOD
#define LED1 GPIO_PIN_12

UART_HandleTypeDef huart2;
static SemaphoreHandle_t xButtonSemaphore = NULL;

void EXTI15_10_IRQHandler(void)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if (__HAL_GPIO_EXTI_GET_IT(LED1))
    {
        xSemaphoreGiveFromISR(xButtonSemaphore, &xHigherPriorityTaskWoken);
        __HAL_GPIO_EXTI_CLEAR_IT(LED1);
    }

    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

void vTareaBoton(void *pvParameters)
{
    const char *msg = "[EVENTO] Pulsador accionado\r\n";

    for (;;)
    {
        // Bloquear hasta que la ISR devuelva el semaforo
        xSemaphoreTake(xButtonSemaphore, portMAX_DELAY);

        HAL_GPIO_TogglePin(LED_PORT, LED1);
        HAL_UART_Transmit(&huart2, (uint8_t *)msg, strlen(msg), HAL_MAX_DELAY);
    }
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_USART2_UART_Init();

    xButtonSemaphore = xSemaphoreCreateBinary();
    configASSERT(xButtonSemaphore != NULL);
    xTaskCreate(vTareaBoton, "TareaBoton", 256, NULL, 2, NULL);

    osKernelInitialize();
    defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);
    osKernelStart();
    while (1){}
}
