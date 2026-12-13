# Estruturas de Dados em C

Português (Brasil) | [English](README.en.md)

Estruturas de Dados em C é um projeto educacional do portfólio de **Sávio Moreira**. Surgiu de trabalhos individuais das disciplinas de **Estruturas de Dados** e **Estruturas de Dados Avançadas** do curso de Ciência da Computação da **Universidade Federal do Ceará (UFC)**. A modernização posterior separou os algoritmos das árvores de suas demonstrações, introduziu APIs públicas consistentes e acrescentou testes automatizados e experimentos reproduzíveis.

## Implementações

| Estrutura | Características |
|---|---|
| Árvore binária de busca (BST) | Árvore sem balanceamento, com busca ordenada e remoção pelo sucessor. |
| Árvore AVL | Armazena as alturas das subárvores e usa rotações simples ou duplas para manter o balanceamento. |
| Árvore rubro-negra | Usa um nó sentinela preto por árvore, rotações e recoloração. |

Cada API gerencia árvores independentes e opacas de chaves inteiras únicas. Oferece criação, destruição, inserção com resultados distintos para sucesso, duplicidade e falha de alocação, busca, remoção, percurso em ordem com uma função de callback e consulta à altura estrutural. As árvores AVL e rubro-negras também oferecem validadores de invariantes. A altura é o número de nós no caminho mais longo da raiz até uma folha. Assim, uma árvore vazia tem altura zero e uma folha tem altura um. A altura estrutural da árvore rubro-negra exclui o nó sentinela e difere da altura negra usada na validação.

## Estrutura do projeto

```text
include/              Cabeçalhos públicos em C
src/                  Implementações das árvores
tests/                Testes de operações, invariantes e altura
examples/             Uma demonstração por árvore
benchmarks/           Benchmark, scripts de análise e metodologia
benchmarks/results/   Arquivos CSV oficiais com dados brutos e agregados
benchmarks/figures/   Figuras SVG geradas a partir dos dados agregados
```

## Compilação e execução

O projeto usa C11 e GNU Make. Use um compilador compatível com C11, como o GCC. A verificação e a agregação dos resultados dos benchmarks e a geração das figuras exigem Python 3.10 ou posterior. As verificações de memória exigem um ambiente de execução compatível com os sanitizadores do GCC e o Valgrind no Linux.

```sh
make all
make demo
make test
make sanitize
make memcheck
make clean
```

`make sanitize` executa AddressSanitizer, UndefinedBehaviorSanitizer e LeakSanitizer separadamente. `make memcheck` usa compilações de depuração sem sanitizadores. No Windows com MinGW, use `mingw32-make` para a compilação normal, os testes e as demonstrações. Os resultados dos sanitizadores e do Valgrind apresentados a seguir foram obtidos no Ubuntu.

### Exemplo

Salve como `example.c` e compile a partir da raiz do projeto com `cc -std=c11 -Wall -Wextra -Wpedantic -Iinclude example.c src/avl.c -o example`.

```c
#include "avl.h"
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    Avl *tree = avl_create();
    if (tree == NULL) {
        return EXIT_FAILURE;
    }
    if (avl_insert(tree, 20) != AVL_INSERTED ||
        avl_insert(tree, 10) != AVL_INSERTED ||
        avl_insert(tree, 30) != AVL_INSERTED) {
        avl_destroy(tree);
        return EXIT_FAILURE;
    }
    printf("Height: %zu\n", avl_height(tree));
    avl_destroy(tree);
    return EXIT_SUCCESS;
}
```

## Complexidade

Nesta seção, `n` é o número de nós e `h` é a altura estrutural. A tabela apresenta os limites de pior caso dessas implementações.

| Operação | BST | AVL | Rubro-negra |
|---|---|---|---|
| Busca, uma inserção ou uma remoção | O(h), até O(n) | O(log n) | O(log n) |
| Construção pela inserção de n chaves distintas | O(n²) | O(n log n) | O(n log n) |
| Percurso em ordem | Tempo O(n), espaço de pilha O(h) | Tempo O(n), espaço de pilha O(log n) | Tempo O(n), espaço de pilha O(log n) |
| Consulta à altura estrutural | Tempo O(n), memória auxiliar O(h) | Tempo e espaço O(1) | Tempo O(n), espaço de pilha O(log n) |
| Destruição da árvore | Tempo O(n), espaço auxiliar O(1) | Tempo O(n), espaço de pilha O(log n) | Tempo O(n), espaço de pilha O(log n) |

A consulta à altura da BST usa uma pilha explícita para guardar os ramos a visitar e informa falhas de alocação. Como a árvore não é balanceada, a ordem das inserções afeta sua estrutura. Em árvores válidas, os validadores das árvores AVL e rubro-negras executam em tempo O(n) e usam espaço de pilha O(log n).

