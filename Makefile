# NFS: Most Wanted decompilation. The original speed.exe is not in the repository.
NFSMW_EXE ?=
PY := PYTHONPATH=tools python3 -m nfsre --exe "$(NFSMW_EXE)"

GAME_DIR ?=
WINDOWS_EXE := build/exe/rockport.exe
# Сборка под ключ: свой exe и рядом каталог data/ под файлы игры.
DIST ?= dist

# Both binaries use the same executable-local profile directory.
SAVE_DIR ?= $(DIST)/saves
BACKUP ?= $(SAVE_DIR)/backups/latest.tar.gz

.DEFAULT_GOAL := dist
.PHONY: dist windows linux binaries exe view install-exe datasrc unbound deaddata route dead db stat subs next eh codeptrs trampolines data globals checks abi consts regs livein retval arity convs slots width calls alias decls types polarity twins diff test saves save-backup save-restore help bounds hashes vehnames refmap refnames answers derefs replies
help:
	@echo "make / make dist — приложения и модули x86-64 (x64) для Linux и Windows в $(DIST)/"
	@echo "make linux   — игра i686 для Linux: $(DIST)/rockport"
	@echo "make windows — игра i686 для Windows: $(DIST)/rockport.exe"
	@echo "make linux-x64 / make windows-x64 — rockport-x64[.exe] и игровые модули x86-64"
	@echo "make binaries — приложения и модули x86-64, игровые бинарники i686 для обеих ОС"
	@echo 'GAME_DIR="/путь/к/игре" — источник розничных данных для каталога $(DIST)/data'
	@echo 'make db NFSMW_EXE="/путь/к/speed.exe" — пересобрать историческую базу анализа'
	@echo "make stat    — прогресс декомпиляции"
	@echo "make subs    — покрытие по подсистемам src/game"
	@echo "make next    — очередь: что брать в работу"
	@echo "make decls   — соглашение: объявление по имени против тела"
	@echo "make abi     — сверить соглашения о вызове с оригиналом (по копии своего exe, make view)"
	@echo "make consts  — сверить адресные константы с оригиналом (по копии своего exe, make view)"
	@echo "make regs    — сверить затираемые регистры с оригиналом (по копии своего exe, make view)"
	@echo "make livein  — регистры, которые оригинал читает не записав"
	@echo "make alias   — найти подмены, которые оригинал вызывает на месте"
	@echo "make retval  — возвращаемое значение: оригинал кладёт eax, а мы нет"
	@echo "make convs    — соглашение вызова по адресу: кто снимает стек"
	@echo "make slots    — форма вызова через слот таблицы: объект и глубина"
	@echo "make width    — ширина ответа: 80 бит у оригинала против наших 32"
	@echo "make calls    — структура вызовов: кого зовёт оригинал и кого зовём мы"
	@echo "make polarity — полярность ветвей: ответ оригинала против нашего"
	@echo "make answers  — полярность ответа вызванной: чей ноль куда ведёт"
	@echo "make derefs   — глубина обращения к глобали: слово или его адрес"
	@echo "make replies  — ответ вызванной: оригинал его читает, а мы нет"
	@echo "make twins   — байт-идентичные копии уже подменённых функций"
	@echo "make diff    — сверить наши реализации с оригинальными на одних данных"
	@echo "make diff-heli-direct — машинная сверка вертолётного тела в direct view"
	@echo "make diff-resample-direct — машинная сверка линейного ресемплера в direct view"
	@echo "make test    — проверки, которым не нужна игра"
	@echo "make saves        — показать каталог сохранений"
	@echo "make save-backup  — снять копию сохранений перед тестом"
	@echo "make save-restore — вернуть сохранения из копии"

# Свой исполняемый: то же дерево
# статической библиотекой и данные оригинала там, куда их кладёт
# компоновщик, — всё из репозитория. speed.exe не нужен ни при сборке, ни
# при запуске: данные и ресурсы — original_data/ у модулей,
# src/game/render/effects/assets/ и src/platform/win32/resources/.
#
# Keep local retail archives out of Git and fill missing files in the distribution.
.PHONY: dist-data
dist-data:
	@set -eu; \
	mkdir -p "$(DIST)/data"; \
	if [ -d "$(GAME_DIR)" ] && ! [ "$(GAME_DIR)" -ef "$(DIST)/data" ]; then \
		for directory in CARS CREDITS FRONTEND GLOBAL LANGUAGES MEMCARD MOVIES NIS SCRIPTS SOUND SUBTITLES TRACKS; do \
			if [ -d "$(GAME_DIR)/$$directory" ]; then \
				cp -an "$(GAME_DIR)/$$directory" "$(DIST)/data/"; \
			fi; \
		done; \
	fi; \
	for directory in CARS FRONTEND GLOBAL LANGUAGES MOVIES NIS SOUND TRACKS; do \
		if [ ! -d "$(DIST)/data/$$directory" ]; then \
			printf '%s\n' "В $(DIST)/data отсутствует $$directory. Укажите GAME_DIR с установленной игрой." >&2; \
			break; \
		fi; \
	done

windows: build/exe/CMakeCache.txt | dist-data
	@cmake --build build/exe --parallel 1
	@mkdir -p "$(DIST)/data"
	@cp "$(WINDOWS_EXE)" "$(DIST)/"
	@cp cmake/dist-build.md "$(DIST)/BUILD.md"
	@cmake --install build/exe --component GamepadIcons --prefix "$(abspath $(DIST))"
	@cmake --install build/exe --component PipelineRecipeSeeds --prefix "$(abspath $(DIST))"
	@cmake --install build/exe --component Xbox360Profile --prefix "$(abspath $(DIST))"
	@echo "собрано: $(DIST)/rockport.exe; файлы игры — в $(DIST)/data/"

dist:
	@$(MAKE) linux-x64
	@$(MAKE) windows-x64

# Extra native configure arguments, e.g. an extracted i686 development prefix.
LINUX_CMAKE_ARGS ?=
linux: | dist-data
	@cmake -S . -B build/linux -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/linux-i686.cmake -DCMAKE_BUILD_TYPE=Release $(LINUX_CMAKE_ARGS)
	@cmake --build build/linux --parallel 1
	@mkdir -p "$(DIST)/data"
	@cp build/linux/rockport "$(DIST)/rockport"
	@cmake --install build/linux --component GamepadIcons --prefix "$(abspath $(DIST))"
	@cmake --install build/linux --component PipelineRecipeSeeds --prefix "$(abspath $(DIST))"
	@cmake --install build/linux --component Xbox360Profile --prefix "$(abspath $(DIST))"
	@cp cmake/dist-build.md "$(DIST)/BUILD.md"
	@echo "собрано: $(DIST)/rockport (нативный Linux); файлы игры — в $(DIST)/data/"

.PHONY: linux-x64 windows-x64
linux-x64: | dist-data
	@cmake -S . -B build/linux-x64 -G Ninja -DNFS_BUILD_X64=ON -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release
	@cmake --build build/linux-x64 --target rockport rockport_x64 rockport_modules --parallel 1
	@cmake --install build/linux-x64 --prefix "$(abspath $(DIST))"
	@cp cmake/dist-build.md "$(DIST)/BUILD.md"

