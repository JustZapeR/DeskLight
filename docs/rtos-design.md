# DeskLight на FreeRTOS

Nucleo-C031C6, Cortex-M0+, 48 МГц; Ubuntu 24.04, Docker, STM32 HAL, Wokwi.
Kernel V11.1.0 з офіційного FreeRTOS-Kernel, MIT. `GCC/ARM_CM0`, MPU вимкнений.
Офіційний tar SHA-256: `0e21928b3bcc4f9bcaf7333fb1c8c0299d97e2ec9e13e3faa2c5a7ac8a3bc573`.
Драйвер MPU6050, модель Desk, фільтр, health/recovery, CRC і commit журналу збережено.

| Задача | Пріоритет | Запуск | Резерв стека | Обґрунтування |
|---|---:|---|---:|---|
| desk | 3 | Пробудження через 1 tick; PIR 20 мс, LDR/IMU 100 мс; fast 20 мс | 2048 B | Один власник стану Desk та всіх звичайних команд. FR-02/04/07/09. |
| work | 1 | Черга 4 команд, блокування на порожній | 2560 B | History, checkpoint, journal, stats. Довге передавання поступається desk, FR-14/15. |
| IDLE | 0 | Немає готових прикладних задач | 320 B | Облік вільного ресурсу. WFI не застосовано через раніше підтверджене обмеження моделі. |
| MSP | ISR | IRQ | 768 B | Окремий від PSP стек переривань, painting. |

```mermaid
flowchart LR
  RX[USART2 RX IRQ: SPSC 128] -->|збережений вхід| D[desk p3]
  PIR[EXTI0: timestamp] -->|збережений вхід| D
  D --> S[Desk: activity/light/tilt/health]
  D -->|queue 4, no wait| W[work p1]
  W --> H[64-row history snapshot]
  W --> F[Two real internal flash pages, CRC/commit]
  D --> TX[Atomic complete-line enqueue: TX 2048]
  W -->|backpressure, delay 1 tick| TX
  TX --> IRQ[USART2 TXE IRQ]
```

Desk state і history змінює тільки desk. Перед history worker копіює 64×16 B у власний стек у короткій critical section; багатослівні totals і таблиця metrics теж копіюються під захистом. Journal має одного власника work. Робота I²C не ділиться з worker; mutex шини у продуктовому коді не потрібен. Навмисний дослід mutex/binary semaphore винесено в окремий діагностичний ELF.

В emit producer/consumer індекси та весь рядок захищені PRIMASK; UART TXE IRQ передає байти. Worker чекає місця в TX, передає рядки через те саме кільце й має завершити export після спорожнення та TC. У виміряному варіанті drain wait не завершився:64WORK безEXPORT, markerPA7 лишаєтьсяHIGH. Поточні STATUS можуть чергуватися між рядками WORK: це той самий текстовий протокол. COMMAND для відкладених діагностичних команд позначає прийняття; фактичний кінець history визначає EXPORT. Звичайні команди й їхні часові поля збережено. Відкинуті work requests мають BUSY та WORKQ counter.

## Конфігурація й час

Preemption і time slicing увімкнені, 4 рівні пріоритетів, 1000 Hz (окремий S3 100 Hz), static tasks/queue, heap_4 128 B. Одна 1-byte allocation/free на старті ініціалізує реальні free/min API; під час роботи heap не використовують. Software timers не потрібні. ASSERT, malloc і stack hooks увімкнено; overflow level 2. Розміри стеків підлягають перевірці high-water mark у S3, а не вважаються достатніми лише за оцінкою.

На M0+ немає BASEPRI/DWT: critical sections ядра маскують configurable IRQ через PRIMASK. Порт ARM_CM0 використовує PRIMASK; механізми BASEPRI/MAX_SYSCALL порту ARM_CM4F до нього не застосовуються. USART2/EXTI priority3 лише зберігають байт/фронт, без kernel API. Desk після board_step викликає vTaskDelay(1). Notification залишено тільки в окремому bench для ISR-task cost. Конфігурація без продуктових ISR notifications усунула загальний stall desk, але history лишився незавершеним. SVC/PendSV з офіційного порту.

SysTick спільний: HAL milliseconds збільшуються на 1 ms при 1000 Hz або на 10 ms при 100 Hz, потім викликається kernel tick. Блокувальні HAL timeout у 100-Hz варіанті мають відповідне квантування. Порівняльні STAT зберігають старий HAL ms→us метод; OS runtime/costs використовують coherent HAL tick + SysTick VAL при 48 MHz. 64-bit runtime не переповнюється за S2. Незалежний VCD потрібний для перевірки коротких інтервалів; час хоста ними не є.

PA8 маркує kernel tick (обрамлення не включає весь exception entry/exit); PA9 HIGH для non-idle task і LOW для IDLE. ISR всередині HIGH включено, ISR під час IDLE виключено. Runtime stats також приписують IRQ поточній задачі. Ці частки не є струмом або фізичним сном. Trace зберігає32switches із bounded freeze післяPIR приexport. Через незавершений history у S3 пізній stats не друкується; snapshot10с не описує навантаження65..300с. Годинний S2 не використовує довільне об'єднання з'єднань.

Integer-only formatter зберігає всі застосовані формати, поля та правила snprintf truncation. Це оптимізація реалізації форматування, не вилучення журналу/FR. Differential host test порівнює крайні значення і кожну довжину буфера з libc. Приріст/зменшення Flash описує весь порт разом із LTO і форматуванням; його не можна приписати лише ядру.

## Діагностичні ELF

`BENCH_MODE=1`: 32 mutex і 32 semaphore inversions (2 ms low, 10 ms medium), 32 notification switches, 32 tick-ISR→task, 100 ms high-priority starvation, queue capacity4/100 sends. `BENCH_MODE=2`: справжній oversized heap_4 allocation через queue create. `BENCH_MODE=3`: 384-byte frame на task stack 384 B з контрольованою guard area, hook on/off. Ці діагностичні ELF ізолюють механізми ядра на моделі тієї самої плати; продуктові сценарії DeskLight S1/S2/S3 перевіряються окремо.

Raw UART/VCD, вхідні сценарії, manifests і метрики розміщено у Lab04/Work, повний звіт — у Lab04/Reports. Виміряні відмови: незавершений history, SAVE ERROR, недоступні кінцеві counters. [Порівняння](comparison.md) містить статуси FR і результати S2.

## Виміряний кандидат

ELF SHA-256 `94b0360cc36e4fb296bf0c13d5aae80b5155b2f6db28bbeba8cdf603de615629`:1000Гц, Flash27968Б, linkerRAM12120Б. S1 min free desk/work/idle212/189/59слів, MSP720із768Б, heap128/free120/min104Б. Це пройдені шляхи, не доведена верхня межа. Worker-only export_history і rtos_report мають noinline: початкове LTOвбудовування масивів у sharedcommand переповнювало desk.
