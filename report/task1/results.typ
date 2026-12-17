#import "model-data.typ": busy-time, last-exit, transfers

== Окружение, сборка и запуск MPI-программы
C++11, OpenMPI 5.0.9. MPI собирался в Docker.

Команды для сборки mpi, поднятия контейнера:
```bash
docker compose build mpi
docker compose up -d mpi
docker compose exec -T mpi make -C task1
docker compose exec -T mpi mpirun --allow-run-as-root \
    --oversubscribe -np 16 ./task1/main
```

В ходе выполнения каждый процесс выводит ранг и измеренную длительность
своей КС. После завершения обмена получен следующий итоговый вывод:

```text
No CS overlaps. Entry order: 0 1 2 3 4 5 6 8 9 10 11 12 13 14 15 7
```
Экспериментальный порядок входа совпадает с расчётным.
Пассивный проверяющий не обнаружил пересечений КС.