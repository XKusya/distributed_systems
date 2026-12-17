#let trace = csv("/task1/task1_bus.csv", delimiter: ";").slice(1)
#let start(row) = int(row.at(0))
#let finish(row) = int(row.at(1))
#let duration(row) = finish(row) - start(row)
#let rank(row) = int(row.at(3))

#let requests = trace.filter(row => row.at(2) == "REQUEST")
#let replies = trace.filter(row => row.at(2) == "REPLY")
#let transfers = trace.filter(row => row.at(2) in ("REQUEST", "REPLY"))
#let sections = trace.filter(row => row.at(2) == "CS")
#let idle = trace.filter(row => row.at(2) == "IDLE")

#let request-time = requests.map(duration).sum()
#let reply-time = replies.map(duration).sum()
#let busy-time = request-time + reply-time
#let last-message = finish(transfers.last())
#let last-exit = calc.max(..sections.map(finish))
#let remaining = transfers.filter(row => finish(row) > last-exit).len()
