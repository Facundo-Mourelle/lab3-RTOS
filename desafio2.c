#define SIZE 10

UART_HandleTypeDef huart2;

static SemaphoreHandle_t xCountingSemaphore = NULL;
static volatile uint8_t ucBuffer[SIZE];
static volatile uint8_t ucHead = 0;
static volatile uint8_t ucTail = 0;
static volatile uint8_t ucCount = 0;
static uint8_t ucRxByte;


static inline void push(uint8_t byte) {
  if (ucCount < SIZE) {
    ucBuffer[ucHead] = byte;
    ucHead = (ucHead + 1) % SIZE;
    ucCount++;
  }
}

static inline uint8_t pop(void) {
    uint8_t byte = ucBuffer[ucTail];
    ucTail = (ucTail + 1) % SIZE;
    taskENTER_CRITICAL();
    ucCount--;
    taskEXIT_CRITICAL();
    return byte;
}

// sobreescribimos para modificar comportamiento
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
  if (huart->Instance != USART2)
    return;

  BaseType_t xHigherPriorityTaskWoken = pdFALSE;
  push(ucRxByte);
  xSemaphoreGiveFromISR(xCountingSemaphore, &xHigherPriorityTaskWoken);

  HAL_UART_Receive_IT(&huart2, &ucRxByte, 1);

  portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

void vTareaProcesador(void *pvParameters) {
  char txBuf[64];
  uint8_t character;
  UBaseType_t pending;

  for (;;) {
    xSemaphoreTake(xCountingSemaphore, portMAX_DELAY);

    character = pop();
    pending = uxSemaphoreGetCount(xCountingSemaphore);

    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_SET);
    vTaskDelay(pdMS_TO_TICKS(50));
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_RESET);
    vTaskDelay(pdMS_TO_TICKS(50));

    int len = snprintf(txBuf, sizeof(txBuf),
                       "Recibido:'%c' - Caracteres pendientes:%lu\r\n",
                       character, (unsigned long)pending);
    HAL_UART_Transmit(&huart2, (uint8_t *)txBuf, len, HAL_MAX_DELAY);
  }
}

int main(void) {
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_USART2_UART_Init();
    xCountingSemaphore = xSemaphoreCreateCounting(SIZE, 0); // max count : 10
    configASSERT(xCountingSemaphore != NULL);

    xTaskCreate(vTareaProcesador, "Procesador", 512, NULL, 2, NULL);

    HAL_UART_Receive_IT(&huart2, &ucRxByte, 1);

    osKernelStart();
    while (1) {
    }
}
