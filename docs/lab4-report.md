# ЛР4: DeskLight

Єрмак Олександр Віталійович, ІО-32.

Робота порівнює власну super-loop реалізацію і FreeRTOS ARM_CM0 на незміненому Nucleo-C031C6. Статичні задачі desk/work/IDLE, черга чотирьох command ID та ISR UART/PIR збережені в [описі архітектури](rtos-design.md); [результати порівняння](comparison.md) містять measured ELF identities та негативні результати.

Обидва фінальні S2 перевищили одну годину безперервного MCU часу на frozen ELF, по одному BOOT і без FATAL. Це не скасовує failed FR02/14/15, незавершений history та відсутні кінцеві boundary counters. Host recovery/CRC/cut tests перевіряють алгоритм відновлення; у Wokwi успішного SAVE не отримано.

Повний український звіт «Лабораторна_робота_4_Олександр_Єрмак_ІО-32.pdf» розміщено в Lab04/Reports власника. Вхідні сценарії, raw UART/VCD, метрики й контрольні суми — у Lab04/Work.
