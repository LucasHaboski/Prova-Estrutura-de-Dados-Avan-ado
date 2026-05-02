# Sistema de Gerenciamento de Eventos Críticos — Cidade Inteligente

Atividade individual com consulta — Disciplina: Estrutura de Dados Avançada  
Autor: Lucas Henrique Haboski

---

## Descrição Geral

Sistema em linguagem C que simula o monitoramento em tempo real de **eventos críticos urbanos** de uma cidade inteligente. O núcleo da aplicação é uma **Árvore AVL** — estrutura de busca binária auto-balanceada — que garante operações de inserção, remoção e busca em **O(log n)** mesmo com grande volume de dados.

### Tipos de eventos monitorados

| Código | Tipo |
|--------|------|
| 1 | Acidente de Trânsito |
| 2 | Falha em Semáforo |
| 3 | Interrupção de Energia |
| 4 | Alagamento |
| 5 | Incêndio |

Cada evento possui: **ID** (chave primária), tipo, nível de severidade (1–5), data/hora, região da cidade e status (Ativo ou Resolvido).

---

## Compilação

### Pré-requisitos

- Compilador C (GCC recomendado)
- Windows: instalar via [MSYS2](https://www.msys2.org/) e executar `pacman -S mingw-w64-ucrt-x86_64-gcc`
- Linux/macOS: GCC já disponível ou instalar com `sudo apt install gcc` / `brew install gcc`

### Comandos

**Windows (MSYS2 — terminal ucrt64):**
```bash
gcc avl_eventos.c -o avl_eventos.exe -Wall -Wextra
./avl_eventos.exe
```

**Linux / macOS:**
```bash
gcc avl_eventos.c -o avl_eventos -Wall -Wextra
./avl_eventos
```

---

## Funcionalidades Implementadas

### Etapa 1 — Gerenciamento da Árvore AVL

- **Inserção** com cálculo de fator de balanceamento e aplicação automática das 4 rotações (LL, RR, LR, RL)
- **Remoção** com regra de negócio: apenas eventos com status `Resolvido` podem ser removidos; rebalanceamento obrigatório após remoção
- **Busca por ID** em O(log n)
- **Contador global de rotações** acumuladas desde o início da execução
- **Métricas**: altura da árvore, total de nós, eventos ativos, fator de balanceamento médio

### Etapa 2 — Consultas Avançadas

| Consulta | Complexidade | Estratégia |
|---|---|---|
| Eventos ativos por intervalo de severidade | O(n) | Percurso em-ordem com filtro (AVL ordenada por ID, não severidade) |
| Relatório por região | O(n) | Percurso em-ordem; resultados já saem ordenados por ID |
| Eventos por intervalo de ID | **O(log n + k)** | Poda de ramos: não desce subárvore esquerda se todo ID lá < idMin; não desce direita se todo ID lá > idMax |

### Etapa 3 — Operações de Atualização e Interface

- **Alterar status** (Ativo → Resolvido): atualiza apenas o campo do nó — nenhuma rotação necessária pois a chave (ID) não muda
- **Atualizar severidade** (somente eventos Ativos): mesma garantia de consistência
- **Menu interativo** com submenus organizados:
  - Cadastro (inserir, remover, alterar status, atualizar severidade)
  - Consultas (por ID, intervalo de severidade, intervalo de ID)
  - Relatórios (em-ordem, por região, métricas, estrutura visual)
- Validação de todas as entradas inválidas; execução contínua até opção de saída

---

## Estrutura do Código

```
avl_eventos.c
│
├── Tipos e estruturas
│   ├── TipoEvento (enum)
│   ├── StatusEvento (enum)
│   ├── DataHora (struct)
│   └── No (struct — nó da AVL)
│
├── Núcleo AVL
│   ├── rotacaoDireita / rotacaoEsquerda
│   ├── balancear (detecta e aplica LL, RR, LR, RL)
│   ├── inserir
│   ├── removerRec / remover
│   └── buscarPorID
│
├── Etapa 2 — Consultas
│   ├── consultaSeveridade
│   ├── consultaRegiao
│   └── consultaIntervaloID
│
├── Etapa 3 — Atualizações
│   ├── alterarStatus
│   └── atualizarSeveridade
│
├── Testes automatizados (Testes 1–9)
│
└── Interface de menu interativo
```

---

## Relatório Técnico — Resultados dos Testes

### Teste 1 — Inserção e Balanceamento

Inserção de IDs `10, 20, 30, 40, 50, 25` (ordem que causaria lista encadeada sem AVL):

```
Inserido ID=10 | Raiz: 10 | Altura: 1 | FB: 0
Inserido ID=20 | Raiz: 10 | Altura: 2 | FB: -1
Inserido ID=30 | Raiz: 20 | Altura: 2 | FB: 0   ← rotação RR
Inserido ID=40 | Raiz: 20 | Altura: 3 | FB: -1
Inserido ID=50 | Raiz: 20 | Altura: 3 | FB: -1  ← rotação RR
Inserido ID=25 | Raiz: 30 | Altura: 3 | FB: 0   ← rotações LR
```

Árvore final (estrutura visual, rotada 90°):
```
                [ID:50 h:1 fb:0]
        [ID:40 h:2 fb:-1]
[ID:30 h:3 fb:0]
                [ID:25 h:1 fb:0]
        [ID:20 h:2 fb:0]
                [ID:10 h:1 fb:0]
```
**Rotações realizadas:** 4 — em-ordem saiu em ordem crescente correta.

---

### Teste 4 — Verificação dos 4 Tipos de Rotação

| Caso | Sequência de inserção | Rotação aplicada | Raiz resultante |
|---|---|---|---|
| LL | 30, 20, 10 | Simples direita | 20 ✅ |
| RR | 10, 20, 30 | Simples esquerda | 20 ✅ |
| LR | 30, 10, 20 | Dupla esq-dir | 20 ✅ |
| RL | 10, 30, 20 | Dupla dir-esq | 20 ✅ |

---

### Teste 3 — Remoção com Regra de Negócio

```
Tentando remover ID=30 (ATIVO):
  Erro: evento ID 30 esta ATIVO. Apenas eventos RESOLVIDOS podem ser removidos.
  → Bloqueado corretamente

Removendo ID=20 (RESOLVIDO, 2 filhos):
  Removido com sucesso. Altura: 3 | FB raiz: 0
  → Sucessor in-order copiado sem verificar status (operação estrutural interna)

Tentando remover ID=999 (inexistente):
  Evento com ID 999 nao encontrado.
```

---

### Teste 6 — Consulta por Intervalo de Severidade

Árvore com 12 eventos (9 ativos, 3 resolvidos):

| Filtro | Eventos retornados | Total |
|---|---|---|
| Severidade 3–5, ATIVOS | IDs 20, 50, 60, 80, 90, 110 | 6 |
| Severidade 1–2, ATIVOS | IDs 10, 40, 120 | 3 |
| Severidade = 5, ATIVOS | IDs 60, 110 | 2 |
| Severidade 6–9 (inválido) | — | 0 |

IDs 30, 70, 100 (RESOLVIDOS) foram corretamente ignorados.

---

### Teste 8 — Busca por Intervalo de ID (com poda)

| Intervalo | Total encontrado | Observação |
|---|---|---|
| [40, 90] | 6 | Inclui RESOLVIDO ID=70 |
| [1, 30] | 3 | Fronteiras inclusas |
| [200, 300] | 0 | Ramo direito podado na raiz |
| [120, 120] | 1 | Busca pontual via poda dupla |

---

### Teste 9 — Operações de Atualização

| Operação | Resultado | Consistência da árvore |
|---|---|---|
| `alterarStatus(ID=20)` ATIVO→RESOLVIDO | ✅ | Nenhuma rotação — ID não muda |
| `alterarStatus(ID=30)` já RESOLVIDO | Bloqueado ✅ | — |
| `alterarStatus(ID=99)` inexistente | Erro ✅ | — |
| `atualizarSeveridade(ID=10, 3→5)` | ✅ | Nenhuma rotação — ID não muda |
| `atualizarSeveridade(ID=30)` RESOLVIDO | Bloqueado ✅ | — |
| Severidade 0 e 6 (inválidas) | Bloqueado ✅ | — |

**Após todos os testes:** altura, fator de balanceamento e ordem da árvore preservados integralmente.

---

## Decisões Técnicas Relevantes

**Separação da remoção em `removerRec` com flag `verificarStatus`**  
Ao remover um nó com dois filhos, o algoritmo precisa deletar o sucessor in-order como operação estrutural. Essa deleção interna não pode verificar o status do sucessor (ele pode ser ATIVO), por isso a função interna recebe `verificarStatus=0`. A verificação de negócio acontece apenas na chamada pública `remover()`.

**Atualizações sem rebalanceamento**  
Status e severidade não são a chave de ordenação da AVL (que é o ID). Alterar esses campos nunca quebra a propriedade BST nem o balanceamento — zero rotações adicionais.

**Poda na busca por intervalo de ID**  
A consulta `consultaIntervaloID` é a única que aproveita a estrutura da AVL para descartar subárvores: se `raiz->id > idMin`, há potencial na subárvore esquerda; se `raiz->id < idMax`, há potencial na direita. Complexidade: O(log n + k).
