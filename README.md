# TimeProject — модели движения искусственного спутника Земли

Учебный проект на C++20 для расчёта времени, преобразования систем координат, определения положения небесных тел, вычисления ускорений спутника и плотности стандартной атмосферы по ГОСТ 4401-81.

На текущем этапе проект рассчитывает отдельные составляющие ускорения в заданный момент времени. Численное интегрирование орбиты пока не реализовано.

## 1. Структура проекта

```text
TimeProject/
├── CMakeLists.txt
├── include/                # Интерфейсы и шаблонные реализации
│   ├── classTime.h          # Представление времени
│   ├── Scale.h              # Шкалы времени
│   ├── TimeConverter.h      # Преобразование шкал времени
│   ├── Frame.h              # Системы координат
│   ├── FrameConverter.h     # Преобразование систем координат
│   ├── transformation.h    # Преобразование положения и скорости
│   ├── EOP.h                # Параметры вращения Земли
│   ├── Ephemeris.h          # Эфемериды небесных тел
│   ├── celestial_body.h     # Перечисление небесных тел
│   ├── Satellite.h          # Параметры спутника
│   ├── EarthGravity.h       # Гравитация Земли (EGM2008)
│   ├── ThirdBodyGravity.h   # Возмущения от небесных тел
│   ├── GOST4401_81.h        # Плотность атмосферы
│   ├── AtmosphericDrag.h    # Интерфейс атмосферного сопротивления
│   └── TotalAcceleration.h  # Суммирование ускорений
├── src/                    # Реализации и main.cpp
├── data/
│   └── GOST4401_81Raw.hpp  # Табличные высоты и плотности
├── gravity/
│   ├── egm2008.egm
│   └── egm2008.egm.cof
└── lib/
    ├── sofa/
    ├── eigen/
    ├── calceph/
    ├── geographiclib/
    └── de405.bin           # Эфемериды DE405
```

## 2. Единицы измерения и соглашения

| Величина | Единицы / система |
|---|---|
| Положение спутника | м, GCRS |
| Скорость спутника | м/с, GCRS |
| Результирующее ускорение | м/с², GCRS |
| Время для моделей сил | `Time<Scale::TT>` |
| Высота для ГОСТ | м, геометрическая высота |
| Плотность атмосферы | кг/м³ |
| Масса спутника (`mass`) | кг |
| Площадь (`area`) | м² |
| `Cd`, `Cr` | Безразмерные коэффициенты |
| `dut` | с, UT1 − UTC |
| Полярное движение `xp`, `yp` | рад |
| Гравитационный параметр `GM` | м³/с² |

## 3. Подготовка исходных данных

Для расчёта ускорения в заданный момент необходимо определить четыре величины: положение спутника, его скорость, время и физические параметры. Все примеры ниже рассчитаны на размещение в `src/main.cpp`; фрагменты, не содержащие `main()`, можно добавлять внутрь функции `main()` комплексного примера из раздела 5.

### 3.1. Параметры спутника

```cpp
#include "Satellite.h"
#include <Eigen/Dense>

const Satellite sat{
    500.0, // mass: масса, кг
    2.0,   // area: характерная площадь, м²
    2.2,   // Cd: коэффициент сопротивления
    1.0    // Cr: коэффициент солнечного давления
};

const Eigen::Vector3d position(6778137.0, 0.0, 0.0);
const Eigen::Vector3d velocity(0.0, 7670.0, 0.0);
```

Положение отсчитывается от центра Земли, а не от её поверхности. Скорость задаётся в той же системе GCRS. Приведённые параметры соответствуют примеру низкой околоземной орбиты; значения можно заменить собственными. Масса должна быть положительной. В текущих гравитационных моделях `Satellite` передаётся для общего интерфейса, но не влияет на ускорение. `Cd` предназначен для атмосферного сопротивления, а `Cr` — для будущей модели солнечного давления.

### 3.2. Задание времени

```cpp
#include "classTime.h"

const auto utc = Time<Scale::UTC>::fromCalendar(2025, 11, 13, 12, 0, 0.0);
const auto ttFromJD = Time<Scale::TT>::fromJD(2451545.0);
const auto ttFromMJD = Time<Scale::TT>::fromMJD(51544.5);

const auto later = ttFromJD + 60.0;  // через 60 секунд
const double dt = later - ttFromJD; // разность в секундах
```

`fromCalendar` принимает год, месяц, день, час, минуту и секунду. `fromJD` и `fromMJD` принимают юлианскую и модифицированную юлианскую даты соответственно, уже выраженные в выбранной шкале. Выбор `Scale::TT` сам по себе не переводит UTC в TT. Для перехода между шкалами нужен `TimeConverter`.

