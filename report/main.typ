// Сборка из корня: typst compile --root . report/main.typ report/report.pdf
#set document(title: "Отчёт по курсу «Распределённые системы»", author: "Аскер Масумов")
#set page(paper: "a4", margin: (x: 18mm, y: 22mm), numbering: "1")
#set text(font: "New Computer Modern", size: 12pt, lang: "ru")
#set par(justify: true, leading: 0.65em)
#set heading(numbering: "1.1")
#show heading.where(level: 1): set text(size: 16pt)
#show heading.where(level: 2): set text(size: 14pt)
#show heading.where(level: 3): set text(size: 12pt)
#show raw: set text(font: "DejaVu Sans Mono", size: 9pt)
#set table(stroke: 0.5pt, inset: 5pt)

#align(center)[
  #text(size: 14pt)[МГУ имени М. В. Ломоносова] \
  #text(size: 13pt)[Факультет вычислительной математики и кибернетики]

  #v(3cm)

  #text(size: 18pt, weight: "bold")[Отчёт по практическим заданиям]

  #v(0.5cm)

  #text(size: 14pt)[Распределённые системы]

  #v(2cm)

  Варианты: 
  
  1) 20 Ricart-Agrawala, S(16)
  
  2) 810

  Прошу не пугаться количества страниц.
  Это всё исходники
]

#v(2cm)

#align(right)[
  Аскер Масумов \
  428, кафедра СП
]

#v(2cm)

#align(center)[Москва, #datetime.today().year() г.]

#pagebreak()

#outline(title: [Содержание], depth: 2)

#pagebreak()
= Взаимное исключение. 20 Вариант, Алгоритм Рикарта - Агравалы

#include "task1/algorithm.typ"
#include "task1/analysis.typ"
#include "task1/results.typ"
#pagebreak()
#include "task1/sources.typ"

#pagebreak()
= Отказоустойчивая MPI-программа. Вариант 810

#include "task2/algorithm.typ"
#include "task2/recovery.typ"
#include "task2/results.typ"
#pagebreak()
#include "task2/sources.typ"