windows-x64: | dist-data
	@cmake -S . -B build/windows-x64 -G Ninja -DNFS_BUILD_X64=ON -DCMAKE_TOOLCHAIN_FILE=cmake/x64-mingw.cmake -DCMAKE_BUILD_TYPE=Release
	@cmake --build build/windows-x64 --target rockport rockport_x64 rockport_modules --parallel 1
	@cmake --install build/windows-x64 --prefix "$(abspath $(DIST))"
	@cp cmake/dist-build.md "$(DIST)/BUILD.md"

binaries: dist
	@$(MAKE) windows
	@$(MAKE) linux

# Для разработки: то же, сверка данных своего exe с образом
# оригинала побайтно, указатели — по цели (`make datasrc`), и проверка, что
# на место образа оригинала не ведёт ни операнд, ни живая ячейка данных
# (`make unbound`);
# обеим нужна копия speed.exe. Адресные входы против оригинала сверяет
# `make trampolines` (по копии своего exe, `make view`).
exe: windows
	@$(PY) datasrc
	@$(PY) unbound

# Копия своего exe для механических проверок: в каждом слове кода, которое
# объектный файл называет `nfs_code_N` или `nfs_data_N`, -- снова адрес
# оригинала (tools/nfsre/exeview.py). Проверки читают её так, как раньше
# читали модуль ASI, пока он был.
VIEW := build/exe/rockport.view.exe
view: windows
	@$(PY) exeview

build/exe/CMakeCache.txt:
	@cmake -B build/exe -DCMAKE_TOOLCHAIN_FILE=cmake/i686-mingw.cmake \
	       -DCMAKE_BUILD_TYPE=Release -G Ninja >/dev/null

# Кладётся в каталог игры рядом со speed.exe: игра ищет ресурсы от рабочего
# каталога. speed.exe не трогается.
install-exe: $(if $(strip $(GAME_DIR)),windows)
	@test -d "$(GAME_DIR)" || { printf '%s\n' "Укажите GAME_DIR с каталогом установки." >&2; exit 1; }
	@cp "$(WINDOWS_EXE)" "$(GAME_DIR)/"
	@echo "установлено: $(GAME_DIR)/rockport.exe"
# PortProton держит настройки запуска на каждый exe по имени файла: без
# своего .ppdb exe уходит в префикс и wine по умолчанию, где нет ни
# сохранений, ни настроек видео в реестре (картинка 640x480 в углу).
# Берутся настройки speed.exe; хеш в них — хеш speed.exe, он снимается.
	@if [ -f "$(GAME_DIR)/speed.exe.ppdb" ]; then \
	  grep -v '^export FILE_SHA256SUM=' "$(GAME_DIR)/speed.exe.ppdb" | \
	    sed 's/^export PORTPROTON_NAME=.*/export PORTPROTON_NAME="rockport"/' \
	    > "$(GAME_DIR)/rockport.exe.ppdb" && \
	  echo "настройки PortProton: $(GAME_DIR)/rockport.exe.ppdb"; \
	else echo "нет $(GAME_DIR)/speed.exe.ppdb: настройки PortProton не скопированы"; fi
	@echo "удалить — стереть rockport.exe и rockport.exe.ppdb"

# The host compiler, not the cross one: these run here rather than in the game.
test: build/test/config_test build/test/tree_test build/test/padhash_test \
      build/test/md5_test build/test/protect_test build/test/framepacing_test build/test/render_math_test build/test/runtime_environment_test build/test/runtime_heap_test
	@build/test/config_test build/test
	@build/test/tree_test
	@build/test/padhash_test
	@build/test/md5_test
	@build/test/protect_test
	@build/test/framepacing_test
	@build/test/render_math_test
	@build/test/runtime_environment_test
	@build/test/runtime_heap_test

build/test/runtime_heap_test: tests/runtime_heap_test.cpp src/platform/heap.cpp src/platform/heap.h
	@mkdir -p build/test
	@$(CXX) -std=c++20 -O2 -Wall -Wextra -Isrc -o $@ tests/runtime_heap_test.cpp src/platform/heap.cpp

build/test/runtime_environment_test: tests/runtime_environment_test.cpp src/platform/runtime_environment.h
	@mkdir -p build/test
	@$(CXX) -std=c++20 -O2 -Wall -Wextra -Isrc -o $@ tests/runtime_environment_test.cpp

build/test/render_math_test: tests/render_math_test.cpp src/platform/render/math.cpp src/platform/render.h src/platform/legacy_abi.h
	@mkdir -p build/test
	@$(CXX) -std=c++20 -O2 -Wall -Wextra -Isrc -o $@ tests/render_math_test.cpp src/platform/render/math.cpp

build/test/framepacing_test: tests/framepacing_test.cpp src/platform/framepacing.h
	@mkdir -p build/test
	@$(CXX) -std=c++20 -O2 -Wall -Wextra -Isrc -o $@ tests/framepacing_test.cpp

build/test/config_test: tests/config_test.cpp src/core/config.cpp src/core/config.h
	@mkdir -p build/test
	@$(CXX) -std=c++20 -Wall -Wextra -Isrc -o $@ tests/config_test.cpp src/core/config.cpp

# Дерево проверяет 32-битную раскладку; tests/host подменяет доступ к образу.
build/test/tree_test: tests/tree_test.cpp src/game/stl/trees/tree.h src/game/containers/ordered_tree.h \
                     src/game/memory/formatting/release_printf.h src/platform/debug_break.h tests/host/core/original.h Makefile
	@mkdir -p build/test
	@$(CXX) -m32 -std=c++20 -Wall -Wextra -DNFS_ORIGINAL_ADDRESS_CONTRACT -Itests/host -Isrc -o $@ tests/tree_test.cpp

# HashUpper объявлен inline в game/string/string.h, а тот не подключает
# ничего: подставки здесь не нужны, хватает -Isrc.
build/test/padhash_test: tests/padhash_test.cpp src/game/string/string.h
	@mkdir -p build/test
	@$(CXX) -std=c++20 -Wall -Wextra -Isrc -o $@ tests/padhash_test.cpp

# MD5 против векторов RFC 1321. Здесь тест собирает НАСТОЯЩИЕ .cpp из src/, а
# не только заголовок: подставка tests/host/core/hook.h гасит NFS_REPLACE, без
# которого ни один файл модуля не собрать отдельно. Порядок -I тот же.
# NFS_HOST_TEST использует тот же алфавит, что и игра, без загрузки её образа.
build/test/md5_test: tests/md5_test.cpp src/game/hash/md5.cpp src/game/hash/md5.h \
                     src/game/string/string.cpp tests/host/core/hook.h \
                     tests/host/core/original.h Makefile
	@mkdir -p build/test
	@$(CXX) -std=c++20 -Wall -Wextra -DNFS_HOST_TEST -DNFS_ORIGINAL_ADDRESS_CONTRACT -Itests/host -Isrc -o $@ \
		tests/md5_test.cpp src/game/hash/md5.cpp src/game/string/string.cpp

# Защищённое целое: единственная известная про него правда — что две стороны
# обратны друг другу. Файл собирается из src/ целиком, поэтому нужна та же
# подставка hook.h и тот же порядок -I, что у md5_test.
build/test/protect_test: tests/protect_test.cpp src/game/protect/value.cpp \
                         src/game/protect/value.h tests/host/core/hook.h
	@mkdir -p build/test
	@$(CXX) -std=c++20 -Wall -Wextra -Itests/host -Isrc -o $@ \
		tests/protect_test.cpp src/game/protect/value.cpp

