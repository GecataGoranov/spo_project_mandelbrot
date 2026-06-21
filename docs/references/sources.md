# Източници и бележки

Този файл съдържа източниците, използвани при анализа и проектирането. В
основната записка те са цитирани с номерата от списъка по-долу.

## Основни източници

[1] Bhanuka Manesha Samarasekara Vitharana Gamage, Vishnu Monn Baskaran,
*Efficient Generation of Mandelbrot Set using Message Passing Interface*,
arXiv:2007.00745, 2020.
<https://arxiv.org/abs/2007.00745>

[2] Ernesto Soto Gómez, *MPI vs OpenMP: A case study on parallel generation of
Mandelbrot set*, Innovación y Software, vol. 1, no. 2, 2020, pp. 12-26.
<https://www.redalyc.org/journal/6738/673870835002/673870835002.pdf>

[3] Xiang Wei Duan, Wei Chang Shen, Jun Guo, *The MPI and OpenMP
Implementation of Parallel Algorithm for Generating Mandelbrot Set*, Applied
Mechanics and Materials, vols. 571-572, 2014, pp. 26-29.
<https://doi.org/10.4028/www.scientific.net/AMM.571-572.26>

[4] ISO C++ working draft, Clause 32: *Thread support library*.
<https://eel.is/c++draft/thread>

[5] OpenMP Architecture Review Board, *OpenMP Application Programming
Interface Specification*, Version 5.2, 2021, section 11.5.3: schedule clause.
<https://www.openmp.org/spec-html/5.2/openmp.html>

## Кратък преглед

### Източник [1]

Авторите разглеждат генерирането на множеството на Манделброт като задача с
паралелизъм по данни. Сравнени са три схеми за декомпозиция: последователни
редици, раздаване на следващата свободна работа и редуване на редиците. В
статията е използван MPI и обмен на съобщения. Полезното за настоящия проект е
ясното разграничение между блоково, циклично и динамично разпределяне.

### Източник [2]

Статията сравнява последователна C++ версия с MPI и OpenMP реализации върху
машина със споделена памет. Изследвани са различни граници на итерациите, брой
процесори и OpenMP стратегии `static`, `dynamic` и `guided`. Авторът записва
измерванията в CSV файл и генерира графики автоматично. Това е близко до
експерименталната постановка на настоящия проект.

### Източник [3]

Авторите също сравняват MPI и OpenMP реализации на алгоритъма за Манделброт и
провеждат тестове за производителност. Източникът е полезен като независимо
потвърждение, че задачата е подходящ учебен пример за сравнение между модели за
паралелна обработка.

### Източници [4] и [5]

Източник [4] е техническата основа за избраните C++ примитиви `std::thread`,
`std::mutex` и `std::lock_guard`. Източник [5] не е използван като библиотека в
реализацията, но дава стандартната терминология за статично и динамично
планиране, с която се сравняват режимите в проекта.

