#set document(title: "Отчёт по практическому заданию", author: "Аскер Масумов")
#set page(paper: "a4", margin: 2cm, numbering: "1")
#set text(lang: "ru", size: 12pt)
#set par(justify: true, first-line-indent: 1.25cm, spacing: 0.6em)
#set heading(numbering: "1.")
#set page(footer: context align(center)[#counter(page).display("1")])

#align(center)[
  #text(size: 14pt)[МГУ имени М. В. Ломоносова] \
  #text(size: 13pt)[Факультет вычислительной математики и кибернетики]

  #v(3cm)

  #text(size: 18pt, weight: "bold")[Отчёт по практическому заданию]

  #v(0.5cm)

  #text(size: 14pt)[Распределённые системы]

  #v(2cm)

  Вариант: 810
]

#v(2cm)

#align(right)[
  Аскер Масумов \
  428, кафедра СП
]

#v(2cm)

#align(center)[Москва, #datetime.today().year() г.]

#pagebreak()

= Цель работы

Кратко укажите цель практического задания.

= Задание

Перечислите, что требовалось реализовать или исследовать.

= Реализация

Опишите выбранный алгоритм и основные решения. Здесь можно вставить формулы, таблицы и рисунки.

// Пример формулы:
// $ epsilon = max_(i,j) |u_(i,j) - u_(i,j)^(k-1)| $

// Пример рисунка (положите файл в report/images/):
// #figure(image("images/result.png", width: 80%), caption: [Результат работы программы])

= Результаты

Приведите результаты запусков, измерения времени или сравнение вариантов.

#table(
  columns: (1fr, 1fr),
  inset: 8pt,
  stroke: 0.5pt,
  [Запуск], [Результат],
  [1], [Укажите результат],
)

= Вывод

Кратко сформулируйте, что было сделано и к каким выводам вы пришли.
