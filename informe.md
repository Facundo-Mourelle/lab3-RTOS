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
