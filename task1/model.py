import csv
import sys
from typing import NamedTuple

PROCESS_COUNT = 16
REQUEST, REPLY = 0, 1
COST = {REQUEST: 108, REPLY: 100}
HEADER = (
    "Начало", "Конец", "Событие", "Источник или ранг КС",
    "Получатель", "Тег", "Номер у источника", "Выдача отправки",
    "Выдача приёма", "Готовность передачи",
)


class Message(NamedTuple):
    sent: int
    src: int
    dst: int
    tag: int
    number: int


def simulate():
    ranks = range(PROCESS_COUNT)
    keys = [(100 if rank == 7 else 0, rank) for rank in ranks]
    waiting = [set(ranks) - {rank} for rank in ranks]
    deferred = [set() for _ in ranks]
    remaining_requests = [PROCESS_COUNT - 1 for _ in ranks]
    state = ["WANTED" for _ in ranks]
    receive_ready = [0 for _ in ranks]
    numbers = [0 for _ in ranks]
    pending = []
    exits = []
    rows = []
    now = 0

    def send(src, dst, tag, sent):
        numbers[src] += 1
        pending.append(Message(sent, src, dst, tag, numbers[src]))

    def priority(msg):
        ready = max(msg.sent, receive_ready[msg.dst])
        return ready, msg.src, msg.dst, msg.tag, msg.number

    for src in ranks:
        for dst in ranks:
            if src != dst:
                send(src, dst, REQUEST, 0)

    while pending or exits:
        # Освобождения КС могут происходить во время передачи по шине.
        if exits and min(exits)[0] <= now:
            end, rank = min(exits)
            exits.remove((end, rank))
            state[rank] = "RELEASED"
            receive_ready[rank] = end if remaining_requests[rank] else float("inf")
            for dst in sorted(deferred[rank]):
                send(rank, dst, REPLY, end)
            deferred[rank].clear()
            continue

        msg = min(pending, key=priority, default=None)
        start = max(now, priority(msg)[0]) if msg else float("inf")

        # Если КС закончится раньше очередной передачи, сначала
        # обработаем выход: могут появиться новые готовые сообщения.
        if exits and min(exits)[0] <= start:
            end = min(exits)[0]
            if end > now and (pending or any(deferred)):
                rows.append((now, end, "IDLE", "", "", "", "", "", "", ""))
            now = end
            continue

        if start > now:
            rows.append((now, start, "IDLE", "", "", "", "", "", "", ""))

        pending.remove(msg)
        end = start + COST[msg.tag]
        src, dst = msg.src, msg.dst
        name = "REQUEST" if msg.tag == REQUEST else "REPLY"
        rows.append((start, end, name, src, dst, msg.tag, msg.number,
                     msg.sent, receive_ready[dst], priority(msg)[0]))
        now = end
        receive_ready[dst] = end

        if msg.tag == REQUEST:
            remaining_requests[dst] -= 1
            if state[dst] == "HELD" or (state[dst] == "WANTED" and keys[dst] < keys[src]):
                deferred[dst].add(src)
            else:
                send(dst, src, REPLY, end)
        else:
            waiting[dst].remove(src)
            if not waiting[dst]:
                state[dst] = "HELD"
                cs_end = end + 20 + 10 * (dst % 4)
                exits.append((cs_end, dst))
                receive_ready[dst] = float("inf")
                rows.append((end, cs_end, "CS", dst, "", "", "", "", "", ""))

        if state[dst] == "RELEASED" and not remaining_requests[dst]:
            receive_ready[dst] = float("inf")

    assert all(value == "RELEASED" for value in state)
    assert not any(waiting) and not any(deferred) and not any(remaining_requests)
    return rows


if __name__ == "__main__":
    rows = simulate()
    sys.stdout.write("\ufeff")
    writer = csv.writer(sys.stdout, delimiter=";")
    writer.writerow(HEADER)
    writer.writerows(rows)
