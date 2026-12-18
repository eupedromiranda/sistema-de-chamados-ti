#ifndef CHAMADO_COMUM_H
#define CHAMADO_COMUM_H

#include <glib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_CHAMADOS 100
#define ARQUIVO_CHAMADOS "chamados.dat"
#define ARQUIVO_NOTIFICACAO "notificacao.txt"

typedef enum {
    PRIORIDADE_BAIXA = 1,
    PRIORIDADE_MEDIA = 2,
    PRIORIDADE_URGENTE = 3
} Prioridade;

typedef enum {
    STATUS_ABERTO = 0,
    STATUS_EM_ANDAMENTO = 1,
    STATUS_RESOLVIDO = 2,
    STATUS_CANCELADO = 3
} Status;

typedef struct {
    int id;
    char titulo[80];
    char setor[40];
    Prioridade prioridade;
    Status status;
    char justificativa[160];
} Chamado;

static inline const char* nome_prioridade(Prioridade p) {
    switch (p) {
        case PRIORIDADE_URGENTE: return "Urgente";
        case PRIORIDADE_MEDIA:   return "Media";
        default:                 return "Baixa";
    }
}

static inline const char* nome_status(Status s) {
    switch (s) {
        case STATUS_EM_ANDAMENTO: return "Em andamento";
        case STATUS_RESOLVIDO:    return "Resolvido";
        case STATUS_CANCELADO:    return "Cancelado";
        default:                  return "Aberto";
    }
}

static inline int salvar_chamados(const Chamado *lista, int total) {
    FILE *fp = fopen(ARQUIVO_CHAMADOS, "wb");
    if (!fp) return 0;

    fwrite(&total, sizeof(int), 1, fp);
    if (total > 0) {
        fwrite(lista, sizeof(Chamado), (size_t)total, fp);
    }
    fclose(fp);
    return 1;
}

static inline int carregar_chamados(Chamado *lista, int *total) {
    FILE *fp = fopen(ARQUIVO_CHAMADOS, "rb");
    if (!fp) {
        *total = 0;
        return 0;
    }

    int lidos_total = 0;
    if (fread(&lidos_total, sizeof(int), 1, fp) != 1 || lidos_total < 0 || lidos_total > MAX_CHAMADOS) {
        fclose(fp);
        *total = 0;
        return 0;
    }

    size_t qtd = fread(lista, sizeof(Chamado), (size_t)lidos_total, fp);
    fclose(fp);
    *total = (int)qtd;
    return 1;
}

static inline int adicionar_chamado(Chamado *lista, int *total, const char *titulo, const char *setor, Prioridade prioridade) {
    if (*total >= MAX_CHAMADOS) return 0;

    int proximo_id = (*total > 0) ? (lista[*total - 1].id + 1) : 1;
    Chamado *c = &lista[*total];

    c->id = proximo_id;
    snprintf(c->titulo, sizeof(c->titulo), "%s", titulo);
    snprintf(c->setor, sizeof(c->setor), "%s", setor);
    c->prioridade = prioridade;
    c->status = STATUS_ABERTO;
    c->justificativa[0] = '\0';

    (*total)++;
    return 1;
}

static inline int buscar_indice_por_id(const Chamado *lista, int total, int id) {
    for (int i = 0; i < total; i++) {
        if (lista[i].id == id) {
            return i;
        }
    }
    return -1;
}

static inline int texto_esta_vazio(const char *str) {
    if (!str) return 1;
    for (size_t i = 0; str[i] != '\0'; i++) {
        if (!g_ascii_isspace((gchar)str[i])) {
            return 0;
        }
    }
    return 1;
}

/* Grava uma notificacao simples para o cliente ler:
   formato: seq|id|status|motivo */
static inline void registrar_notificacao(int id_chamado, Status status_final, const char *motivo) {
    long seq = 1;
    FILE *ler = fopen(ARQUIVO_NOTIFICACAO, "r");
    if (ler) {
        long seq_atual = 0;
        if (fscanf(ler, "%ld|", &seq_atual) == 1 && seq_atual > 0) {
            seq = seq_atual + 1;
        }
        fclose(ler);
    }

    FILE *gravar = fopen(ARQUIVO_NOTIFICACAO, "w");
    if (!gravar) return;

    char motivo_limpo[160];
    snprintf(motivo_limpo, sizeof(motivo_limpo), "%s", motivo);
    for (size_t i = 0; motivo_limpo[i] != '\0'; i++) {
        if (motivo_limpo[i] == '\n' || motivo_limpo[i] == '\r' || motivo_limpo[i] == '|') {
            motivo_limpo[i] = ' ';
        }
    }

    fprintf(gravar, "%ld|%d|%d|%s\n", seq, id_chamado, (int)status_final, motivo_limpo);
    fclose(gravar);
}

static inline int ler_ultima_notificacao(long *seq, int *id_chamado, Status *status_final, char *motivo, size_t tam_motivo) {
    FILE *fp = fopen(ARQUIVO_NOTIFICACAO, "r");
    if (!fp) return 0;

    long s = 0;
    int id = 0;
    int st = 0;
    char buf[200] = {0};

    if (!fgets(buf, sizeof(buf), fp)) {
        fclose(fp);
        return 0;
    }
    fclose(fp);

    char *p1 = strchr(buf, '|');
    if (!p1) return 0;
    *p1 = '\0';
    s = atol(buf);

    char *p2 = strchr(p1 + 1, '|');
    if (!p2) return 0;
    *p2 = '\0';
    id = atoi(p1 + 1);

    char *p3 = strchr(p2 + 1, '|');
    if (!p3) return 0;
    *p3 = '\0';
    st = atoi(p2 + 1);

    char *fim = p3 + 1;
    size_t len = strlen(fim);
    while (len > 0 && (fim[len - 1] == '\n' || fim[len - 1] == '\r')) {
        fim[--len] = '\0';
    }

    *seq = s;
    *id_chamado = id;
    *status_final = (Status)st;
    snprintf(motivo, tam_motivo, "%s", fim);
    return 1;
}

static inline void montar_texto_lista(const Chamado *lista, int total, GString *saida) {
    g_string_assign(saida, "");
    if (total == 0) {
        g_string_append(saida, "Nenhum chamado cadastrado ainda.\n");
        return;
    }

    for (int i = 0; i < total; i++) {
        const Chamado *c = &lista[i];
        g_string_append_printf(
            saida,
            "#%d | [%s] | %s | Setor: %s | Status: %s",
            c->id,
            nome_prioridade(c->prioridade),
            c->titulo,
            c->setor,
            nome_status(c->status)
        );
        if (c->justificativa[0] != '\0') {
            g_string_append_printf(saida, " | Motivo: %s", c->justificativa);
        }
        g_string_append(saida, "\n");
    }
}

#endif