### 3.3. Преобразование времени и координат

В текущей версии `EOP` ещё не загружает реальные данные. Для учебной демонстрации используется отдельная заглушка (её объявление находится в комплексном примере раздела 5). Создай объекты в следующем порядке:

```cpp
TestEOP eop;
TimeConverter tc(eop);
FrameConverter fc(eop, tc);

const auto tt = tc.convert<Scale::TT>(utc);
const auto tai = tc.convert<Scale::TAI>(utc);
const auto ut1 = tc.convert<Scale::UT1>(utc);
```

`convert<...>` принимает исходное время, а шаблонный параметр определяет требуемую шкалу. `TestEOP` задаёт нулевые DUT1 и полярное движение только для проверки работы программы.

Для перехода из GCRS в ITRS:

```cpp
const auto gcrsToItrs = fc(tt, Frame::ITRS, Frame::GCRS);
const auto [rItrs, vItrs] = gcrsToItrs(position, velocity);

const auto itrsToGcrs = fc(tt, Frame::GCRS, Frame::ITRS);
const auto [rBack, vBack] = itrsToGcrs(rItrs, vItrs);
```

Порядок аргументов `fc`: время, **целевая** система, **исходная** система. При преобразовании скорости учитывается вращение системы координат. Если нужно преобразовать только положение, достаточно вызвать `gcrsToItrs(position)`. Обратное преобразование должно возвращать исходные координаты и скорость с точностью вычислений.

## 4. Модель атмосферы ГОСТ 4401-81

Для получения плотности достаточно передать высоту в метрах. Модель использует готовую таблицу и логарифмическую интерполяцию между соседними узлами:

$$
\rho(h)=\exp\left(\ln\rho_0+\frac{h-h_0}{h_1-h_0}(\ln\rho_1-\ln\rho_0)\right).
$$

Пример отдельной проверки в `src/main.cpp`:

```cpp
#include "GOST4401_81.h"
#include <iostream>

int main() {
    GOST4401_81 atmosphere;
    const double height = 400000.0; // 400 км
    const double rho = atmosphere.getDensity(height);
    std::cout << "Density: " << rho << " kg/m^3\n";
}
```

Ожидаемая плотность по текущей таблице на высоте 400 км: `2.79396e-12 kg/m^3`.

Для получения профиля плотности можно вызывать метод последовательно для разных высот:

```cpp
for (double h = 200000.0; h <= 600000.0; h += 50000.0) {
    std::cout << h / 1000.0 << " km: "
              << atmosphere.getDensity(h) << " kg/m^3\n";
}
```

Передаётся именно высота над поверхностью, а не модуль геоцентрического радиус-вектора. Если известно только положение спутника в GCRS, сначала необходимо определить геометрическую высоту (например, перейти в ITRS и определить высоту над эллипсоидом). Внутри `getDensity()` такие преобразования не выполняются. Массивы высот и плотностей подключаются самой реализацией; вручную передавать их не нужно.

Допустимый диапазон данной реализации — **80–1200 км включительно**. За его пределами метод выбрасывает `std::out_of_range`; для NaN — `std::invalid_argument`. Экстраполяция не выполняется. Модель зависит только от высоты, не учитывает текущую солнечную и геомагнитную активность. ГОСТ 4401-81 используется здесь в рамках учебной задачи, а не как высокоточная модель орбитального торможения.

## 5. Пример использования гравитационных моделей

### 5.1. Комплексный пример

Следующий пример можно временно поместить в `src/main.cpp` вместо исходной демонстрации. Запускать из корня проекта, чтобы были доступны `gravity/` и `lib/de405.bin`. Если рабочая директория другая, укажи корректные пути к каталогу модели EGM2008 и файлу эфемерид. Исходный `main.cpp` использует абсолютный путь к каталогу `gravity` на компьютере разработчика; в примере ниже используется относительный путь.

