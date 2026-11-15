# Докази ЛР3

Фінальні S1/S2/S3 ще не виконано. Каталог містить власні діагностичні pilot результати з відхиленими TIM3 durations. Host-логи не є запуском прошивки на MCU.

- host-tests.log: попередні переносимі групи та нова CRC/record/erase recovery перевірка.
- host-sanitize.log: ASan/UBSan тих самих груп.
- host-coverage.log, coverage-Darwin-arm64.json: 100% рядків переносимих модулів; worklog 93.48% напрямків гілок. Board/Core/vendor не входять у покриття.
- memory-first.txt: проміжна ARM-збірка, перед останнім банером BUILD. Фінальну пам'ять звірити з memory-final.txt.

У runtime run-папці мають бути manifest.json, uart.raw, commands.jsonl, analysis.json і raw VCD або посилання на нього з SHA256. Manifest completed=false не є успішним сценарієм. Timestamp host у commands.jsonl використовується лише для походження й pacing, не для метричних затримок.

`STAT command` вимірює виконання handler, а COMMAND received/begin/enqueue_done дає очікування й enqueue. Це ще не час першого response byte на дроті. Його визначає D6→D2. EVENT від EXTI до handled PIR та D3→D7 є двома методами для однієї реакції, з різницею на IRQ/probe overhead.

У `size` bss включає linker ._user_heap_stack. Використати -A для розділення резерву, actual data/bss і вільного залишку. Максимальний власний кадр board_step 456 bytes. Ланцюжок main→board_step→status→desk_status має відомі кадри 56+456+264+144=920 bytes без newlib та IRQ. Це часткова статична оцінка, не верхня межа всього стека. Runtime stack painting резерв 4096 bytes, верхня непофарбована зона 128 bytes включається консервативно у watermark. Виміряти після S3.

## Відхилений пілот

`pilot-01` завершився host timeout, MCU t4508..12759. Після керованого pause/resume у тому самому simulator run виконано `pilot-02`, duration condition t27760..58718 пройдено, але timing validation FAILED. Manifest `completed=true` означає лише досягнення тривалості. Окремий pilot-validation.json явно відхиляє час, jitter, load та derived latency цієї версії. Функціональні відмови/recovery і CRC save є окремими спостереженнями, all-FF ще не доведено.

VCD `docs/captures/lab3/pilot-01-02.vcd` є повним записом того самого ELF,0..381.242488с simulator time, з3811 ADC/IMU pulse. BOOT fingerprint декодовано окремо у pilot-vcd-uart.txt/json; це власний запис, не fixture з ЛР2. Ця тривалість не є годинним S2. Прикладні ADC/IMU widths з VCD можна використовувати як негативний/діагностичний матеріал, але не підставляти замість нового фінального S1/S2/S3.
