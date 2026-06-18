UART_HandleTypeDef huart2;

static SemaphoreHandle_t xTurnA = NULL;
static SemaphoreHandle_t xTurnB = NULL;

void vTareaA(void *pvParameters)
{
    const char *msg = "--- TAREA A EJECUTANDOSE ---\r\n";
    size_t len = strlen(msg);
    for (;;)
    {
        xSemaphoreTake(xTurnA, portMAX_DELAY);
        HAL_UART_Transmit(&huart2, (uint8_t *)msg, len, HAL_MAX_DELAY);
        xSemaphoreGive(xTurnB);
    }
}

void vTareaB(void *pvParameters)
{
    const char *msg = "*** TAREA B EJECUTANDOSE ***\r\n";
    size_t len = strlen(msg);
    for (;;)
    {
        xSemaphoreTake(xTurnB, portMAX_DELAY);
        HAL_UART_Transmit(&huart2, (uint8_t *)msg, len, HAL_MAX_DELAY);
        xSemaphoreGive(xTurnA);
    }
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_USART2_UART_Init();

    xTurnA = xSemaphoreCreateBinary();
    xTurnB = xSemaphoreCreateBinary();
    configASSERT(xTurnA != NULL && xTurnB != NULL);

    xSemaphoreGive(xTurnA);

    xTaskCreate(vTareaA, "TareaA", 256, NULL, 2, NULL);
    xTaskCreate(vTareaB, "TareaB", 256, NULL, 2, NULL);
    osKernelStart();
    while (1) {
    }
}