## Testes e verificações de memória

Os 36 testes automatizados abrangem árvores vazias, chaves duplicadas, casos de remoção, instâncias independentes, alturas estruturais e cargas de trabalho determinísticas verificadas com modelos de referência. As suítes para árvores AVL e rubro-negras também exercitam rotações, verificações de invariantes e falhas de alocação. Todos os 36 testes passaram em uma compilação C11 estrita com `-Wall -Wextra -Wpedantic -Werror` e em execuções separadas com ASan, UBSan, LeakSanitizer e Valgrind no Ubuntu. O benchmark reduzido também foi concluído sob o Valgrind.

## Experimentos

A campanha oficial usou uma compilação otimizada com `-O2` no Ubuntu 24.04.5 LTS via WSL 2, com GCC 13.3.0 e um Intel Core i7-2600. O benchmark gera previamente cargas de trabalho idênticas para cada árvore, alterna a ordem de execução e confere cada operação com um modelo de referência. A duração de cada lote completo é medida com um relógio monotônico. A geração das entradas, a preparação, as verificações de invariantes, as consultas de altura e a limpeza ficam fora do intervalo cronometrado.

A campanha abrange sete cenários com 100, 1.000 e 5.000 chaves, com cinco repetições com sementes fixas por combinação. Foram produzidos 315 registros validados em 63 grupos, totalizando 2.271.000 tentativas de operação. Consulte a [metodologia](benchmarks/README.md), os [registros brutos](benchmarks/results/raw.csv) e os [resultados agregados](benchmarks/results/summary.csv).

### Resultados para o tamanho-alvo de 5.000 chaves

Cada célula apresenta a **mediana de nanossegundos por tentativa / mediana da altura final em nós**.

> Os valores da tabela mantêm a formatação numérica da versão em inglês: ponto como separador decimal e vírgula como separador de milhares, facilitando a comparação direta entre as duas versões.

| Cenário | BST | AVL | Rubro-negra |
|---|---:|---:|---:|
| E01 · Inserção em ordem crescente | 9,048.757 / 5,000 | 116.184 / 13 | 132.082 / 22 |
| E02 · Inserção em ordem decrescente | 8,954.930 / 5,000 | 101.246 / 13 | 115.724 / 22 |
| E03 · Inserção em ordem embaralhada | 99.008 / 28 | 122.985 / 15 | 112.326 / 15 |
| E04 · Buscas bem-sucedidas e malsucedidas | 40.205 / 28 | 36.555 / 15 | 37.167 / 15 |
| E05 · Remoção de chaves presentes | 77.410 / 0 | 104.867 / 0 | 95.148 / 0 |
| E06 · Operações mistas | 86.394 / 33 | 77.150 / 15 | 69.056 / 16 |
| E07 · Inserção acumulada | 84.964 / 28 | 125.484 / 15 | 121.510 / 15 |

O cenário E05 remove todas as chaves e termina com árvores vazias. O cenário E07 mede o lote final de 4.000 inserções em árvores que já contêm 1.000 chaves. A entrada em ordem crescente produziu uma BST de altura 5.000. A entrada embaralhada produziu uma altura mediana de 28 e um tempo mediano de inserção menor que o das árvores balanceadas nessa carga de trabalho.

![Altura final após inserções em ordem crescente com 100, 1.000 e 5.000 chaves, em escala logarítmica no eixo vertical](benchmarks/figures/ascending-height.svg)

![Mediana de nanossegundos por tentativa de inserção de chaves em ordem crescente nos mesmos tamanhos, em escala logarítmica no eixo vertical](benchmarks/figures/ascending-time.svg)

### Reprodução e verificação

```sh
make benchmark
make benchmark-check
make benchmark-memcheck
python3 benchmarks/summarize.py --check benchmarks/results/raw.csv benchmarks/results/summary.csv
python3 benchmarks/plot_results.py
```

Os comandos de verificação preservam os CSVs oficiais. O script de geração de gráficos recria apenas os SVGs. `make benchmark-results` executa uma nova campanha com o mesmo porte da oficial e substitui os dois CSVs de resultados após a validação.

## Limitações e próximos passos

As medições descrevem o hardware, o ambiente WSL, as cargas de trabalho e a sessão usados no experimento. O comportamento do alocador, o cache, o escalonamento e o tamanho dos lotes afetam os tempos medidos. Pequenas diferenças entre medianas exigem mais medições antes de se tirarem conclusões. A BST continua a ter altura linear no pior caso, e seu percurso recursivo usa espaço de pilha proporcional a essa altura. Possíveis extensões para a continuidade do trabalho educacional incluem um percurso iterativo da BST e a repetição do benchmark em Linux nativo com outras distribuições de cargas de trabalho.
