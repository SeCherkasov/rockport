# Successful Present intervals

`read-present.mjs` — перенос уже проверенного внешнего обработчика
`present-parser` в проект. Требуется Node.js с BigInt, ES modules и `Array.at`
(проверено на Node 24). Игра, Python, сборка и дополнительные пакеты не нужны.
Путь к файлу лога и номер `device` задаются явно; один отчёт относится к одному
жизненному циклу этого устройства. Другие устройства не объединяются с ним.

```sh
node tools/perf/read-present.mjs rockport.log 1 --race-segments > report.json
node tools/perf/read-present.mjs rockport.log 1 10000000000 20000000000 --race-segments > bounded.json
node tools/perf/read-present.mjs rockport.log 1 --bounds markers.json --race-segments --raw > raw.json
node tools/perf/test-present.mjs
```

В `markers.json` нужны строки десятичных наносекунд и названия наблюдений:

```json
{
  "from_steady_ns": "10000000000",
  "to_steady_ns": "20000000000",
  "begin_label": "first observed active HUD",
  "end_label": "observed natural finish"
}
```

Границы относятся к тому же native `steady_ns`, что и PERF_PRESENT/PERF_ROUTE.
На Linux это CLOCK_MONOTONIC; wall clock, номер игрового кадра, `/proc/uptime`
при возможном suspend и отметки другой машины сами по себе не подходят.
CLI сохраняет labels как внешнее свидетельство; названия не доказывают исход.
Доказательство штатного финиша отдельно берётся из matching PERF_ROUTE v3
player/finished terminal. Без него результат остаётся unknown/censored.
Не смешивать позиционные границы и `--bounds`.

При `perf_frames 1` штатный Vulkan-сборщик также выгружает строки
`PERF_ACQUIRE_SLOW` для отдельных вызовов Acquire дольше 40 мс, в том числе
при `perf_capture 0`. `steady_start_ns` и `steady_end_ns` ограничивают
один вызов на CPU. `previous_successful_seq` указывает последний успешный
Present этого устройства перед вызовом (0 до первого показа). При повторных
попытках это значение может совпасть. Поколение swapchain и код результата
записаны для каждой попытки, индекс изображения — только при его получении.
В журнал при выгрузке попадают первые 64 таких вызова на устройство.
Счётчик `dropped` сообщает, сколько последующих записей не поместилось.
Момент возврата изображения композитором требует отдельного наблюдения.

Проверяются START, полные DUMP_BEGIN/DUMP_END, ёмкость, stored/successful/dropped,
seq=1..N, endpoints, монотонность и точное равенство interval разности timestamps.
Любые dropped, missing dump terminal, неверный/invalid interval после первого,
ошибка Present или разрыв seq — отказ с ненулевым кодом, без отчёта метрик.
Успешные результаты: VK_SUCCESS и VK_SUBOPTIMAL_KHR. Первый sample не имеет
предыдущей границы и не считается интервалом. Внешнее окно должно полностью
покрываться capture. Включаются только целиком contained `[previous,current]`;
краевые интервалы не обрезаются. В окне без целого интервала выводится count=0.
`--raw` добавляет исходные поля выбранных интервалов и обе native границы.

`--race-segments` требует PERF_ROUTE и выводит отдельные `state_spans`,
`race`, `full_timed_race`, `pursuit`, а общие метрики явно находятся под
`whole_capture` (включает startup/menu/loading). Native loading flag отличает
loading, остальные состояния startup/menu не объявляются активной ездой.
Timed race требует flow=6, loading=0, race_valid/phase/active/timer и matching
profile. Интервалы через любую route boundary исключаются из state spans;
метрики раздельных spans не складываются в «один заезд». Старые дополнительные
опции `--scenario`, `--heat4-window`, `--heat4-evidence`,
`--pursuit-max-gap-ns` сохранены; heat4 не выводится из обычной route метки.