db:      ; $(PY) build
stat:    ; $(PY) stat
subs:    ; $(PY) subs
next:    ; $(PY) next
eh:      ; $(PY) eh
codeptrs: ; $(PY) codeptrs
trampolines: ; $(PY) trampolines
# Сверка .rdata, .data и bss своего exe с оригиналом.
# Определения в original_data/ у модулей правятся как обычный C++.
datasrc: ; $(PY) datasrc
unbound: ; $(PY) unbound
deaddata: ; $(PY) deaddata
data:    ; $(PY) data
globals: ; $(PY) globals

# Куда переложить восстановленное из `unknown/`. Не проверка и ничего не
# двигает: печатает разводку и чем каждый ответ доказан. Соседство по адресу
# в доказательства не входит — оно здесь уже врало. Свидетельств три:
# вызывающие, соседи по слоту vtable и вызываемые вне `msvc`/`stl`; ответ
# принимается, только когда лидер взял 0.7 веса при двух свидетелях.
# Считается неподвижной точкой: разведённое на шаге N свидетельствует на N+1.
route:   ; $(PY) route
dead:    ; $(PY) dead

# Механическая проверка после каждой сборки: сколько байт аргументов снимает
# со стека оригинал и сколько снимаем мы. Расхождение здесь не видно ни в
# логике, ни сразу в игре — оно съезжает кадр вызывающего и всплывает позже
# и в другом месте.
# Все восемь механических проверок разом и рядом друг с другом. Порознь они
# идут суммой своих времён — около часа, — а ждать приходится каждый круг.
# Мешало этому ровно одно: `abi`, `consts`, `regs` и `bounds` объявлены через
# сборку, и восемь одновременных `ninja` в одном каталоге сборки дерутся за
# `.ninja_log`. Поэтому exe и его копия собираются здесь один раз, а проверки зовутся
# напрямую, минуя зависимость. Друг другу они не мешают: все читают speed.exe,
# базу и копию своего exe, и ни одна ничего не пишет, кроме своего вывода.
#
# Вывод каждой ложится в build/checks/<имя>.txt, потому что вперемешку восемь
# потоков читать нельзя. Код возврата сохраняется: цель падает, если упала
# хоть одна.
CHECKS := abi decls types consts regs livein retval arity convs slots width calls alias bounds guards answers derefs replies

checks: view
	@mkdir -p build/checks
	@for c in $(CHECKS); do ( $(PY) $$c > build/checks/$$c.txt 2>&1; 	    echo $$? > build/checks/$$c.rc ) & done; wait
	@echo
	@bad=0; for c in $(CHECKS); do rc=$$(cat build/checks/$$c.rc); 	    if [ "$$rc" = "0" ]; then echo "  $$c: чисто"; 	    else echo "  $$c: РАСХОЖДЕНИЯ (rc=$$rc) — build/checks/$$c.txt"; 	    bad=1; fi; done; 	  echo; echo "вывод целиком: build/checks/"; exit $$bad

abi: view
	@$(PY) abi

consts: view
	@$(PY) consts

# Ничьи регистры. Соглашение говорит, что eax, ecx и edx вызванный волен
# испортить, но MSVC знал, какие из них его функция по случаю не трогает, и
# позволял вызывающим протаскивать через вызов живое значение. Мы этого не
# знаем и берём регистр под временный. Ни `abi`, ни `consts` этого не видят:
# операнд `ret` сходится и адреса сходятся, а в игре это чёрный экран.
regs: view
	@$(PY) regs

# Обратная сторона `regs`: не что портим мы, а что оригинал ЧИТАЕТ, не записав,
# — то есть какие аргументы MSVC раздал по регистрам вне соглашения. Проверяются
# оба берега границы: наши подмены и наши вызовы оригинала по адресу. Второй
# список и есть тот, что поймал крах при запуске 29 августа: `0x00585820` берёт
# таблицу из ecx, а мы звали его как stdcall и оставляли там что придётся.
livein:
	@$(PY) livein

alias:
	@$(PY) alias

# Тринадцатая, и единственная, что смотрит внутрь, а не на границу с игрой:
# объявление функции по имени в шапке зовущего файла против её определения.
# Мангля GCC соглашение не несёт, поэтому забытый `NFS_THISCALL` компонуется
# молча, а вызов уходит cdecl — `this` на стек, вызванный снимает свои байты
# сам, кадр вызывающего уезжает на четыре байта. `abi` этого не видит: операнд
# `ret` подмены сходится с оригиналом, расходятся середины.
decls:
	@$(PY) decls

# Девятнадцатая, и вторая после `decls`, что смотрит внутрь нашего кода. Поле,
# которое оригинал кладёт словом, а читает вещественным, у нас написано двумя
# шаблонами: `At<unsigned>(self, 0xd0) = 0;` и `At<float>(self, 0xd0)`. Это два
# доступа разных типов по одному адресу, и строгий алиасинг разрешает GCC при
# -O3 оставить у чтения значение, прочитанное ДО записи. Он и оставляет:
# `SettleSmallValue` отвечала 2 там, где оригинал отвечает 1. Молчат все
# восемнадцать предыдущих проверок и сам компилятор; нашлось стендом.
types:
	@$(PY) types

# Третья сторона тех же регистров. `regs` — что портим мы там, где оригинал не
# портил; `livein` — что оригинал читает не записав; здесь — что оригинал
# КЛАДЁТ в eax для вызывающего, а наша подмена, объявленная void, не кладёт.
# Спрашивается не оригинал, а его вызывающие: читает ли хоть один eax сразу
# после `call`. Заведено после краха в челлендже 29 августа 2026.
retval:
	@$(PY) retval

# Число аргументов у вызова по адресу. `livein` сверяет соглашение у
# `CodeAt<...>(адрес)`, `regs` — регистры, `retval` — ответ; числа аргументов
# не сверял никто. Оригинал говорит его операндом `ret`, а у cdecl — самым
# дальним слотом входящего кадра, который читает его тело. Заведено после
# краха 3 сентября 2026. Нужна копия своего exe (`make view`): обёртка на хвостовой переход
# пропускает стек насквозь, и видно это только по байтам.
arity: view
	@$(PY) arity

convs: view
	@$(PY) convs

# Форма косвенного вызова через слот таблицы. Двадцать шестая проверка,
# заведённая 13 сентября 2026 после краха 12-го. У такого вызова нет ни
# имени, ни адреса, поэтому `decls` и `livein` до него не достают по
# построению: первая спрашивает соглашение по имени, вторая — по адресу.
# Ошибиться в нём можно двумя способами, и оба молчат у всех двадцати пяти
# прочих: передать объект не тем путём (`Restart_82ff80` звала слот `+0x28`
# объявленным `NFS_STDCALL`, а оригинал берёт владельца в ecx) и
# разыменовать таблицу не на ту глубину (`[[driver]+off]` там, где таблица
# плоская). Спрашивается отношение между таблицей и объектом — единственное,
# в чём обе ошибки и состоят. Нужна копия своего exe (`make view`): сверяется то, что
# исполняется.
slots: view
	@$(PY) slots

width: view
	@$(PY) width

