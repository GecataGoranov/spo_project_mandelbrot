# Потребителско ръководство

## 1. Предназначение

Програмата изчислява приближение на множеството на Манделброт за избрана
правоъгълна област от комплексната равнина. Тя може да работи последователно или
с няколко нишки. Основната й цел е да позволи сравнение на статично и динамично
балансиране на натоварването.

## 2. Изисквания

Необходимите инструменти са:

- C++ компилатор с поддръжка на C++17;
- CMake версия 3.20 или по-нова;
- Bash за автоматизиращите скриптове;
- Python 3 и Matplotlib за генериране на графики;
- стандартни Linux команди `lscpu`, `free`, `uname` и `date` за машинната
  информация.

## 3. Компилация

Основният начин за работа с проекта е чрез GNU Make:

```bash
make
```

Изпълнимият файл е:

```text
build-make/bin/mandelbrot
```

За Debug компилация:

```bash
make debug
```

Най-използваните цели са:

```bash
make run ARGS="--help"
make test
make performance
make benchmark
make plots CSV=results/raw/benchmark_TIMESTAMP.csv
make image
make clean
```

`make benchmark` изпълнява пълната матрица от измервания и е дълга операция.

### 3.0. Алтернативна CMake компилация

CMake файловете остават в проекта за IDE среди и Visual Studio. При нужда може
да се използва:

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

### 3.1. Стартиране под Windows

Може и без WSL. Най-подходящият вариант за `make` под Windows е MSYS2 с UCRT64
toolchain.

1. Инсталира се MSYS2 от:

```text
https://www.msys2.org/
```

2. Отваря се **MSYS2 UCRT64** терминал.

3. Инсталират се инструментите:

```bash
pacman -Syu
pacman -S --needed git make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-python mingw-w64-ucrt-x86_64-python-matplotlib mingw-w64-ucrt-x86_64-imagemagick
```

4. Клонира се проектът:

```bash
git clone https://github.com/USER/REPOSITORY.git
cd "third try mandelbrot"
```

5. Компилира се и се пускат тестовете:

```bash
make
make test
```

6. Примерно стартиране:

```bash
make run ARGS="--mode dynamic --threads 8 --granularity 16 --width 1600 --height 1000 --iterations 512"
```

7. Benchmark и графики:

```bash
make performance
make benchmark
make plots CSV=results/raw/benchmark_TIMESTAMP.csv
```

При MSYS2 скриптът за машинна информация записва наличните Windows/MSYS2 данни.
Ако липсват Linux команди като `lscpu` или `free`, се използват fallback-и чрез
Windows инструменти, когато са налични.

WSL също може да се използва, но вече не е задължителен.

В Ubuntu/WSL командите са:

```bash
sudo apt update
sudo apt install build-essential make python3 python3-matplotlib imagemagick git
git clone https://github.com/USER/REPOSITORY.git
cd "third try mandelbrot"
make
make test
```

За Visual Studio 2022 или Visual Studio Build Tools при инсталацията трябва да е
избран workload-ът:

```text
Desktop development with C++
```

Необходими са още Git и CMake. Това е алтернативен вариант за хора, които искат
да работят директно с Visual Studio.

От **Developer PowerShell for VS 2022**:

```powershell
git clone https://github.com/USER/REPOSITORY.git
cd "third try mandelbrot"

cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

При Visual Studio generator-ите CMake създава multi-config проект. Затова при
стартиране и тестове трябва да се посочи `Release` конфигурацията.

Изпълнимият файл е:

```powershell
.\build\src\Release\mandelbrot.exe
```

Пример:

```powershell
.\build\src\Release\mandelbrot.exe `
  --mode dynamic `
  --threads 8 `
  --granularity 16 `
  --width 1600 `
  --height 1000 `
  --iterations 512
