UART_HandleTypeDef huart2;

static TaskHandle_t xTareaTerminalHandle = NULL;
static uint8_t      ucRxByte;

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART2) return;

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    /* Notify directly — no semaphore object involved */
    vTaskNotifyGiveFromISR(xTareaTerminalHandle, &xHigherPriorityTaskWoken);

    HAL_UART_Receive_IT(&huart2, &ucRxByte, 1);

    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

void vTareaTerminal(void *pvParameters)
{
    for (;;)
    {
        // bloquear hasta ser notificada
        // en pdTRUE se resetea el contador => semaforo binario :D
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_12);
    }
}

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_USART2_UART_Init();

    xTaskCreate(vTareaTerminal, "TareaTerminal", 256, NULL, 2,
                  &xTareaTerminalHandle);   /* handle captured here */

  configASSERT(xTareaTerminalHandle != NULL);

  HAL_UART_Receive_IT(&huart2, &ucRxByte, 1);

  osKernelInitialize();
  osKernelStart();
  while (1) {
  }
}
