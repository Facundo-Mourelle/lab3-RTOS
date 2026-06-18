---
header-includes:
  - \usepackage{float}
  - \let\origfigure\figure
  - \let\endorigfigure\endfigure
  - \renewenvironment{figure}[1][2]{\origfigure[H]}{\endorigfigure}
---

# Analisis

Link al repositorio con los desafios:


[https://github.com/Facundo-Mourelle/lab3-RTOS]("https://github.com/Facundo-Mourelle/lab3-RTOS")

## Desafio 1

Las ISR interrumpen cualquier hilo de ejecución, incluyendo al propio scheduler de FreeRTOS. Cuanto más tiempo permanezca activa, mayor será la latencia introducida a todas las demás tareas de menor prioridad. Con el procesamiento diferido se traslada todo el procesamiento no urgente a una tarea de usuario, dejando en la ISR únicamente las operaciones atómicas e indispensables (como liberar el semáforo) para minimizar ese impacto. Para eso usamos `xSemaphoreGiveFromISR()` en vez de `xSemaphoreGive()` porque estamos en contexto de interrupción, en donde no ocurre el cambio automático a una tarea de mayor prioridad. Esta variante marca que existe una tarea para correr y lo comunica con *xHigherPriorityTaskWoken*.

![](./img/desafio1.png)
\clearpage

## Desafio 2

El funcionamiento es correcto en términos de retención de eventos: el semáforo contador acumula cada byte recibido hasta máximo 10, por lo que ningún evento se pierde mientras el FIFO no se llene. Esto se debe a restringir la posibilidad de generar interrupciones nuevas con `taskENTER_CRITICAL()` hasta que se incremente el contador. La tarea consume de a un byte a la vez, procesando cada caracter de forma ordenada aunque llegue en ráfaga, lo que resuelve el problema de event loss que existía con el semáforo binario del desafío 1.

Los caracteres se muestran en el mismo orden en que fueron recibidos. El buffer FIFO circular garantiza el orden: `push` escribe en el índice head y `pop` lee desde tail, avanzando de forma independiente. Dado que tanto el push (desde la ISR) como el pop (desde la tarea) ocurren en orden cronológico y el semáforo asegura que la tarea consuma exactamente un elemento por evento, el orden se preserva.

Los mensajes pueden aparecer corruptos si se envían varios caracteres en ráfaga rápida, porque utilizamos `HAL_UART_Transmit` el cual es bloqueante, por lo que si llega un byte nuevo en medio de una transmisión se ejecuta la ISR, e intenta ejecutar `HAL_UART_Receive_IT`. Aca falla porque el recurso esta bloqueado ya que se pausó la transmisión por la ISR, por lo que los bytes en la ráfaga se pierden en ese lapso de 50ms.

![](./img/desafio2.png)

## Desafio 3

El orden de aparicion de los mensajes no necesariamente es equitativo aunque ambas tareas tengan la misma prioridad. Por mas que se implementa round-robin entre tareas de igual prioridad, cuando la Tarea A hace `xSemaphoreGive(xMutex)`, FreeRTOS despierta a la Tarea B (pasa de *Blocked* a *Ready*). Sin embargo, como ambas tienen la misma prioridad, el planificador no desaloja a la Tarea A de inmediato; la Tarea A sigue en ejecución (Running). Al continuar su bucle for(;;) cerrado, la Tarea A vuelve a pedir el Mutex con `xSemaphoreTake` en la siguiente línea de instrucción. Al estar ya ejecutándose en la CPU, la Tarea A casi siempre ganará la carrera y volverá a tomar el Mutex antes de que el tick de reloj ocurra y fuerce el cambio de contexto por Round-Robin.

Sin el mutex, ambas tareas llaman a `HAL_UART_Transmit` de forma concurrente. El scheduler puede desalojar a la Tarea A en medio de su transmisión y ceder la CPU a la Tarea B, que inmediatamente comienza a escribir sobre el mismo periférico USART2. Los bytes de ambas cadenas se mezclan en el buffer de salida. 

Para garantizar la secuencia estricta A→B→A→B, el mutex no es suficiente porque solo garantiza exclusión mutua, no orden de acceso. El scheduler puede dar el mutex a cualquier tarea que esté esperando, sin respetar turnos. Al usar dos semáforos binarios como señales de turno explícitas, **A** toma su semáforo, transmite, y da el semáforo de **B**. Luego **B** hace lo mismo en sentido inverso. De esta forma cada tarea queda bloqueada hasta que la otra le ceda el turno explícitamente.

![](./img/desafio3.png)

## Desafío 4

Task Notifications es mas eficiente que un semáforo binario, ya que el semaforo binario en FreeRTOS es un objeto de comunicacion que debe ser creado, y por ende ocupa espacio en memoria. En cambio las Task Notifications permiten comunicacion directa entre tareas de manera directa por medio de un overhead fijo (en configuracion predeterminada de `configTASK_NOTIFICATION_ARRAY_ENTRIES` resultan en 5 bytes por tarea). Esto se debe a que almacenan el valor de notificación directamente dentro del TCB (TaskControlBlock) de la tarea destino, que ya existe en memoria, por lo que no se asigna ningún objeto adicional en el heap, y al no tener que traer objetos de la memoria se ahorran ciclos de reloj.

![](./img/desafio4.png)

## Desafio 5

Al emplear `xTaskNotifyFromISR` con `eSetValueWithOverwrite`, el sistema elimina por completo la necesidad de variables compartidas, estructuras tipo Queue y sus bloqueos asociados, optimizando el consumo de RAM y el tiempo de ejecución. Esta arquitectura es óptima para la gestión de estados absolutos donde interesa exclusivamente la instrucción más reciente y es admisible el descarte de comandos intermedios generados en ráfaga rápida.

![](./img/desafio5.png)
