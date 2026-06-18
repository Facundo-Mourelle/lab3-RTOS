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

![desafio1](./img/desafio1.png)

## Desafio 2

El funcionamiento es correcto en términos de retención de eventos: el semáforo contador acumula cada byte recibido hasta máximo 10, por lo que ningún evento se pierde mientras el FIFO no se llene. Esto se debe a restringir la posibilidad de generar interrupciones nuevas con `taskENTER_CRITICAL()` hasta que se incremente el contador. La tarea consume de a un byte a la vez, procesando cada caracter de forma ordenada aunque llegue en ráfaga, lo que resuelve el problema de event loss que existía con el semáforo binario del desafío 1.

Los caracteres se muestran en el mismo orden en que fueron recibidos. El buffer FIFO circular garantiza el orden: `push` escribe en el índice head y `pop` lee desde tail, avanzando de forma independiente. Dado que tanto el push (desde la ISR) como el pop (desde la tarea) ocurren en orden cronológico y el semáforo asegura que la tarea consuma exactamente un elemento por evento, el orden se preserva.

Los mensajes pueden aparecer corruptos si se envían varios caracteres en ráfaga rápida, porque utilizamos `HAL_UART_Transmit` el cual es bloqueante, por lo que si llega un byte nuevo en medio de una transmisión se ejecuta la ISR, e intenta ejecutar `HAL_UART_Receive_IT`. Aca falla porque el recurso esta bloqueado ya que se pausó la transmisión por la ISR, por lo que los bytes en la ráfaga se pierden en ese lapso de 50ms.

![desafio2](./img/desafio2.png)
