# Распределённые системы

Два практических задания ВМК МГУ. У каждого задания свои исходники, Makefile и инструкция по запуску.

| Задание | Что реализовано |
|---|---|
| [1. Рикарт — Агравала](task1/README.md) | Взаимное исключение для 16 MPI-процессов и пассивная проверка интервалов критических секций |
| [2. Доработка MPI-программы](task2/README.md) | Метод Гаусса — Зейделя, вариант 810. Блочный конвейер на C++11, контрольные точки MPI-IO и резервные процессы ULFM |

## Окружение

Из корня репозитория соберите образ и запустите контейнер.

```bash
docker compose build mpi
docker compose up -d mpi
```

Docker скачивает Open MPI 5.0.9, проверяет SHA-256 архива и собирает библиотеку с поддержкой ULFM и ROMIO. Корень репозитория доступен в контейнере как `/workspace`. После правок исходников достаточно повторить сборку нужного задания.

## Сборка и запуск

Команды выполняются на хосте из корня репозитория.

```bash
docker compose exec -T mpi make -C task1
docker compose exec -T mpi mpirun --allow-run-as-root --oversubscribe -np 16 ./task1/main

docker compose exec -T mpi make -C task2
docker compose exec -T mpi mpirun --allow-run-as-root --oversubscribe --with-ft ulfm --mca btl self,tcp --mca io romio341 -np 6 ./task2/main 4098 10 64 2
```

В VS Code откройте корень репозитория и выберите **Ctrl+Shift+P → Tasks: Run Task**. Задачи **Task 1: Собрать и запустить** и **Task 2: Собрать и запустить** автоматически запускают сервис `mpi`. Для настройки IntelliSense выполните **Docker: Обновить заголовки MPI**.

## Отчёт в Typst

Минимальный шаблон находится в `report/main.typ`. Он задаёт формат страницы и содержит титульную страницу и разделы, которые можно заменить своим текстом.

1. В VS Code установите рекомендованное расширение **Tinymist Typst**. 
2. Откройте файл `report/main.typ`.
3. Для предпросмотра нажмите **Ctrl+K V** или выполните через палитру команд (**Ctrl+Shift+P**) команду **Typst Preview: Preview**.
4. Чтобы получить PDF, выполните **Typst Export PDF** из палитры команд или нажмите **Export PDF** над документом.

Расширение включает компиляцию Typst, поэтому отдельную установку Typst и настройку сборки делать не нужно. Если хотите использовать Typst из терминала, установите CLI командой:

Arch:
```bash 
sudo pacman -S typst
```

Ubuntu: (через snap, но можно установить с гитхаб релизов Typst)
```bash 
sudo snap install typst
```

Затем из корня репозитория выполните:

```bash
typst compile report/main.typ report/main.pdf
```

Я