# Структура вызовов: кого зовёт оригинал и кого зовём мы. Двадцать четвёртая
# проверка, заведённая 7 сентября 2026. Все прочие спрашивают про границу —
# соглашение, арность, ширину ответа, регистры, предел записи; кого тело зовёт
# по дороге, не спрашивал никто. Проверка не про корректность: подмена,
# считающая своим кодом то, что оригинал считал вызовом помощника, отвечает
# верно. Она про расхождение, которое растёт молча — MSVC разворачивал таблицу
# в сотню вызовов, GCC инлайнит, — и её дело в том, чтобы партия показала свой
# прирост в тот же день. Нужна копия своего exe (`make view`): сверяется то, что исполняется.
calls: view
	@$(PY) calls

# Отказ на нулевом аргументе: сторожит оригинал, сторожим ли мы. Двадцать
# пятая проверка, заведённая 8 сентября 2026 после краха 7 сентября. Оригинал
# часто открывается парой `test r,r; je <эпилог>` и при нуле не делает ничего;
# подмена, написанная «по делу», этот отказ теряет. Расходится при этом только
# достижимость, поэтому класса не видит ни одна из двадцати четырёх прочих:
# операнд `ret`, адреса, регистры, ответ и границы записи сходятся у обеих
# сторон. Нужна копия своего exe (`make view`): вопрос к нашей стороне идёт по потоку
# управления того, что исполняется.
guards: view
	@$(PY) guards

# Полярность ответа ВЫЗВАННОЙ функции: какая её ветвь достаётся нулю чужого
# ответа. Двадцать восьмая проверка, заведённая 20 сентября 2026 после девяти
# заездов деления. `AITrafficManager::FindSpawnPoint` принимала единицу
# `FindCollisions` за успех, тогда как единица там значит «здесь уже что-то
# стои́т»: машина ставилась внутрь дома, а каждая свободная точка отвергалась.
# Молчали все двадцать семь прежних — операнд `ret`, соглашение, арность,
# регистры, границы записи и структура вызовов сходятся, расходится лишь то,
# какая ветвь достаётся нулю. Ветвь сравнивается по содержанию (`ret:N`,
# `loop`, `call:ADDR`), а не по виду перехода: у MSVC и GCC расположение
# блоков разное. Находкой считается только перестановка ярлыков.
answers: view
	@$(PY) answers

# Глубина обращения к глобали: оригинал читает слово `ds:A`, а мы отдаём сам
# адрес `A` (или наоборот). Двадцать девятая проверка, заведённая 26 сентября
# 2026 после Tollbooth: `__index` у LuaAttribArrayInfo отдавал `0x0091E0D8`
# там, где оригинал берёт лежащий в ней указатель, и чекпоинт платной дороги
# не засчитывался. Молчат все прочие: адрес один и тот же при обоих прочтениях,
# поэтому `consts` находит его у оригинала, а соглашение, арность, регистры и
# границы записи сходятся. Наша сторона — копия своего exe, и состояние
# регистров считается по потоку управления.
derefs: view
	@$(PY) derefs

# Ответ вызванной: оригинал читает eax за `call T`, а мы — нет, или наоборот
# читаем eax, которого `T` не пишет. Тридцатая проверка, заведённая
# 26 сентября 2026 после тринадцати заездов деления по музыке на титуле:
# `0x0082E510` объявлял `0x0082FD50` пустой и сравнивал с порогом ответ другой
# вызванной, поток музыки не перезапускался. Молчали все двадцать девять:
# `retval` спрашивает про ответ нашей подмены, а не про объявление у места
# вызова, `calls` видит, что вызов на месте. Сравнивается по адресу цели.
# Ответ, который оригинал только пересылает в мёртвый регистр или слот кадра,
# и вызванная, отдающая свой вход (`this`), находкой не считаются.
replies: view
	@$(PY) replies

# Запись за границу объекта: как далеко от `this` пишет оригинал и как далеко
# пишем мы. Порча кучи не оставляет улик на месте падения — падает менеджер
# кучи, а испортил блок кто-то раньше и в другом месте. Свидетельство о
# размере объекта у нас одно: сам оригинал. Заведено после порчи кучи
# 31 августа 2026.
bounds: view
	@$(PY) bounds

# Имена EA, перенесённые из чужой декомпиляции (dbalatoni13/nfsmw: GameCube,
# Xbox 360, PS2). Архитектуры чужие и адреса не совпадают ни одним байтом, но
# исходное дерево общее: наш speed.exe собран из `f:\mw\speed\...`, их сборки
# — из `d:/mw/speed/...`. Мост держится на строковом литерале, единственном с
# обеих сторон, и на каскаде по вызываемым в паре «один к одному». Требует
# NFSMW_REF — путь к клону.
# Карта нашего PC-бинарника, лежащая в том же чужом репозитории:
# config/SPEED_EXE_1_3 с 46 147 границами тел, 11 357 не автоматическими
# именами и 59 единицами трансляции EA. Имена там перенесены отладочными
# символами других платформ — DWARF из GameCube ELF и PDB от ProStreet, — то
# есть это их гипотеза о наших адресах. Проверяется она двумя механическими
# свидетельствами сразу: границы тела против нашей базы и операнд `ret` против
# подписи, восстановленной из мангли. Ответ идёт в data/ref_names.txt —
# словарь для чтения, как hash_names.txt, — и в data/symbols.txt сам не
# уходит. Требует NFSMW_PCMAP (или NFSMW_REF).
refmap:
	@$(PY) refmap

refnames:
	@$(PY) refnames

# Имена по хешам, найденным где угодно в образе, а не только на стеке перед
# четырьмя точками входа Attrib. `names` спрашивает узко и находит 390 ключей;
# эта цель смотрит на всякое место, где может стоять хеш, — `push`, `mov`,
# `cmp` в `.text` и выровненное слово в `.rdata`/`.data`. Так раскрылась
# таблица идентификаторов событий по 0x008A5418: 161 слово подряд, все до
# одного. Цена ответа считается и печатается: ожидание случайных совпадений
# полторы штуки на прогон против трёх с половиной сотен находок.
hashes:
	@$(PY) hashes

# Имена физики машины из Brawltendo/Most-Wanted-Vehicles-Decomp — чужой
# декомпиляции ТОГО ЖЕ бинарника. Строковый мост туда почти не достаёт (один
# литерал на весь проект), зато физический код полон чисел: массив
# вещественных литералов, найденный в .rdata байт в байт; блок глобальных
# float, лежащий подряд и в порядке объявления; набор констант тела,
# взвешенный по редкости. Первые два доказывают, третий только предлагает.
# Ответ проверяется операндом `ret` против их списка параметров и НИКОГДА не
# уходит в data/symbols.txt сам. Требует NFSMW_VEHREF.
vehnames:
	@$(PY) vehnames

twins:
	@$(PY) twins

# Четырнадцатая, и вторая после `decls`, что смотрит не на границу с игрой.
# Все прочие сверяют, правильно ли мы ПРОЧЛИ оригинал снаружи: операнд `ret`,
# адреса, регистры, соглашения. Внутрь тела не заходит ни одна, а обе поломки
# 30 августа 2026 -- перевёрнутый тернарник в `MixConstant` и спутанное поле --
# были именно там: снаружи функция безупречна. Здесь обе стороны сводятся к
# одному выражению от входных регистров и памяти; переставленные ветви дают то
# же выражение с переставленными ветвями.
polarity: view
	@$(PY) polarity


