# DeskLight

Єрмак Олександр Віталійович, ІО-32.

DeskLight показує потребу додати світло після недавнього руху біля столу та незалежно контролює нахил основи лампи. PIR, аналоговий LDR і MPU6050 працюють одночасно на STM32C031C6. UART передає дані й приймає команди, LED має пріоритет fault > tilt > need_light. Силового керування немає.

ЛР2 реалізована у формі B, Wokwi. Реальні VCD, PulseView sessions, decoded bytes та вимірювання містить [аналіз записів](docs/captures/analysis.md). Точні алгоритмічні межі, помилки, відновлення і tick wrap перевірено на хості. LDR не відкалібрований у люксах, PIR не доводить нерухому присутність.

## Відтворення

У корені цієї єдиної робочої копії:

```sh
make build
make test
make coverage
make sanitize
```

Docker потрібний для ARM build. Host tests потребують C11 compiler, make і Python 3; coverage додатково gcov або llvm-cov. ARM container використовує закріплений Ubuntu 22.04 і GCC 10.3, перевірки виконано на macOS arm64 clang, Linux aarch64 GCC 11 та в GitHub Actions. [Інструкція Wokwi й PulseView](docs/run.md).

## Документи

- [Вимоги FR-01..13 і T01..10](docs/PRD.md)
- [Піни, рівні, живлення й альтернативи](docs/pinout.md)
- [Архітектура й runtime adapter](docs/architecture.md)
- [Тести, fixtures та coverage](docs/testing.md)
- [Журнал проблем із fix commits](docs/problems.md)
- [Виконання етапів](docs/roadmap.md)
- [Звіт](docs/lab_2/)

main містить злиту ЛР1. ЛР2 продовжує її у feature/lab-2. Історичні [збірки ЛР1](docs/checks/results.md) не описують поточну прошивку. Ліцензії основи, ST та CMSIS збережено. Основа [STM32 HAL Wokwi example](https://github.com/wokwi/stm32-hello-wokwi).

## ЛР3, поточна робоча версія

Додано [задачі й часові контракти](docs/tasks.md), checkpoint тривалості active/dim_work у внутрішню flash, 64-секундну RAM-історію та UART history export. [Сценарії](tools/scenarios/README.md) і [baseline ЛР4](docs/baseline-lab4.md) підготовлено.

ЛР3 ще проходить перевірку. Повторний pilot виявив дрейф TIM3 і відмову all-FF erase; [сирі записи](docs/metrics/lab3/regression-20261029/) збережено. Новий кандидат використовує SysTick з кроком 1 мс, має ARM та host перевірки і потребує нового Wokwi pilot. Короткі інтервали треба вимірювати за GPIO/VCD. Часового S2 і фінальних S1/S3 результатів поки немає. [Межі архітектури](docs/limitations.md) розділяють перевірені властивості коду та гіпотези.

## ЛР4: FreeRTOS і порівняння

Той самий Nucleo-C031C6 і Linux workflow: Ubuntu24.04, Docker, STM32 HAL, Wokwi. [Дизайн задач і виміряні межі](docs/rtos-design.md). FreeRTOS11.1.0 GCC/ARM_CM0 безMPU, tick1000Гц, статичні desk/work/idle та черга4IDs. FR і commands/logs збережено. Виміряний ELF SHA-256 `94b0360cc36e4fb296bf0c13d5aae80b5155b2f6db28bbeba8cdf603de615629`.

S1 іOSрезультати не означають виконання всіх функцій: у S3 history дав64WORK безEXPORT; SAVE повертаєERROR. Оцінено три конфігурації зі змінами стека worker, IRQ priority та ISR notifications. У кінцевому варіанті desk продовжує роботу, проте export не завершується. [Парні результати й статуси FR](docs/comparison.md); повний звіт — у Lab04/Reports власника.


## Звіти та виміряна прошивка

- [ЛР3: фінальний звіт](docs/lab3-report.pdf)
- [ЛР4: фінальний звіт](docs/lab4-report.pdf)
- ЛР4: виміряна прошивка DeskLight для запуску у Wokwi ([конфігурація](wokwi.toml), [ELF](docs/firmware/lab4/firmware.elf), [HEX](docs/firmware/lab4/firmware.hex)).

Великі історичні VCD збережено як `.vcd.gz`; перед відкриттям у логічному аналізаторі їх потрібно розпакувати.