У PERF_ROUTE v2/v3 проверяется непрерывный seq и версия. V1 не имеет счётчика;
нет доказательства отсутствия потери целой метки. Ни одна текущая route версия
не имеет terminal count/footer: потерю последней метки доказать нельзя.
Открытый хвост помечен censored. Различайте полноту Present dump, целостность
доступных route меток и доказанный игровой исход. Полная симуляционная pause
не выводится из одного input_pause. Заезд без route меток можно измерить
только как внешний ограниченный `whole_capture`, без автоматической
классификации езды. Строгая replay/input-полнота этим инструментом не проверяется.

Метрики используют целые наносекунды: count, total_ns/render_span_ns — сумма
допущенных полных интервалов; mean_fps=count*1e9/total_ns. Это render-return
sampling span, не время физического показа экрана; пропущенные границы не
интерполируются. Enclosing span и сумма могут различаться при пробелах.
Percentiles — nearest rank; 1% low — обратное среднего самых медленных
ceil(N/100) интервалов. Это не percentile instantaneous FPS.

Для четырёх строгих порогов `>2.777778`, `>8.333333`, `>16.666667`,
`>33.333333` ms выводятся count, fraction, duration_ns и consecutive_groups:
число групп, общая длительность, максимальное число кадров и максимальная
длительность группы. Равенство порогу не считается превышением. Группа
обрывается на коротком интервале или разрыве реальных endpoints; раздельные
spans никогда не соединяются. Длительность — полная длительность длинных
интервалов, а не только превышение порога.

## Реальный прогресс scheduler

`sim-rate.mjs` читает только `PERF_SIM_TICKS v=1`. Нужен диагностический ELF
с этим witness. Используйте **точные native monotonic границы одного известного
игрового участка**, те же строки наносекунд, что у frame parser. Команда не
определяет самостоятельно состояние HUD/гонки/погони и не смешивает route spans:

```sh
node tools/perf/sim-rate.mjs rockport.log "$BEGIN_STEADY_NS" "$END_STEADY_NS" --max-gap-ns 2000000000 > sim-rate.json
node tools/perf/test-sim-rate.mjs
```

`--max-gap-ns` обязателен: это явно выбранная допустимая дистанция между
samples и от запрошенного края до ближайшего внутреннего sample. В примере
2 секунды — предел покрытия, не частота scheduler. Для записи с редкими
samples проверяющий должен обосновать свой предел; пропуски не заполняются.
Обе границы включительны для точек. Частота считается лишь между первым
и последним samples **внутри** окна; `coverage` показывает непокрытые края.
Полученное число относится к `rate_scope=interior_endpoints_only`, а не ко всему
запрошенному окну. Не округлять/экстраполировать ticks на края.

Выход 0: один непрерывный допустимый interior span, минимум две точки;
2: JSON с недостаточным покрытием/разрывами и отдельными segments без общего Hz;
1: ошибка входа/schema/unsupported version, без отчёта. Нулевой owner/valid0,
смена owner или route, уменьшение tick (reset либо wrap), изменение step bits
и превышение max-gap разрывают span. Даже один invalid sample исключает
квалификацию общего окна. Монотонность проверяется во всём SIM stream,
malformed/дубли полей/неизвестная schema отвергаются. Чужие строки не разбираются.
В JSON сохранены реальные endpoints, duration, Δtick, adjacent gaps и Hz по
каждому span; частоты разных owners/route/steps не усредняются.

`step_bits` — опубликованный nominal step, не доказательство отсутствия pause.
Короткий reset либо destroy/recreate по тому же адресу, целиком скрытый между
samples, этим witness не обнаруживается. Нет claims про render FPS, стоимость
наблюдения, полноту гонки или физическую симуляцию всех подсистем. Для heat
границы берутся из отдельно подтверждённого активного pursuit span; для PC/Xbox
— из отдельно проверенного race span. Loading/другие routes в один Hz не склеивать.