# Дифференциальный стенд. Все предыдущие проверки механические: они сверяют
# соглашения, адреса, регистры и порядок — то есть проверяют, правильно ли мы
# ПРОЧЛИ оригинал. Эта проверяет другое: одинаково ли обе стороны СЧИТАЮТ. Она
# кладёт speed.exe по его собственным адресам в свой процесс, зовёт оригинал по
# адресу, нашу функцию по имени, и сравнивает ответы побайтно.
#
# Ключи компоновки не косметика: под wine к началу main нижняя память уже
# разобрана, поэтому область игры входит в образ самого стенда, а его код
# уезжает выше неё. Подробности — в tests/diff/image.h.
CXX_WIN ?= i686-w64-mingw32-g++
DIFF     := build/diff/diff_test.exe

# Узкий стенд исполняет готовое тело прямой сборки из view; C++ тела игры
# здесь не перекомпилируются. Старый образ и диапазоны direct view лежат ниже 0x02000000.
HELI_DIRECT_VIEW ?= $(VIEW)
.PHONY: diff-heli-direct
ifeq ($(HELI_DIRECT_VIEW),$(VIEW))
diff-heli-direct: view
endif
diff-heli-direct:
	@python3 tests/diff/extract_heli_direct.py --case heli "$(HELI_DIRECT_VIEW)" build/diff/heli_direct_body.h
	@$(CXX_WIN) -std=gnu++20 -O3 -Wall -Wextra -fno-exceptions -fno-rtti -static \
		-Wl,--image-base,0x400000 -Wl,-Ttext,0x02000000 \
		-Isrc -Itests/diff -Ibuild/diff -o build/diff/heli_direct_test.exe \
		tests/diff/heli_direct_diff.cpp tests/diff/image.cpp
	@WINEDEBUG=-all wine build/diff/heli_direct_test.exe "$$(WINEDEBUG=-all winepath -w "$(NFSMW_EXE)")"
# Машинная регрессия пересекающихся scratch-меток linear SSE ресэмплера.
RESAMPLE_DIRECT_VIEW ?= $(VIEW)
.PHONY: diff-resample-direct
ifeq ($(RESAMPLE_DIRECT_VIEW),$(VIEW))
diff-resample-direct: view
endif
diff-resample-direct:
	@python3 tests/diff/extract_heli_direct.py --case resample "$(RESAMPLE_DIRECT_VIEW)" build/diff/resample_direct_body.h
	@$(CXX_WIN) -std=gnu++20 -O2 -msse -Wall -Wextra -fno-exceptions -fno-rtti -static \
		-Wl,--image-base,0x400000 -Wl,-Ttext,0x02000000 \
		-Isrc -Itests/diff -Ibuild/diff -o build/diff/resample_direct_test.exe \
		tests/diff/resample_direct_diff.cpp tests/diff/image.cpp
	@WINEDEBUG=-all wine build/diff/resample_direct_test.exe "$$(WINEDEBUG=-all winepath -w "$(NFSMW_EXE)")"
DIFF_SRC := tests/diff/closestapproach_diff.cpp tests/diff/pathline_diff.cpp tests/diff/predictblock_diff.cpp \
            tests/diff/huffdecode_diff.cpp tests/diff/crtsse2pow_diff.cpp \
            tests/diff/videosimd_diff.cpp \
            tests/diff/videosimd2_diff.cpp \
            tests/diff/printfengine_diff.cpp \
            tests/diff/videosimd3_diff.cpp tests/diff/codec80b6be_diff.cpp \
            tests/diff/videosimd4_diff.cpp \
            tests/diff/crtmath_diff.cpp \
            tests/diff/blockcopy_diff.cpp \
            tests/diff/frustum_diff.cpp tests/diff/packeddecimal_diff.cpp tests/diff/sortwords_diff.cpp tests/diff/tableleaves_diff.cpp tests/diff/objectleaves_diff.cpp tests/diff/listwalks_diff.cpp tests/diff/recordscan_diff.cpp tests/diff/intopcodes_diff.cpp tests/diff/boxescross_diff.cpp tests/diff/curvetable_diff.cpp tests/diff/mixfeedback_diff.cpp tests/diff/band407940_diff.cpp tests/diff/blendcolours_diff.cpp tests/diff/inductionboost_diff.cpp tests/diff/intersectplanes_diff.cpp tests/diff/speedometer_diff.cpp tests/diff/curveat_diff.cpp tests/diff/boxplanes_diff.cpp tests/diff/vecnormalise_diff.cpp \
            tests/diff/roadgeom_diff.cpp tests/diff/main.cpp tests/diff/image.cpp tests/diff/unlinked.cpp tests/diff/matops_diff.cpp \
            tests/diff/vecops_diff.cpp tests/diff/length_diff.cpp \
            tests/diff/arcsine_diff.cpp \
            tests/diff/rangeops_diff.cpp \
            tests/diff/scalar_diff.cpp \
            tests/diff/fields_diff.cpp \
            tests/diff/hud_diff.cpp \
            tests/diff/leaves_diff.cpp \
            tests/diff/hashtable_diff.cpp \
            tests/diff/sortedmap_diff.cpp \
            tests/diff/tableangle_diff.cpp \
            tests/diff/crt_diff.cpp \
            tests/diff/wordvector_diff.cpp \
            tests/diff/random_diff.cpp \
            tests/diff/hash_diff.cpp \
            tests/diff/copyrange_diff.cpp \
            tests/diff/hash64buffer_diff.cpp \
            tests/diff/leaves13_diff.cpp \
            tests/diff/pure11_diff.cpp \
            tests/diff/leaves14_diff.cpp \
            tests/diff/leaves15_diff.cpp \
            tests/diff/pure15_diff.cpp \
            tests/diff/leaves16_diff.cpp \
            tests/diff/leaves17a_diff.cpp \
            tests/diff/leaves17b_diff.cpp \
            tests/diff/leaves17c_diff.cpp \
            tests/diff/leaves17d_diff.cpp \
            tests/diff/geom2_diff.cpp \
            tests/diff/fieldsscalar_diff.cpp \
            tests/diff/geom4_diff.cpp \
            tests/diff/geom8_diff.cpp \
            tests/diff/geom6_diff.cpp \
            tests/diff/geom5_diff.cpp \
            tests/diff/geom9_diff.cpp \
            tests/diff/curves_diff.cpp \
            tests/diff/geom11_diff.cpp \
            tests/diff/geom12_diff.cpp \
            tests/diff/geom10_diff.cpp \
            tests/diff/geom16_diff.cpp \
            tests/diff/geom3_diff.cpp \
            tests/diff/geom13_diff.cpp \
            tests/diff/geom14_diff.cpp \
            tests/diff/geom19_diff.cpp \
            tests/diff/geom18_diff.cpp \
            tests/diff/geom23_diff.cpp \
            tests/diff/geom17_diff.cpp \
            tests/diff/geom15_diff.cpp \
            tests/diff/geom20_diff.cpp \
            tests/diff/geom21_diff.cpp \
            tests/diff/geom22_diff.cpp \
            tests/diff/geom24_diff.cpp \
             tests/diff/geom34_diff.cpp \
             tests/diff/geom27_diff.cpp \
	tests/diff/rigidbody_diff.cpp \
	tests/diff/triangleunder_diff.cpp \
	tests/diff/nearestcontact_diff.cpp \
	tests/diff/nearestitem_diff.cpp \
	tests/diff/nearestonsegment_diff.cpp \
	tests/diff/seatworldpoint_diff.cpp \
	tests/diff/tyreforces_diff.cpp \
	tests/diff/skyphase_diff.cpp \
	tests/diff/appendtrailpoint_diff.cpp \
	tests/diff/firstedgehit_diff.cpp \
	tests/diff/blendrequest_diff.cpp \
	tests/diff/linkedpairs_diff.cpp \
	tests/diff/steeraround_diff.cpp \
	tests/diff/geom29_diff.cpp \
	tests/diff/surfaceray_diff.cpp \
	tests/diff/distanceoutline_diff.cpp \
	tests/diff/gathernearby_diff.cpp \
	tests/diff/rotatedquad_diff.cpp \
	tests/diff/segmentbox_diff.cpp \
	tests/diff/segmentpoint_diff.cpp \
	tests/diff/slerp_diff.cpp \
	tests/diff/packedchain_diff.cpp \
	tests/diff/turnedboxes_diff.cpp \
	tests/diff/vectorarray_diff.cpp \
	tests/diff/matmul_diff.cpp \
	tests/diff/circlesmeet_diff.cpp \
             tests/diff/curve_diff.cpp \
             tests/diff/geom28_diff.cpp \
             tests/diff/basisswap_diff.cpp \
             tests/diff/geom25_diff.cpp \
            tests/diff/bandc_diff.cpp \
            tests/diff/geom_diff.cpp