```

Тестовете се пускат с:

```powershell
ctest --test-dir build -C Release --output-on-failure
```

Shell integration тестът за CLI се регистрира само ако CMake намери `bash`.
Ако човек има Git Bash или MSYS2 в `PATH`, този тест ще се пусне. Ако няма,
основните C++ тестове пак са достатъчни за проверка на алгоритъма.

### 3.2. Windows с Ninja

Ако е инсталиран Ninja и терминалът вече има активирана MSVC среда, може да се
използва и едноконфигурационен build:

```powershell
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
.\build-release\src\mandelbrot.exe --help
```

Този вариант е удобен за хора, които вече работят с Ninja, но Visual Studio
generator-ът е по-лесен за повечето Windows потребители.

### 3.3. Benchmark скриптове под Windows

Самото C++ приложение работи на Windows. Пълните shell скриптове:

```text
scripts/run_benchmarks.sh
scripts/run_performance_tests.sh
scripts/collect_machine_info.sh
```

са писани за Bash среда. Под Windows препоръчителният вариант без WSL е MSYS2
UCRT64. Git Bash може да е достатъчен за основното стартиране, но обикновено
няма пълния MinGW compiler/toolchain и Python пакетите, затова MSYS2 е
по-надежден.

## 4. Основно стартиране

Най-краткото стартиране използва последователния режим и стойностите по
подразбиране:

```bash
./build-make/bin/mandelbrot
```

Пример за динамично балансиране с 8 нишки и 16 задачи на нишка:

```bash
./build-make/bin/mandelbrot \
  --mode dynamic \
  --threads 8 \
  --granularity 16 \
  --width 1600 \
  --height 1000 \
  --iterations 512
```

## 5. Параметри

| Параметър | Значение | Стойност по подразбиране |
|---|---|---:|
| `--mode MODE` | Режим на изчисление | `sequential` |
| `--threads N` | Брой работни нишки | `1` |
| `--granularity N` | Брой задачи на нишка | `1` |
| `--width N` | Ширина на изображението | `800` |
| `--height N` | Височина на изображението | `600` |
| `--iterations N` | Максимален брой итерации за пиксел | `256` |
| `--min-real X` | Лява граница на областта | `-2.0` |
| `--max-real X` | Дясна граница на областта | `1.0` |
| `--min-imaginary X` | Долна граница на областта | `-1.2` |
| `--max-imaginary X` | Горна граница на областта | `1.2` |
| `--repeat N` | Брой повторения | `1` |
| `--label TEXT` | Кратко име на областта в CSV файла | `custom` |
| `--csv` | Извеждане на CSV редове | изключено |
| `--no-header` | Пропускане на CSV заглавния ред | изключено |
| `--write-image PATH` | Записване на последния резултат като PPM | изключено |
| `--debug-stats` | Статистика за всяка нишка в `stderr` | изключено |
| `--help` | Пълна помощ за параметрите | - |

Възможните стойности на `--mode` са:

| Режим | Поведение |
|---|---|
| `sequential` | Всички редове се обработват от една нишка |
| `static-block` | Всяка нишка получава съседен блок от задачи |
| `static-cyclic` | Задачите се раздават предварително през една |
| `dynamic` | Свободната нишка взема следващата задача по време на работа |

## 6. Записване на изображение

PPM файл може да се генерира с:

```bash
./build-make/bin/mandelbrot \
  --mode dynamic \
  --threads 8 \
  --granularity 16 \
  --write-image results/images/mandelbrot_full.ppm
```

Записването на файла се извършва след края на измервания интервал и не влияе на
отчетеното време.

## 7. Debug статистика

За настройване на динамичното балансиране:

```bash
./build-make/bin/mandelbrot \
  --mode dynamic \
  --threads 4 \
  --granularity 16 \
  --debug-stats
```

За всяка нишка се извеждат:

- брой обработени задачи;
- брой редове;
- брой пиксели;
- момент на приключване спрямо началото;
- време за изчакване пред общия индекс на задачите.

## 8. Автоматични тестове

```bash
make test
```

По-тежката Release проверка на ускорението се пуска отделно:

```bash
make performance
```

## 9. Финални измервания

Пълната матрица за курсовия проект се стартира с:

```bash
make benchmark
```

Скриптът създава:

- суров CSV файл в `results/raw/`;
- текстов файл с характеристики на машината в `results/raw/`.

Обработването на резултатите и генерирането на SVG графики става с:

```bash
make plots CSV=results/raw/benchmark_TIMESTAMP.csv
```

Получават се:

- обобщен CSV файл в `results/processed/`;
- графики за ускорение и ефективност в `results/plots/`.
