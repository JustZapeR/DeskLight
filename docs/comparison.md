# DeskLight: super-loop і FreeRTOS

Парні вимірювання виконані 12.11.2026 на Nucleo-C031C6 (48 MHz), UART115200, у середовищі Ubuntu 24.04, Docker, STM32 HAL, Wokwi. Власну виміряну ЛР3 відновлено з її source/build records; ELF/HEX/BIN обох версій відтворюються побайтово.

| Показник | Super-loop | FreeRTOS 1000 Hz |
|---|---|---|
| ELF SHA-256 | d4c6ed31844d8988d0530fddeb7923e3aed11502e20d534d9e1c462bf6516843 | 94b0360cc36e4fb296bf0c13d5aae80b5155b2f6db28bbeba8cdf603de615629 |
| Flash / RAM, Б | 28116 / 9968 | 27968 / 12120 |
| S1 ADC/IMU maxabs jitter, мс | 25 / 25 | 1 / 2 |
| S2 безперервний MCU interval, мс | 3605071 | 3605075 |
| S2 ADC/IMU maxabs jitter, мс | 25 / 26 | 2 / 2 |
| S3-wire max REPLY, мс | 853,726225, 433/500 matched | 143,865625, 500/500 matched |
| S3 history | 88 завершених matched export/PIR | 64 WORK, 0 EXPORT; worker не завершується |
| S2 SAVE ERROR | 60 | 60 |

RTOS поліпшив окремі терміни, але не забезпечив усіх FR. Failed FR02 (недостатнє S3 coverage через history), FR14 (немає успішного persistent checkpoint), FR15 (history/кінцева діагностика). Оцінено три конфігурації зі змінами стека worker, IRQ priority та ISR notifications. Кінцевий варіант зберіг періодичність desk, проте history не завершився; повна причина drain wait не встановлена. Boundary final RX/ORE counters недоступні; ранні нулі не є кінцевим результатом.

CPU GPIO SL foreground і RTOS non-idle мають різні межі; їх не можна видавати за точну різницю енергоспоживання. Повний S3 task snapshot недоступний через worker failure. Шість окремих OS experiments виміряли priority inversion, starvation, queue overflow, heap failure, stack hook/guard та tick1000/100; це діагностичні ELF, не автоматичні властивості продукту.

Повні raw/VCD/input manifests, source archives, build recipes, S2.result.json, метрики розміщено у Lab04/Work. Фінальний PDF — у Lab04/Reports. [Архітектура RTOS](rtos-design.md).