```cpp
#include "classTime.h"
#include "TimeConverter.h"
#include "FrameConverter.h"
#include "EarthGravity.h"
#include "Ephemeris.h"
#include "ThirdBodyGravity.h"
#include "TotalAcceleration.h"
#include "GOST4401_81.h"
#include "Satellite.h"

#include <Eigen/Dense>
#include <GeographicLib/GravityModel.hpp>
#include <iostream>
#include <tuple>

// Только для демонстрации: DUT1 и полярное движение равны нулю.
// Реальный EOP пока не имеет интерфейса загрузки данных.
struct TestEOP {
    double dut(double) const { return 0.0; }
    std::tuple<double, double> pole(double) const {
        return {0.0, 0.0};
    }
};

int main() {
    TestEOP eop;
    TimeConverter tc(eop);
    FrameConverter fc(eop, tc);

    // Ввод календарного времени UTC и перевод в TT.
    const auto utc = Time<Scale::UTC>::fromCalendar(2025, 11, 13, 12, 0, 0.0);
    const auto tt = tc.convert<Scale::TT>(utc);

    // Начальное состояние в GCRS (СИ).
    const Eigen::Vector3d position(6778137.0, 0.0, 0.0);
    const Eigen::Vector3d velocity(0.0, 7670.0, 0.0);
    const Satellite sat{500.0, 2.0, 2.2, 1.0};

    // Гравитация Земли и возмущения от Солнца и Луны.
    GeographicLib::GravityModel gravity("egm2008", "gravity");
    EarthGravity earth(gravity, fc);
    Ephemeris eph("lib/de405.bin");
    Third_body_gravity third(eph, {celestial_body::Sun, celestial_body::Moon});
    TotalAcceleration total(earth, third);

    const auto aEarth = earth(position, velocity, tt, sat);
    const auto aThird = third(position, velocity, tt, sat);
    const auto aTotal = total(position, velocity, tt, sat);

    // Преобразование положения и скорости в земную систему.
    const auto tr = fc(tt, Frame::ITRS, Frame::GCRS);
    const auto [rItrs, vItrs] = tr(position, velocity);

    // Независимый расчёт плотности на заданной высоте.
    GOST4401_81 atmosphere;
    const double rho = atmosphere.getDensity(400000.0);

    std::cout << "Earth acceleration: " << aEarth.transpose() << " m/s^2\n";
    std::cout << "Third-body acceleration: " << aThird.transpose() << " m/s^2\n";
    std::cout << "Total acceleration: " << aTotal.transpose() << " m/s^2\n";
    std::cout << "ITRS position: " << rItrs.transpose() << " m\n";
    std::cout << "ITRS velocity: " << vItrs.transpose() << " m/s\n";
    std::cout << "Density: " << rho << " kg/m^3\n";
}
```

После изменения `main.cpp` пересобери проект и запусти программу.

В примере `TestEOP` — исключительно тестовая заглушка, не источник реальных данных вращения Земли. Использованная дата должна попадать в диапазон эфемерид DE405. Объекты `eop`, `tc`, `fc`, `gravity` и `eph` должны существовать на протяжении использования зависящих от них моделей.

### 5.2. Гравитация Земли — EarthGravity

```cpp
GeographicLib::GravityModel gravity("egm2008", "gravity");
EarthGravity earth(gravity, fc);
const auto aEarth = earth(position, velocity, tt, sat);
```

Первый аргумент `GravityModel` — имя модели, второй — каталог с файлами `egm2008.egm` и `egm2008.egm.cof` (не путь к одному из файлов). `EarthGravity` переводит положение в ITRS, вычисляет гравитационное ускорение по EGM2008 и возвращает его в GCRS. Результат — `Eigen::Vector3d`, а `aEarth.norm()` даёт модуль ускорения в м/с². Для приведённой низкой орбиты модуль порядка 8,7 м/с².

### 5.3. Эфемериды и гравитация других тел

```cpp
Ephemeris eph("lib/de405.bin");
const auto moon = eph.position(celestial_body::Moon, tt);
const auto sun = eph.position(celestial_body::Sun, tt);
const double gmMoon = eph.get_gm(celestial_body::Moon);
```

`position()` возвращает положение выбранного тела относительно центра Земли в метрах, а `get_gm()` — его гравитационный параметр в м³/с². Для планет используются их барицентры согласно идентификаторам в `Ephemeris.cpp`. Дата должна попадать в интервал доступных эфемерид.

```cpp
Third_body_gravity moonGravity(eph, {celestial_body::Moon});
Third_body_gravity sunMoonGravity(eph, {
    celestial_body::Sun,
    celestial_body::Moon
});

const auto aMoon = moonGravity(position, velocity, tt, sat);
const auto aSunMoon = sunMoonGravity(position, velocity, tt, sat);
```

Список тел задаётся в конструкторе. Для каждого тела вычисляется разность его гравитационных ускорений в точке спутника и в центре Земли; затем результаты складываются. Землю в список добавлять не нужно: её поле рассчитывает `EarthGravity`. Для изменения набора возмущений достаточно изменить список тел.

### 5.4. Суммарное ускорение — TotalAcceleration

