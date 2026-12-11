# Лабораторная работа №4: Длинные работы в workqueue ядра Linux

## Описание
Модуль ядра Linux `tsulab_wq`, демонстрирующий отложенное выполнение длительных многоэтапных задач в контексте рабочих потоков ядра (`kernel worker threads`) с использованием механизма **workqueue**.

Уровень выполнения: **«Hey, Not Too Rough»**.

### Основные особенности реализации:
* При загрузке модуля создаётся собственная очередь работ (`alloc_workqueue`) с флагом `WQ_UNBOUND` и ограничением на параллельное выполнение (`max_active = 2`).
* В очередь помещаются 5 независимых работ (`NUM_WORKS = 5`) со случайным количеством этапов (от 3 до 6), каждый из которых длится 1 секунду (`msleep(1000)`).
* Функция инициализации (`tsulab_init`) завершается немедленно после постановки задач в очередь, не блокируя системный вызов загрузки модуля.
* При выгрузке модуля (`tsulab_exit`) реализована кооперативная отмена оставшихся этапов через атомарный флаг `stop_flag`, ожидание завершения текущих работ (`flush_workqueue`), освобождение динамической памяти (`kfree`) и удаление очереди (`destroy_workqueue`).

## Сборка и запуск

### 1. Сборка модуля
```bash
make
```

### 2. Загрузка модуля
```bash
sudo insmod tsulab_wq.ko
```

### 3. Просмотр журнала ядра
```bash
sudo dmesg -w
```

### 4. Выгрузка модуля
```bash
sudo rmmod tsulab_wq
```

### 5. Очистка файлов сборки
```bash
make clean
```

## Пример работы и вывода в консоль

### Сценарий 1: Полное выполнение всех работ
```text
$ sudo insmod tsulab_wq.ko
$ sudo dmesg | grep tsulab
[ 1420.112045] tsulab: Module loading...
[ 1420.112189] tsulab: All 5 works queued. Init finished immediately.
[ 1420.112210] tsulab: [Work 1] Started (total stages: 4)
[ 1420.112215] tsulab: [Work 1] Executing stage 1/4
[ 1420.112240] tsulab: [Work 2] Started (total stages: 3)
[ 1420.112244] tsulab: [Work 2] Executing stage 1/3
[ 1421.136102] tsulab: [Work 1] Executing stage 2/4
[ 1421.136145] tsulab: [Work 2] Executing stage 2/3
[ 1422.160088] tsulab: [Work 1] Executing stage 3/4
[ 1422.160130] tsulab: [Work 2] Executing stage 3/3
[ 1423.184091] tsulab: [Work 1] Executing stage 4/4
[ 1423.184125] tsulab: [Work 2] Finished all 3 stages!
[ 1423.184150] tsulab: [Work 3] Started (total stages: 5)
[ 1423.184154] tsulab: [Work 3] Executing stage 1/5
[ 1424.208110] tsulab: [Work 1] Finished all 4 stages!
[ 1424.208135] tsulab: [Work 4] Started (total stages: 3)
[ 1424.208139] tsulab: [Work 4] Executing stage 1/3
...
[ 1431.376112] tsulab: [Work 5] Finished all 4 stages!
$ sudo rmmod tsulab_wq
$ sudo dmesg | tail -n 8
[ 1435.501204] tsulab: Module unloading...
[ 1435.501220] tsulab: Summary -> Work 1 completed 4/4 stages
[ 1435.501223] tsulab: Summary -> Work 2 completed 3/3 stages
[ 1435.501226] tsulab: Summary -> Work 3 completed 5/5 stages
[ 1435.501228] tsulab: Summary -> Work 4 completed 3/3 stages
[ 1435.501231] tsulab: Summary -> Work 5 completed 4/4 stages
[ 1435.501310] tsulab: All works finished/cancelled, queue destroyed. Goodbye!
```

### Сценарий 2: Досрочная выгрузка модуля во время выполнения работ
```text
\(sudo insmod tsulab_wq.ko && sleep 2 && sudo rmmod tsulab_wq\) sudo dmesg | tail -n 16
[ 1510.204111] tsulab: Module loading...
[ 1510.204230] tsulab: All 5 works queued. Init finished immediately.
[ 1510.204255] tsulab: [Work 1] Started (total stages: 5)
[ 1510.204260] tsulab: [Work 1] Executing stage 1/5
[ 1510.204281] tsulab: [Work 2] Started (total stages: 4)
[ 1510.204285] tsulab: [Work 2] Executing stage 1/4
[ 1511.228104] tsulab: [Work 1] Executing stage 2/5
[ 1511.228140] tsulab: [Work 2] Executing stage 2/4
[ 1512.210500] tsulab: Module unloading...
[ 1512.252115] tsulab: [Work 1] Cancelled at stage 3/5
[ 1512.252142] tsulab: [Work 2] Cancelled at stage 3/4
[ 1512.252160] tsulab: [Work 3] Started (total stages: 6)
[ 1512.252164] tsulab: [Work 3] Cancelled at stage 1/6
[ 1512.252180] tsulab: [Work 4] Started (total stages: 3)
[ 1512.252183] tsulab: [Work 4] Cancelled at stage 1/3
[ 1512.252198] tsulab: [Work 5] Started (total stages: 4)
[ 1512.252201] tsulab: [Work 5] Cancelled at stage 1/4
[ 1512.252220] tsulab: Summary -> Work 1 completed 2/5 stages
[ 1512.252223] tsulab: Summary -> Work 2 completed 2/4 stages
[ 1512.252226] tsulab: Summary -> Work 3 completed 0/6 stages
[ 1512.252228] tsulab: Summary -> Work 4 completed 0/3 stages
[ 1512.252231] tsulab: Summary -> Work 5 completed 0/4 stages
[ 1512.252305] tsulab: All works finished/cancelled, queue destroyed. Goodbye!
```

