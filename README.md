# Sistema de Chamados de TI (C + GTK 3)

Aplicação desktop em **C** com **GTK 3** composta por dois programas que operam de forma integrada por meio de arquivos compartilhados no mesmo diretório: um **cliente** (para abrir e acompanhar chamados) e um **painel de atendimento da TI** (para visualizar, encerrar ou cancelar chamados com justificativa).

## Funcionalidades

* **Lado do Cliente (`cliente`):**
  * Abertura de chamados com problema/título, setor e prioridade (`Baixa`, `Media` ou `Urgente`).
  * Validação de campos obrigatórios para evitar envios vazios ou apenas com espaços em branco.
  * Atualização periódica da lista de chamados a cada 1 segundo.
  * Exibição de banner e popup de notificação quando um chamado é encerrado ou cancelado pela TI (controlado por número de sequência `seq` para evitar repetir alertas antigos).
* **Lado da TI (`atendimento`):**
  * Listagem atualizada dos chamados a cada 1 segundo.
  * Busca de chamado por **ID** para encerrar (`Resolvido`) ou cancelar (`Cancelado`).
  * Janela modal obrigatória para registrar a **justificativa** antes de confirmar a alteração.
  * Persistência do novo status/motivo e registro de notificação para o cliente.

## Estrutura do Projeto

* `chamado_comum.h` — Definições de `Chamado`, `Prioridade` e `Status`, leitura/escrita de `chamados.dat`, registro/leitura de `notificacao.txt` e formatação da lista.
* `cliente.c` — Interface gráfica e lógica do solicitante (`org.pedro.chamadoti.cliente`).
* `atendimento.c` — Interface gráfica e lógica da equipe de TI (`org.pedro.chamadoti.atendimento`).

> **Como os dois programas se comunicam:** não há rede nem banco de dados. Ambos leem e escrevem `chamados.dat` (formato binário) e `notificacao.txt` (linha no formato `seq|id|status|motivo`) na pasta de execução.

## Pré-requisitos

Em sistemas Linux (ex.: Ubuntu/Debian), instale o compilador GCC, `pkg-config` e as bibliotecas de desenvolvimento do **GTK+ 3**:

```bash
sudo apt update
sudo apt install build-essential pkg-config libgtk-3-dev
```

## Como Compilar

Compile os dois executáveis a partir da pasta do projeto:

```bash
gcc -Wall -Wextra -std=c11 cliente.c -o cliente $(pkg-config --cflags --libs gtk+-3.0)
gcc -Wall -Wextra -std=c11 atendimento.c -o atendimento $(pkg-config --cflags --libs gtk+-3.0)
```

## Como Executar

Abra dois terminais na mesma pasta e execute um programa em cada:

**Terminal 1 — Cliente:**
```bash
./cliente
```

**Terminal 2 — Atendimento TI:**
```bash
./atendimento
```

Com as duas janelas abertas lado a lado, abra um chamado no **Cliente** e, em seguida, informe o ID na janela de **Atendimento TI** para encerrá-lo ou cancelá-lo com uma justificativa.

## Limitações Conhecidas e Próximos Passos

* **Acesso concorrente a arquivos:** a sincronização usa *polling* a cada 1 segundo sem bloqueio de arquivo (*file lock*) ou escrita atômica via arquivo temporário + `rename`.
* **Histórico de notificações:** `notificacao.txt` armazena apenas a última notificação; encerramentos muito rápidos no mesmo intervalo podem sobrescrever o aviso anterior.
* **Geração de IDs:** novos IDs são calculados a partir do último item da lista (`lista[*total - 1].id + 1`), o que assume ordem sequencial sem reordenação ou remoção intermediária.
* **Evoluções possíveis:** migrar a persistência para SQLite ou sockets/rede, usar `GtkListBox`/`GtkTreeView` em vez de `GtkTextView` e tratar o sinal `"destroy"` da janela modal de justificativa.
