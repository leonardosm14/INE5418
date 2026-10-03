// Formatação do documento
#set page(paper: "a4", margin: 2.5cm)
#set par(justify: true, leading: 1em, first-line-indent: (amount: 1.5em, all: true))
#set text(font: "New Computer Modern", lang: "pt")
#set heading(numbering: "1.")
#show heading: set block(above: 2.5em, below: 1.5em)
#show link: set text(fill: blue.darken(50%))
#show figure: it => {
  if it.has("caption") {
    it.caption
  }
  it.body
}
#set math.equation(numbering: "1.")

// Folha de capa
#include "sec/capa.typ"
#pagebreak()

// Sumário
#outline(title: [Sumário])
#pagebreak()

// Numeração de página
#counter(page).update(1)
#set page(numbering: "1")

// Seções
#include "sec/intro.typ"

// Arquitetura
#include "sec/arquitetura.typ"

// Retransmissão
#include "sec/retransmissao.typ"

// Testes
#include "sec/testes.typ"

// TCP
#include "sec/tcp.typ"

= Uso de Inteligência Artificial

Este trabalho fez uso de Inteligência Artificial Generativa, em específico do modelo `Claude Sonnet 5`, a fim de auxiliar na refatoração de código e para redigir e formatar este relatório. Porém, todas decisões técnicas e de organização foram implementadas e validadas por mim.

#bibliography("sec/refs.bib", title: "Referências Bibliográficas", style: "associacao-brasileira-de-normas-tecnicas")