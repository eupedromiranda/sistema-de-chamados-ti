#include "chamado_comum.h"
#include <gtk/gtk.h>

typedef struct {
    Chamado lista[MAX_CHAMADOS];
    int total;
    long ultima_seq_vista;

    GtkWidget *janela;
    GtkWidget *entry_titulo;
    GtkWidget *entry_setor;
    GtkWidget *combo_prioridade;
    GtkWidget *lbl_notificacao;
    GtkTextBuffer *buffer_lista;
} ClienteApp;

static void mostrar_alerta(GtkWindow *pai, const char *mensagem) {
    GtkWidget *dialog = gtk_message_dialog_new(
        pai,
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        GTK_MESSAGE_INFO,
        GTK_BUTTONS_OK,
        "%s",
        mensagem
    );
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

static void atualizar_lista_cliente(ClienteApp *app) {
    carregar_chamados(app->lista, &app->total);
    GString *texto = g_string_new("");
    montar_texto_lista(app->lista, app->total, texto);
    gtk_text_buffer_set_text(app->buffer_lista, texto->str, -1);
    g_string_free(texto, TRUE);
}

static void verificar_novas_notificacoes(ClienteApp *app, gboolean exibir_popup) {
    long seq = 0;
    int id = 0;
    Status st = STATUS_ABERTO;
    char motivo[160] = {0};

    if (!ler_ultima_notificacao(&seq, &id, &st, motivo, sizeof(motivo))) {
        return;
    }

    char banner[260];
    if (st == STATUS_RESOLVIDO) {
        snprintf(banner, sizeof(banner),
                 "Chamado #%d: Seu chamado foi encerrado, obrigado. (Motivo: %s)",
                 id, motivo);
    } else if (st == STATUS_CANCELADO) {
        snprintf(banner, sizeof(banner),
                 "Chamado #%d: Seu chamado foi cancelado, obrigado. (Motivo: %s)",
                 id, motivo);
    } else {
        return;
    }

    gtk_label_set_text(GTK_LABEL(app->lbl_notificacao), banner);

    if (exibir_popup && seq > app->ultima_seq_vista) {
        app->ultima_seq_vista = seq;
        char popup[300];
        if (st == STATUS_RESOLVIDO) {
            snprintf(popup, sizeof(popup),
                     "Seu chamado #%d foi encerrado, obrigado.\n\nJustificativa da TI: %s",
                     id, motivo);
        } else {
            snprintf(popup, sizeof(popup),
                     "Seu chamado #%d foi cancelado, obrigado.\n\nJustificativa da TI: %s",
                     id, motivo);
        }
        mostrar_alerta(GTK_WINDOW(app->janela), popup);
    }
}

static gboolean timer_sincronizar_cliente(gpointer user_data) {
    ClienteApp *app = (ClienteApp *)user_data;
    atualizar_lista_cliente(app);
    verificar_novas_notificacoes(app, TRUE);
    return G_SOURCE_CONTINUE;
}

static void ao_clicar_abrir_chamado(GtkWidget *botao, gpointer user_data) {
    (void)botao;
    ClienteApp *app = (ClienteApp *)user_data;

    const char *titulo = gtk_entry_get_text(GTK_ENTRY(app->entry_titulo));
    const char *setor = gtk_entry_get_text(GTK_ENTRY(app->entry_setor));

    if (texto_esta_vazio(titulo) || texto_esta_vazio(setor)) {
        mostrar_alerta(GTK_WINDOW(app->janela), "Preencha o problema e o setor antes de abrir.");
        return;
    }

    int idx = gtk_combo_box_get_active(GTK_COMBO_BOX(app->combo_prioridade));
    Prioridade prio = PRIORIDADE_BAIXA;
    if (idx == 1) prio = PRIORIDADE_MEDIA;
    else if (idx == 2) prio = PRIORIDADE_URGENTE;

    carregar_chamados(app->lista, &app->total);
    if (adicionar_chamado(app->lista, &app->total, titulo, setor, prio)) {
        salvar_chamados(app->lista, app->total);
        gtk_entry_set_text(GTK_ENTRY(app->entry_titulo), "");
        gtk_entry_set_text(GTK_ENTRY(app->entry_setor), "");
        atualizar_lista_cliente(app);
    }
}

static void ativar_cliente(GtkApplication *gtk_app, gpointer user_data) {
    ClienteApp *app = (ClienteApp *)user_data;

    GtkWidget *janela = gtk_application_window_new(gtk_app);
    gtk_window_set_title(GTK_WINDOW(janela), "Cliente - Abrir e Acompanhar Chamados");
    gtk_window_set_default_size(GTK_WINDOW(janela), 680, 420);
    app->janela = janela;

    GtkWidget *box_principal = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(box_principal), 14);
    gtk_container_add(GTK_CONTAINER(janela), box_principal);

    GtkWidget *box_topo = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(box_principal), box_topo, FALSE, FALSE, 0);

    app->entry_titulo = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->entry_titulo), "Ex: Sem acesso ao sistema");
    gtk_box_pack_start(GTK_BOX(box_topo), app->entry_titulo, TRUE, TRUE, 0);

    app->entry_setor = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->entry_setor), "Setor");
    gtk_entry_set_width_chars(GTK_ENTRY(app->entry_setor), 15);
    gtk_box_pack_start(GTK_BOX(box_topo), app->entry_setor, FALSE, FALSE, 0);

    app->combo_prioridade = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->combo_prioridade), "Baixa");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->combo_prioridade), "Media");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->combo_prioridade), "Urgente");
    gtk_combo_box_set_active(GTK_COMBO_BOX(app->combo_prioridade), 0);
    gtk_box_pack_start(GTK_BOX(box_topo), app->combo_prioridade, FALSE, FALSE, 0);

    GtkWidget *btn_abrir = gtk_button_new_with_label("Abrir chamado");
    g_signal_connect(btn_abrir, "clicked", G_CALLBACK(ao_clicar_abrir_chamado), app);
    gtk_box_pack_start(GTK_BOX(box_topo), btn_abrir, FALSE, FALSE, 0);

    app->lbl_notificacao = gtk_label_new("Aguardando notificacoes da TI...");
    gtk_label_set_xalign(GTK_LABEL(app->lbl_notificacao), 0.0f);
    gtk_box_pack_start(GTK_BOX(box_principal), app->lbl_notificacao, FALSE, FALSE, 0);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_box_pack_start(GTK_BOX(box_principal), scroll, TRUE, TRUE, 0);

    GtkWidget *text_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(text_view), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(text_view), FALSE);
    app->buffer_lista = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));
    gtk_container_add(GTK_CONTAINER(scroll), text_view);

    /* Marca a notificacao ja existente ao abrir para nao repetir popup antigo */
    long seq_inicial = 0;
    int dummy_id = 0;
    Status dummy_st = STATUS_ABERTO;
    char dummy_motivo[160] = {0};
    if (ler_ultima_notificacao(&seq_inicial, &dummy_id, &dummy_st, dummy_motivo, sizeof(dummy_motivo))) {
        app->ultima_seq_vista = seq_inicial;
    }

    atualizar_lista_cliente(app);
    verificar_novas_notificacoes(app, FALSE);
    g_timeout_add(1000, timer_sincronizar_cliente, app);

    gtk_widget_show_all(janela);
}

int main(int argc, char **argv) {
    ClienteApp app = {0};
    GtkApplication *gtk_app = gtk_application_new("org.pedro.chamadoti.cliente", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(gtk_app, "activate", G_CALLBACK(ativar_cliente), &app);

    int status = g_application_run(G_APPLICATION(gtk_app), argc, argv);
    g_object_unref(gtk_app);
    return status;
}
