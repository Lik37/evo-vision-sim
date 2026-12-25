# evo-vision-sim

Симулятор эволюции цветового зрения и визуальной мимикрии агентов в дискретной двумерной среде на C++20 и SFML 3.

## Требования

* Компилятор с поддержкой **C++20** (GCC / Clang)
* **CMake** (3.20+)
* **SFML 3** (`sfml-graphics`, `sfml-window`, `sfml-system`)

## Сборка и запуск

```bash
git clone https://github.com/Lik37/evo-vision-sim
cd evo-vision-sim
cmake -B build
cmake --build build

./build/evo-vision-sim
```

## Основные команды

**Главное меню:**
* `new <width> <height>` — создать новый мир заданного размера
* `load <filename>` — загрузить сохранение из файла
* `start` — запустить окно симуляции (на паузе)
* `help` — справка по командам
* `exit` — выход из программы

**Во время сессии:**
* `pause` / `resume` — пауза и продолжение симуляции
* `step [n]` — выполнить `n` тактов вручную
* `speed <tps>` — задать скорость (от `0.01` до `10000` тактов/сек)
* `fill <herb> <pred> <berry>` — заполнить мир случайной популяцией
* `spawn <herb|pred|berry> [x|- y|- [hue]]` — создать сущность в заданной или случайной точке
* `list [n] [herb|pred] [all] [pos] [stamina] [genome|color|friends|enemys|foods]` — вывести список живых существ и сводку
* `find <x> <y>` — найти объект по координатам
* `info <ind>` — подробная информация о существе по индексу
* `kill <ind>` — удалить существо по индексу
* `clear` — очистить мир
* `save <filename>` — сохранить мир в бинарный файл
* `stop` — завершить сессию и вернуться в главное меню

**Управление в окне:**
* **Колесо мыши** — масштаб камеры
* **ЛКМ + перетаскивание** — перемещение по карте
* **Клавиша `G`** — показать/скрыть сетку

## Запуск через Docker

```bash
sudo docker build -t evo-vision-sim .
xhost +local:docker
sudo docker run -it --rm -e DISPLAY=$DISPLAY -v /tmp/.X11-unix:/tmp/.X11-unix evo-vision-sim
```
