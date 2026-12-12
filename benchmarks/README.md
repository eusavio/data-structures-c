# Experimentos comparativos de árvores

## Reprodução

Na raiz do projeto, com GCC, GNU Make, Python 3.10 ou superior e Valgrind no
Ubuntu:

```sh
make clean
make all demo test CFLAGS='-std=c11 -Wall -Wextra -Wpedantic -Werror -g'
make sanitize
make memcheck benchmark-memcheck
make benchmark-check
python3 benchmarks/summarize.py --check benchmarks/results/raw.csv benchmarks/results/summary.csv
python3 benchmarks/plot_results.py
```

`make benchmark` apenas compila o executável otimizado. `make benchmark-check`
usa 20, 40 e 80 chaves e uma repetição, verifica 63 registros e deixa os CSVs
oficiais intactos. `make benchmark-memcheck` usa a mesma carga reduzida em
um executável de depuração. No Windows, `mingw32-make benchmark-check PYTHON=python`
usa o relógio monotônico QueryPerformanceCounter.

`summarize.py --check` lê e confere os dois CSVs existentes sem gravá-los.
`plot_results.py` lê o agregado e regenera apenas os dois SVGs em `figures/`.
Para executar uma nova campanha oficial, use `make benchmark-results`.
Esse alvo substitui `results/raw.csv` e `results/summary.csv` após validar a
nova execução. A verificação reduzida e os alvos de memória preservam os CSVs.

Os resultados oficiais foram obtidos em Ubuntu 24.04.5 LTS no WSL 2
(kernel 6.18.58.1, x86-64, Intel Core i7-2600), com GCC 13.3.0 e GNU Make 4.3
extraídos temporariamente dos pacotes Ubuntu. O benchmark usou
`-std=c11 -Wall -Wextra -Wpedantic -Werror -O2` e
`clock_gettime(CLOCK_MONOTONIC)`. A validação de memória em depuração usou
Valgrind 3.22.0. O benchmark informa a resolução nominal do relógio ao iniciar.
As suítes normais e as demonstrações também foram validadas no Windows
com MinGW GCC 6.3.0. Os CSVs oficiais são da campanha no Ubuntu.

## Cargas e medição

Cinco repetições em 100, 1.000 e 5.000 chaves, com sementes 17, 101, 2027,
65537 e 104729. O gerador xorshift32 faz deslocamentos de 13, 17 e 5 bits com
XOR em um estado de 32 bits. Sorteios limitados descartam o excedente antes
do módulo. Fisher–Yates embaralha as listas de chaves. A mesma sequência
pré-gerada é usada pelas três árvores em cada repetição. O primeiro tipo
executado roda ciclicamente com a repetição, o cenário e o tamanho.

| Cenário | Lote medido |
|---|---|
| E01 | Inserção crescente de chaves distintas. |
| E02 | Inserção decrescente de chaves distintas. |
| E03 | Inserção embaralhada de chaves distintas. |
| E04 | Oito passagens de buscas com um acerto e um erro por chave inicial, alternados. |
| E05 | Remoção embaralhada de todas as chaves presentes após a preparação. |
| E06 | Após preparar N chaves, 4N operações em 2N chaves possíveis. Uma inserção, duas buscas e uma remoção a cada quatro operações. Duplicatas e remoções ausentes são contabilizadas. |
| E07 | Uma permutação de 5.000 chaves inserida na mesma árvore em lotes de 100, 900 e 4.000. |

Cada registro tem um intervalo contínuo, sem cronometragem por operação.
O tempo inclui despacho das operações e armazenamento de seus retornos.
Geração, preparação, consultas de altura, validação, saída e destruição ocorrem
fora do intervalo. O modelo de referência usa presença indexada por chave e
confere os retornos, contagens e o percurso ordenado inicial e após cada lote.
Os validadores da AVL e da rubro-negra são executados nas fronteiras dos lotes.
A comparação exata do percurso com o conjunto de referência verifica a ordem
estrita também na ABB.

## Arquivos

- `results/raw.csv` tem 315 registros. Identidade do lote em `scenario`, `tree`,
  `target`, `repetition`, `seed`, `phase` e `order`. A ordem e a repetição
  começam em 1. `target` é o tamanho da carga ou o ponto acumulado.
  `attempts` soma os três tipos de tentativa. `effective` soma inserções efetivas,
  buscas encontradas e remoções efetivas. As colunas por tipo incluem
  duplicatas e remoções ausentes. Buscas ausentes são `search_attempts - found`.
  `initial_count` e `final_count` são os tamanhos antes e depois do lote.
  `initial_height` e `final_height` contam nós no caminho mais longo.
  `elapsed` é o tempo inteiro do lote em nanossegundos, indicado por `unit`.
  `per_attempt` é o tempo médio do lote em nanossegundos por tentativa.
  `validation` registra `ok` para execuções aceitas.
- `results/summary.csv` tem 63 grupos por cenário, fase, tamanho e estrutura,
  com cinco repetições por grupo. Agrega tempo por tentativa com mediana,
  mínimo, máximo e desvio absoluto mediano (MAD), além de mínimo, mediana e
  máximo das alturas inicial e final. A agregação usa o tempo inteiro bruto
  dividido pelas tentativas antes de arredondar.

O gerador e o agregador exigem todas as combinações esperadas e recusam
execuções incompletas ou inválidas antes de gravar os resultados oficiais.
Os tempos incluem os efeitos do escalonamento no WSL, do cache e do alocador.
Tamanhos pequenos amplificam o custo do despacho e a variabilidade. As medidas
caracterizam este ambiente e estas cargas.
