# simuladorMVHarvard

Simulador simplificado de uma **Máquina Virtual de Arquitetura Harvard** em C, acompanhado de um **Montador de duas passagens** e um **Ligador (Linker)** com suporte a múltiplos módulos.

Projeto desenvolvido para a disciplina de Programação de Sistemas, cobrindo todo o ciclo de tradução e execução de código Assembly até a execução na Máquina Virtual.

---

## Fluxo de Execução

```text
TESTEmod1.asm ──┐
                ├──▶ [ MONTADOR ] ──▶ mod1.obj / mod2.obj ──▶ [ LIGADOR ] ──▶ programa_ps.txt ──▶ [ MV ] ──▶ Terminal
TESTEmod2.asm ──┘
```

1. **Montador (`MONTADOR.c`):** lê cada arquivo `.asm` em duas passagens (mapeamento de rótulos + tradução numérica) e gera arquivos objeto (`.obj`) divididos nas seções `DEFINICOES`, `USO` e `CODIGO`.
2. **Ligador (`LIGADOR.c`):** une dois módulos `.obj`, calcula os deslocamentos (*offsets*), monta a Tabela Global de Símbolos, reloca saltos internos, resolve referências externas (`-1`) e gera o executável final (`programa_ps.txt`).
3. **Máquina Virtual (`MV.c`):** carrega o executável na memória de código e executa o ciclo **Busca → Decode → Execute** até encontrar `stp` ou um erro de execução.

---

## Características da Arquitetura

* **Memória de Dados:** 64 palavras (inteiros).
* **Memória de Código:** 256 palavras (instruções de 4 campos: `opcode op1 op2 op3`).
* **Registrador `PC`:** *Program Counter*, aponta para a próxima instrução a ser executada.
* **Registradores de Propósito Geral:** 4 registradores (`r0`, `r1`, `r2` e `r3`) usados para armazenamento temporário e operações aritméticas/lógicas.
* **Registrador `DS`:** aponta para o endereço base da memória de dados.
* **Registrador `CS`:** aponta para o endereço base da memória de código.

---

## Conjunto de Instruções (ISA)

| Opcode | Mnemônico | Sintaxe | Descrição |
| :---: | :---: | :--- | :--- |
| `0` | `add` | `add r1 r2` | Soma os registradores: `reg[r1] = reg[r1] + reg[r2]` |
| `1` | `sub` | `sub r1 r2` | Subtrai os registradores: `reg[r1] = reg[r1] - reg[r2]` |
| `2` | `mul` | `mul r1 r2` | Multiplica os registradores: `reg[r1] = reg[r1] * reg[r2]` |
| `3` | `div` | `div r1 r2` | Divide os registradores: `reg[r1] = reg[r1] / reg[r2]` *(trata divisão por zero)* |
| `4` | `mv` | `mv r1 mem` | Carrega da memória de dados para o registrador: `reg[r1] = mem[mem]` |
| `5` | `st` | `st r1 mem` | Salva do registrador na memória de dados: `mem[mem] = reg[r1]` |
| `6` | `br` | `br LABEL` | Salto incondicional para `LABEL` (`pc = destino`) |
| `7` | `beq` | `beq r1 r2 LABEL` | Salta para `LABEL` se `reg[r1] == reg[r2]` |
| `8` | `bgt` | `bgt r1 LABEL` | Salta para `LABEL` se `reg[r1] > 0` |
| `9` | `blt` | `blt r1 LABEL` | Salta para `LABEL` se `reg[r1] < 0` |
| `10` | `out` | `out mem` | Imprime no terminal o valor armazenado em `mem[mem]` |
| `11` | `in` | `in mem` | Lê um valor inteiro do teclado e armazena em `mem[mem]` |
| `12` | `stp` | `stp` | Encerra a execução do programa |

---

## Estrutura do Projeto

```text
.
├── main.c             # Orquestra a chamada do Montador, Ligador e MV
├── MONTADOR.c / .h    # Montador de duas passagens (.asm -> .obj)
├── LIGADOR.c / .h     # Ligador de 2 módulos com relocação (.obj -> .txt)
├── MV.c / .h          # Simulador da Máquina Virtual Harvard
├── TESTEmod1.asm      # Módulo 1 de entrada em Assembly
└── TESTEmod2.asm      # Módulo 2 de entrada em Assembly
```

---

## Como Compilar e Executar

### Pré-requisitos
* Compilador **GCC** (Linux, WSL ou MinGW no Windows).
* Usado no teste: WSL

### Compilação
```bash
gcc main.c MONTADOR.c LIGADOR.c MV.c -o sistema
```

### Execução
No Linux / WSL:
```bash
./sistema
```

No Windows (PowerShell / CMD):
```powershell
.\sistema.exe
```

> **Dica:** Para testar novos programas, basta editar `TESTEmod1.asm` e `TESTEmod2.asm`, salvar e executar `./sistema` novamente (não é necessário recompilar o código C).

---

## Exemplo de Uso (Múltiplos Módulos)

**`TESTEmod1.asm`** — lê dois números, soma e salta para um rótulo externo:
```asm
// Le A (mem 0) e B (mem 1)
in 0
in 1
mv 0 0
mv 1 1

// Se A == B, salta para IGUAIS (no mod2)
beq 0 1 IGUAIS

// Calcula diferenca: r0 = A - B
sub 0 1

// Se r0 > 0 (A > B), salta para MAIOR (no mod2)
bgt 0 MAIOR

// Se r0 < 0 (A < B), salta para MENOR (interno no mod1)
blt 0 MENOR

MENOR:
st 0 2
out 2
br FIM

```

**`TESTEmod2.asm`** — exibe o resultado e encerra:
```asm
IGUAIS:
out 0
br FIM

MAIOR:
st 0 2
out 2
br FIM

FIM:
stp

```

---

## Validações e Tratamento de Erros

* **Montador:** identifica comandos desconhecidos na Etapa 1 e registra referências externas na tabela de `USO`.
* **Ligador:** valida limite máximo de 256 instruções, bloqueia símbolos definidos mais de uma vez e acusa erro para símbolos externos não encontrados.
* **Máquina Virtual:** protege contra divisão por zero e opcodes inválidos durante a execução.

## Modularização e Uso de Arquivos `.h` (Bibliotecas Próprias)

Para manter o código organizado e evitar um único arquivo gigante, o projeto foi dividido em **módulos independentes** que funcionam como bibliotecas próprias em C:

* **Arquivos `.h` (*Headers* / Cabeçalhos):** funcionam como o "cardápio" de cada módulo. Eles declaram apenas a assinatura das funções públicas (`montar`, `ligar` e `executar_mv`) para que o `main.c` saiba que elas existem e quais parâmetros esperam.
* **Arquivos `.c` (Implementação):** guardam a lógica real de cada etapa. As funções e variáveis internas de cada módulo usam o modificador `static`, ficando encapsuladas (privadas) dentro do próprio arquivo para evitar conflitos de nomes na compilação.
* **Integração no `main.c`:** o arquivo principal importa os cabeçalhos locais usando aspas (`#include "MONTADOR.h"`, `#include "LIGADOR.h"`, `#include "MV.h"`), da mesma forma que se importa uma biblioteca padrão como `<stdio.h>`. Na hora de compilar, o `gcc` une todos os `.c` em um único executável.