# Наши реализации, попадающие в стенд. Файл добавляется сюда, когда для него
# заведён разбор, — глобов здесь нет ровно по той же причине, что и в CMake.
DIFF_OURS := src/game/math/legacy/closestapproach.cpp src/game/video/legacy/predictscratch.cpp src/game/video/legacy/predictwide.cpp \
	src/game/file/legacy/huffdecode2.cpp \
	src/game/video/legacy/reconstructsimd.cpp \
	src/game/video/legacy/predictsimd.cpp \
	src/game/video/buffers/planescalersimd.cpp \
	src/game/video/legacy/colourrows2.cpp \
	src/game/video/legacy/rowfilter2.cpp \
	src/game/video/legacy/columnscalersimd.cpp \
	src/game/video/legacy/edgefiltersimd.cpp \
	src/game/video/legacy/predictsimd2.cpp \
	src/game/video/legacy/inversetransformsse2.cpp \
	src/game/audio/legacy/scaleaccumulatesse.cpp \
	src/game/audio/legacy/resamplecubicsse.cpp \
	src/game/memory/legacy/printfengine.cpp \
	src/game/video/legacy/edgefiltersimd2.cpp \
	src/game/video/legacy/inversetransformmmx.cpp \
	src/game/video/legacy/cpufeatures2.cpp \
	src/game/video/legacy/bandfiltermmx.cpp \
	src/game/video/legacy/bandfiltermodesmmx.cpp \
	src/game/math/scalar/sse2_math.cpp src/game/math/scalar/rounding.cpp \
	src/game/math/scalar/power_sse2.cpp \
	src/game/math/legacy/snapcount2.cpp \
	src/game/memory/pools/platformblocks2.cpp \
	src/game/car/legacy/inverseworldtensor.cpp \
	src/game/dead/legacy/arctangent2.cpp \
	src/game/attrib/keys/attribhashmapcountsearchcachelines.cpp \
	src/game/camera/controllers/cubiccameramovercameraaccelcurve.cpp \
	src/game/attrib/legacy/packeddecimal.cpp \
	src/game/render/legacy/frustumbuild.cpp \
	src/game/world/legacy/controller.cpp \
	src/game/memory/allocation/heapdebug.cpp \
	src/game/ai/legacy/recordbodybyindex.cpp src/game/file/legacy/appendpair.cpp src/game/race/legacy/storegridcell.cpp \
	src/game/car/physics/simplerigidbodyget.cpp \
	src/game/ai/legacy/firstlistowner.cpp src/game/audio/legacy/clearrecord.cpp src/game/memory/legacy/checkflipmemorybyaddress.cpp \
	src/game/car/legacy/findentrybykey.cpp src/game/race/legacy/advancetoflagged.cpp \
	src/game/race/results/nextmatchingrecord.cpp src/game/stl/legacy/recordscan.cpp \
	src/game/attrib/legacy/hexbytes.cpp \
             src/game/ai/pursuit/roadblockpick.cpp \
             src/game/ai/legacy/saturatedratio.cpp \
             tests/diff/implementations/angletable.cpp \
             src/game/ai/legacy/selectratiobymode.cpp \
             src/game/audio/legacy/curvetable.cpp \
             src/game/audio/legacy/intopcodes.cpp \
             src/game/audio/mixer/mixfeedback.cpp \
             src/game/audio/legacy/resonator.cpp \
             src/game/audio/legacy/mirrorlinks.cpp \
    src/game/ai/legacy/segmentoffset.cpp \
             src/game/math/geometry/segmentplane.cpp \
             src/game/math/legacy/fields.cpp src/game/math/legacy/geom4.cpp \
             src/game/math/legacy/geom8.cpp src/game/math/legacy/geom6.cpp \
             src/game/math/legacy/geom3.cpp src/game/math/legacy/geom.cpp \
             src/game/math/legacy/geom5.cpp \
             src/game/math/legacy/geom9.cpp \
             src/game/math/curves/curves.cpp \
             src/game/math/legacy/geom11.cpp \
             src/game/math/legacy/geom12.cpp \
             src/game/math/legacy/geom16.cpp \
             src/game/math/legacy/geom10.cpp \
             src/game/math/legacy/geom13.cpp \
             src/game/math/legacy/geom14.cpp \
             src/game/math/legacy/geom19.cpp \
             src/game/math/legacy/geom18.cpp \
             src/game/math/legacy/geom23.cpp \
             src/game/math/legacy/geom17.cpp \
             src/game/math/legacy/geom15.cpp \
             src/game/math/legacy/geom20.cpp \
             src/game/math/legacy/geom21.cpp \
             src/game/math/legacy/geom22.cpp \
             src/game/math/legacy/rigidbody.cpp \
             src/game/math/geometry/triangleunder.cpp \
             src/game/math/legacy/nearestcontact.cpp \
             src/game/math/legacy/nearestitem.cpp \
             src/game/math/geometry/nearestonsegment.cpp \
             src/game/math/legacy/seatworldpoint.cpp \
             src/game/math/legacy/tyreforces.cpp \
             src/game/math/legacy/skyphase.cpp \
             src/game/math/legacy/appendtrailpoint.cpp \
             src/game/math/legacy/firstedgehit.cpp \
             src/game/math/geometry/surfaceray.cpp \
             src/game/math/legacy/geom29.cpp \
             src/game/math/legacy/steeraround.cpp \
             src/game/math/legacy/linkedpairs.cpp \
             src/game/math/legacy/blendrequest.cpp \
             src/game/math/legacy/geom24.cpp \
             src/game/math/geometry/distanceoutline.cpp \
             src/game/math/legacy/geom34.cpp \
             src/game/math/legacy/geom31.cpp \
             src/game/math/legacy/geom27.cpp \
             src/game/math/legacy/rotatedquad.cpp \
             src/game/math/legacy/geom25.cpp \
             src/game/math/geometry/segmentbox.cpp \
             src/game/math/matrices/basisswap.cpp \
             src/game/math/legacy/closestpoint.cpp src/game/math/legacy/pointnear.cpp \
             src/game/math/curves/curve.cpp \
             src/game/math/quaternions/slerp.cpp \
             src/game/math/legacy/geom28.cpp \
             src/game/math/legacy/geom30.cpp \
             src/game/math/legacy/geom35.cpp \
             src/game/math/legacy/geom26.cpp \
             src/game/math/legacy/geom32.cpp src/game/math/legacy/geom33.cpp \
             src/game/math/legacy/circlesmeet.cpp \
             tests/diff/implementations/invertmatrix4x4.cpp \
             src/game/math/matrices/splinebasis.cpp \
             src/game/file/legacy/queueleaves.cpp \
             src/game/math/legacy/matops.cpp src/game/math/vectors/vecops.cpp \
             src/game/math/scalar/scalar.cpp src/game/math/vectors/vecsmall.cpp \
             src/game/math/vectors/vecmid.cpp \
             src/game/stl/legacy/rangeops.cpp \
             src/game/math/legacy/geom7.cpp \
             src/game/math/legacy/rawmath.cpp \
             src/game/string/string.cpp \
             src/game/stl/legacy/rings.cpp \
             src/game/memory/legacy/bump.cpp \
             src/game/frontend/legacy/nodewalk.cpp \
             src/game/frontend/legacy/hashtable.cpp \
             src/game/stl/algorithms/sortedmap.cpp \
             src/game/math/scalar/tableangle.cpp \
             src/game/math/legacy/fields2.cpp \
             src/game/string/parseint.cpp \
             src/game/memory/byte_memory.cpp src/game/memory/byte_memory_entries.cpp \
             src/game/thread/system_mutex_entries.cpp \
             src/game/thread/thread_launcher.cpp src/game/thread/runtime_locks.cpp \
             src/game/lua/legacy/valueat.cpp \
             src/game/array/wordvector.cpp \
             src/game/car/suspension/suspension_wheel_entries.cpp \
             src/game/math/scalar/random.cpp \
             src/game/frontend/legacy/setfield24.cpp src/game/memory/legacy/adapter.cpp src/game/race/results/recordat.cpp src/game/stl/legacy/ringnodeat.cpp \
             src/game/hash/hash64.cpp \
             src/game/containers/word_range.cpp \
             src/game/hash/hash64buffer.cpp \
             src/game/file/legacy/chain.cpp src/game/math/matrices/copymatrix4x4.cpp src/game/memory/legacy/release.cpp src/game/string/byte_string.cpp src/game/sim/objects/simobjectremovetask.cpp \
             src/game/net/legacy/readbits.cpp src/game/world/legacy/pure11.cpp \
             src/game/ai/legacy/handle.cpp src/game/audio/legacy/blockat40.cpp src/game/math/legacy/lengthof.cpp src/game/message/legacy/advance.cpp src/game/stl/algorithms/fillrecords.cpp src/game/net/legacy/field18.cpp src/game/render/legacy/clearpair.cpp src/game/sim/legacy/field2c.cpp \
             src/game/ai/legacy/clearfield74.cpp src/game/audio/speech/speechmanageriscopspeechplaying.cpp src/game/lua/legacy/reserve.cpp src/game/math/vectors/umathcross.cpp src/game/memory/allocation/bgetmallocsize.cpp src/game/message/legacy/constructmessage.cpp src/game/race/legacy/findortake.cpp src/game/render/particles/resetemittergroupsetinheritvelocity.cpp src/game/sim/legacy/construct.cpp src/game/world/legacy/reset14.cpp \
             src/game/math/legacy/transpose4x4.cpp src/game/frontend/career/milestone_icons.cpp src/game/sim/legacy/resetslots.cpp \
             src/game/car/legacy/findstage.cpp src/game/math/geometry/squareddistance.cpp src/game/runtime/integer_shifts.cpp src/game/net/legacy/byteswap.cpp src/game/race/legacy/advance.cpp src/game/stl/algorithms/fillrecordsstl.cpp src/game/world/legacy/unlink.cpp \
             src/game/attrib/legacy/headornull.cpp \
             src/game/audio/legacy/soundaiishighintensity.cpp \
             src/game/message/legacy/messageconstruct.cpp \
             src/game/attrib/collections/attribgetcollectionparent.cpp \
             src/game/world/legacy/clearflags.cpp \
             src/game/message/legacy/builders.cpp \
             src/game/frontend/legacy/lists.cpp \
             src/game/car/suspension/suspensionracermatchspeed.cpp src/game/frontend/screens/delaywaitforloadingscreen.cpp src/game/init/legacy/relocate.cpp src/game/math/vectors/transformvectors.cpp src/game/net/legacy/encodebase64.cpp src/game/stl/lists/relink.cpp src/game/world/legacy/rebind.cpp \
             src/game/dead/legacy/assign.cpp \
             src/game/car/physics/rbtractorcancollidewith.cpp \
             src/game/world/collision/collisiongeometrycollectiongetpointcloud.cpp \
             src/game/math/legacy/geom2.cpp \
             src/game/attrib/legacy/nodes.cpp \
             src/game/memory/legacy/fastmemleaves.cpp \
             src/game/math/geometry/intersectplanes.cpp src/game/attrib/legacy/speedometer.cpp src/game/attrib/legacy/curveat.cpp src/game/render/legacy/boxplanes.cpp src/game/car/legacy/inductionboost.cpp src/game/world/legacy/blendcolours.cpp src/game/math/vectors/vecnormalise.cpp