```cpp
TotalAcceleration total(earth, sunMoonGravity);
const Eigen::Vector3d acceleration = total(position, velocity, tt, sat);

std::cout << acceleration.transpose() << " m/s^2\n";
std::cout << acceleration.norm() << " m/s^2\n";
```

`TotalAcceleration` принимает объекты моделей в конструкторе и при каждом вызове складывает возвращаемые ими векторы. В данном примере результат — сумма ускорения Земли и возмущений от Солнца и Луны. Все модели получают одинаковое состояние спутника и время TT. Добавлять одну и ту же модель или дважды учитывать одно небесное тело не следует.

Для вычисления ускорения в другой момент передай новые `position`, `velocity` и `tt`. Класс не обновляет состояние спутника самостоятельно: он вычисляет ускорение только в переданной точке. Для получения траектории потребуется отдельный численный интегратор, которого в этой версии нет.

## 6. Основные интерфейсы

| Класс | Использование |
|---|---|
| `Time<Scale>` | `fromCalendar(...)`, `fromJD(jd)`, `fromMJD(mjd)`, `getJd()`, `getMjd()`; прибавление и вычитание секунд |
| `TimeConverter` | `tc.convert<Scale::TT>(utc)`; поддерживаются UTC, UT1, TAI, TT, TCG, TDB, TCB |
| `FrameConverter` | `fc(time, Frame::ITRS, Frame::GCRS)`; аргументы идут в порядке время, целевая система, исходная система |
| `transformation` | `tr(r)` или `tr(r, v)`; обратное преобразование — `tr.inversed()` |
| `Ephemeris` | `eph.position(celestial_body::Moon, tt)` — геоцентрическое положение в метрах; `eph.get_gm(body)` — GM |
| `EarthGravity` | `earth(position, velocity, tt, sat)` |
| `Third_body_gravity` | `third(position, velocity, tt, sat)` |
| `GOST4401_81` | `atmosphere.getDensity(height)` |
| `TotalAcceleration` | `total(position, velocity, tt, sat)` |

В `FrameConverter` пока реализованы только GCRS → ITRS и ITRS → GCRS. Другие переходы, включая переход в ту же систему, вызывать не следует.

## 7. Атмосферное сопротивление (в разработке)

`AtmosphericDrag` предназначен для расчёта ускорения от сопротивления атмосферы. В последнем архиве имеется конструктор и объявление `operator()`, но определение метода ещё отсутствует. Поэтому пока не подключай этот класс к `TotalAcceleration` и не вызывай его метод: это приведёт к ошибке компоновки.

После добавления определения `operator()` предполагаемое использование будет таким:

```cpp
#include "AtmosphericDrag.h"
// Внутри main(), после создания atmosphere, fc, earth и third:
AtmosphericDrag drag(atmosphere, fc);
const auto aDrag = drag(position, velocity, tt, sat);
TotalAcceleration totalWithDrag(earth, third, drag);
const auto aTotalWithDrag = totalWithDrag(position, velocity, tt, sat);
```

Это пример будущего подключения, **не исполняемый пример для текущего архива**. `GOST4401_81` предоставляет плотность, `FrameConverter` — преобразование положения и скорости, а `Satellite` — параметры тела. Предполагается расчёт сопротивления при совместном вращении атмосферы с Землёй и отсутствии ветров. На выходе должен быть вектор ускорения в GCRS.

## 8. Известные ограничения текущей версии

- `EOP`: загрузка фактических данных отсутствует, `pole()` возвращает нули; не используй неинициализированный `EOP` для расчётов.
- `FrameConverter`: поддерживаются только два указанных перехода.
- `Ephemeris.cpp`: вычисляет TDB, но передаёт в CALCEPH исходные компоненты TT; до исправления результаты имеют соответствующую погрешность.
- `classTime.cpp`: возможна потеря точности при преобразовании MJD; физические интервалы через високосную секунду UTC следует определять в TAI.
- `GOST4401_81Raw.hpp`: имеются повторяющиеся высоты и подозрительные значения плотности; таблицу необходимо сверить с оригиналом стандарта перед точными расчётами.
- `AtmosphericDrag`: реализация вычислительного метода ещё не включена в архив.
- Интегратор орбиты и отдельные модели солнечного давления пока отсутствуют; `Cr` зарезервирован для дальнейшего использования.

## 9. Используемые материалы

- ГОСТ 4401-81 «Атмосфера стандартная. Параметры».
- IAU SOFA — преобразования времени и координат.
- CALCEPH и JPL DE405 — эфемериды небесных тел.
- GeographicLib и EGM2008 — модель гравитационного поля Земли.
- Eigen — векторная и матричная алгебра.