# Новые дома тел, которые стенд звал из unknown/ (28.09.2026, долг
# закрыт): найдены по символам в объектниках сборки, а не грепом.
DIFF_OURS += src/game/anim/legacy/recordat.cpp src/game/file/legacy/decompress.cpp \
	src/game/attrib/legacy/resolve.cpp \
	src/game/audio/legacy/slotat.cpp \
	src/game/egami/sizeof.cpp \
	src/game/file/legacy/lzdecompress.cpp \
	src/game/frontend/legacy/test.cpp \
	src/game/math/scalar/arcsine.cpp src/game/math/scalar/fixatan2.cpp \
	src/game/math/legacy/identity.cpp \
	src/game/memory/legacy/indexof.cpp \
	src/game/runtime/floating_point/double_exponent.cpp src/game/runtime/floating_point/double_nan.cpp src/game/runtime/floating_point/exception_policy.cpp src/game/runtime/unsigned_division.cpp \
	src/game/net/legacy/comparenocase.cpp \
	src/game/race/legacy/copytriple.cpp \
	src/game/render/legacy/gather.cpp \
	src/game/sim/legacy/store.cpp \
	src/game/stl/algorithms/fill.cpp \
	src/game/thread/releaseslot.cpp \
	src/game/world/legacy/unpacktriple.cpp
# SSE-ядро блочного декодера звука 0x00828CE9 (29.09.2026): порядок
# mulss/addss на особых значениях и неудобных долях, все заголовки блоков.
DIFF_SRC += tests/diff/xadecodesse_diff.cpp
DIFF_OURS += src/game/audio/legacy/xablockdecode.cpp
# Тела, на которые ссылаются по имени после конверсий Named (82657162+).
DIFF_OURS += src/game/audio/legacy/readcurverecord.cpp src/game/math/curves/lerp2.cpp
# Действующие x87-границы игры: raw truncate, векторы, матрицы и углы.
DIFF_SRC += tests/diff/crtx87_diff.cpp
DIFF_OURS += src/game/math/scalar/integer_conversion.cpp
# Части исходников стенда, разрезанных по компонентам 28.09.2026: код тот же,
# что был в них до разреза, иначе стенд не компонуется.
DIFF_OURS += src/game/ai/legacy/dropreferences.cpp src/game/ai/legacy/getspeedlimit.cpp \
             src/game/ai/legacy/nextvalue.cpp \
             src/game/ai/navigation/wroadnavissegmentincookietrail.cpp \
             src/game/anim/legacy/eagl4dynamicloadergetnextsymbol.cpp \
             src/game/anim/legacy/findbyfield.cpp src/game/anim/legacy/findnode.cpp \
             src/game/attrib/keys/holdrecordforkey.cpp src/game/attrib/legacy/sum.cpp \
             src/game/audio/legacy/constructslot.cpp src/game/audio/legacy/findbyfield10.cpp \
             src/game/audio/legacy/findnodebykey.cpp src/game/audio/legacy/readbigendian.cpp \
             src/game/audio/legacy/stepstages.cpp src/game/audio/legacy/tableword.cpp \
             src/game/audio/legacy/validate.cpp src/game/audio/legacy/zerofill.cpp \
             src/game/camera/legacy/dropblockrecords.cpp src/game/car/legacy/findentry.cpp \
             src/game/car/legacy/recordat.cpp src/game/car/physics/rigidbodyget.cpp \
             src/game/egami/applyflags.cpp src/game/file/legacy/findsorted.cpp \
             src/game/file/legacy/readbigendian.cpp src/game/file/legacy/recordfor.cpp \
             src/game/frontend/legacy/advance.cpp \
             src/game/frontend/legacy/constructcounterasfloat.cpp \
             src/game/frontend/legacy/elementwithincount.cpp \
             src/game/frontend/legacy/findorfallback.cpp \
             src/game/frontend/map/gpsisengaged.cpp src/game/frontend/legacy/countersbymode.cpp \
             src/game/frontend/legacy/recordat.cpp src/game/frontend/legacy/slotat8.cpp \
             src/game/frontend/legacy/taillink.cpp \
             src/game/init/bindings/assignbinding.cpp src/game/init/legacy/flaggedword.cpp \
             src/game/init/legacy/slottaken.cpp src/game/input/legacy/construct.cpp \
             src/game/lua/legacy/findentry.cpp src/game/lua/legacy/lookup.cpp \
             src/game/lua/stack/popentriesabove.cpp src/game/lua/legacy/writezerotag.cpp \
             src/game/math/geometry/buildquadplanes.cpp \
             src/game/math/legacy/settlealongcubic.cpp \
             src/game/memory/pools/memorypoolprintallocationsbyaddress.cpp \
             src/game/net/legacy/compareclassed.cpp src/game/net/legacy/fieldat8cc.cpp \
             src/game/net/legacy/findnamedvalue.cpp \
             src/game/net/legacy/parsedottedaddress.cpp src/game/net/legacy/selectedword.cpp \
             src/game/net/legacy/setpair24.cpp src/game/net/legacy/writebits.cpp \
             src/game/race/legacy/findshifted.cpp \
             src/game/race/legacy/wroadnetworkresetbarriers.cpp \
             src/game/render/legacy/lookuppair.cpp src/game/script/bstrtofloat.cpp \
             src/game/stl/legacy/adjustheap.cpp src/game/stl/algorithms/fillshared.cpp \
             src/game/video/decoder/decodebit.cpp src/game/world/legacy/allocate.cpp \
             src/game/world/legacy/bisslotpoolfull.cpp \
             src/game/world/legacy/bsetmemorypooloverrideinfo.cpp \
             src/game/world/legacy/bsetrandomseed.cpp \
             src/game/world/legacy/slotpoolgetslot.cpp

DIFF_SRC += tests/diff/performancelimiter_diff.cpp
DIFF_OURS += src/game/ai/legacy/performancelimiterupdate.cpp

# Действующие владельцы функций, которые проверяет стенд.
DIFF_OURS += src/game/frontend/widgets/fe_toggle_widget.cpp src/game/lua/state/value_queries.cpp \
	src/game/lua/state/value_stack.cpp src/game/lua/input/parser_value_workspace.cpp \
	src/game/memory/runtime_memory.cpp src/game/containers/key_heap_adjustment.cpp \
	src/game/containers/key_heap_lift.cpp src/game/runtime/floating_point/exception_report.cpp \
	src/game/audio/formats/packed_integer.cpp src/game/net/transport/protocol_ascii.cpp \
	src/game/net/parameters/parameter_slot.cpp src/game/net/sessions/channel_classification.cpp \
	src/game/sim/registered_interface.cpp src/game/string/escaped_fields.cpp \
	src/game/string/byte_substring_search.cpp src/game/anim/skeleton/still_pose.cpp \
	src/game/anim/channels/channel_interface_entries.cpp src/game/string/byte_algorithms.cpp \
	src/game/message/observers/subscription_storage.cpp src/game/file/filesystem/driver_entries.cpp \
	src/game/file/filesystem/file_driver.cpp

diff: $(DIFF)
	@WINEDEBUG=-all wine $(DIFF) "$$(winepath -w "$(NFSMW_EXE)")" 2>/dev/null

# Ключи обязаны совпадать с теми, которыми собирается сам exe
# (-O3 -std=gnu++20, см. FLAGS в build/exe/build.ninja): иначе стенд проверяет
# не тот машинный код, что попадёт в игру. У строгого -std=c++20 GCC включает
# -fexcess-precision=standard, и `(float)n * 0.001f` в PushEntry_4b0040
# превращается из одного `fmuls` на float-константу, как у оригинала, в
# `fstps/flds/fldt LC/fmulp` с 80-битным литералом и тремя лишними
# округлениями. Стенд показывал бы расхождение там, где его нет, и — хуже —
# мог бы скрыть настоящее.
$(DIFF): $(DIFF_SRC) $(DIFF_OURS) tests/diff/case.h tests/diff/image.h \
         tests/diff/twin.h tests/diff/shim/core/hook.h Makefile
	@mkdir -p build/diff
	@$(CXX_WIN) -std=gnu++20 -O3 -Wall -Wextra -fno-exceptions -fno-rtti \
		-fno-delete-null-pointer-checks -DNFS_ORIGINAL_ADDRESS_CONTRACT -static \
		-Wl,--image-base,0x400000 -Wl,-Ttext,0xa80000 \
		-Itests/diff/shim -Isrc -Itests/diff -o $@ $(DIFF_SRC) $(DIFF_OURS)

saves:
	@echo "$(SAVE_DIR)"
	@ls -la "$(SAVE_DIR)" 2>/dev/null || echo "  каталога нет — игра ещё не запускалась"

# The snapshot is taken before a test so that every run starts from the same state:
# otherwise our own bug cannot be told apart from the game's own progress.
save-backup:
	@mkdir -p "$(SAVE_DIR)" "$$(dirname "$(BACKUP)")"
	@tar --exclude='./backups' -czf "$(BACKUP).tmp" -C "$(SAVE_DIR)" .
	@mv "$(BACKUP).tmp" "$(BACKUP)"
	@echo "копия сохранений: $(BACKUP)"

save-restore:
	@test -f "$(BACKUP)" || { echo "копии нет, сначала make save-backup"; exit 1; }
	@mkdir -p "$(SAVE_DIR)"
	@tar -xzf "$(BACKUP)" -C "$(SAVE_DIR)"
	@echo "сохранения возвращены из $(BACKUP)"
