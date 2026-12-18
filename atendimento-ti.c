#include "chamado_comum.h"
#include <gtk/gtk.h>

typedef struct {
    Chamado lista[MAX_CHAMADOS];
    int total;

    GtkWidget *janela_ti;
    GtkWidget *entry_id_acao;
    GtkTextBuffer *buffer_ti;

    GtkWidget *janela_justificativa;
    GtkWidget *entry_justificativa;
    int id_chamado_alvo;
    Status novo_status_alvo;
} TiApp;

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

static void atualizar_lista_ti(TiApp *app) {
    carregar_chamados(app->lista, &app->total);
    GString *texto = g_string_new("");
    montar_texto_lista(app->lista, app->total, texto);
    gtk_text_buffer_set_text(app->buffer_ti, texto->str, -1);
    g_string_free(texto, TRUE);
}

static gboolean timer_sincronizar_ti(gpointer user_data) {
    atualizar_lista_ti((TiApp *)user_data);
    return G_SOURCE_CONTINUE;
}

static void ao_confirmar_justificativa(GtkWidget *botao, gpointer user_data) {
    (void)botao;
    TiApp *app = (TiApp *)user_data;

    const char *motivo = gtk_entry_get_text(GTK_ENTRY(app->entry_justificativa));
    if (texto_esta_vazio(motivo)) {
        mostrar_alerta(GTK_WINDOW(app->janela_justificativa), "Digite uma justificativa para continuar.");
        return;
    }

    char motivo_copia[160];
    snprintf(motivo_copia, sizeof(motivo_copia), "%s", motivo);

    carregar_chamados(app->lista, &app->total);
    int idx = buscar_indice_por_id(app->lista, app->total, app->id_chamado_alvo);
    if (idx >= 0) {
        app->lista[idx].status = app->novo_status_alvo;
        snprintf(app->lista[idx].justificativa, sizeof(app->lista[idx].justificativa), "%s", motivo_copia);
        salvar_chamados(app->lista, app->total);
        registrar_notificacao(app->id_chamado_alvo, app->novo_status_alvo, motivo_copia);
        atualizar_lista_ti(app);
    }

    gtk_widget_destroy(app->janela_justificativa);
    app->janela_justificativa = NULL;
    app->entry_justificativa = NULL;
}

static void ao_cancelar_modal_justificativa(GtkWidget *botao, gpointer user_data) {
    (void)botao;
    TiApp *app = (TiApp *)user_data;
    if (app->janela_justificativa) {
        gtk_widget_destroy(app->janela_justificativa);
        app->janela_justificativa = NULL;
        app->entry_justificativa = NULL;
    }
}

static void abrir_janela_justificativa(TiApp *app, int id_chamado, Status novo_status) {
    if (app->janela_justificativa) {
        gtk_window_present(GTK_WINDOW(app->janela_justificativa));
        return;
    }

    app->id_chamado_alvo = id_chamado;
    app->novo_status_alvo = novo_status;

    const char *acao_label = (novo_status == STATUS_RESOLVIDO) ? "Encerrar chamado" : "Cancelar chamado";
    char titulo_janela[110];
    snprintf(titulo_janela, sizeof(titulo_janela), "%s #%d - Justificativa TI", acao_label, id_chamado);

    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), titulo_janela);
    gtk_window_set_default_size(GTK_WINDOW(win), 440, 170);
    gtk_window_set_transient_for(GTK_WINDOW(win), GTK_WINDOW(app->janela_ti));
    gtk_window_set_modal(GTK_WINDOW(win), TRUE);
    app->janela_justificativa = win;

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(box), 14);
    gtk_container_add(GTK_CONTAINER(win), box);

    char msg_topo[150];
    snprintf(msg_topo, sizeof(msg_topo), "Informe o motivo para %s o chamado #%d:",
             (novo_status == STATUS_RESOLVIDO) ? "encerrar" : "cancelar", id_chamado);
    GtkWidget *lbl = gtk_label_new(msg_topo);
    gtk_label_set_xalign(GTK_LABEL(lbl), 0.0f);
    gtk_box_pack_start(GTK_BOX(box), lbl, FALSE, FALSE, 0);

    app->entry_justificativa = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->entry_justificativa), "Ex: Problema resolvido / Solicitante cancelou");
    gtk_box_pack_start(GTK_BOX(box), app->entry_justificativa, FALSE, FALSE, 0);

    GtkWidget *box_botoes = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_halign(box_botoes, GTK_ALIGN_END);
    gtk_box_pack_start(GTK_BOX(box), box_botoes, FALSE, FALSE, 0);

    GtkWidget *btn_voltar = gtk_button_new_with_label("Voltar");
    g_signal_connect(btn_voltar, "clicked", G_CALLBACK(ao_cancelar_modal_justificativa), app);
    gtk_box_pack_start(GTK_BOX(box_botoes), btn_voltar, FALSE, FALSE, 0);

    GtkWidget *btn_confirmar = gtk_button_new_with_label("Confirmar");
    g_signal_connect(btn_confirmar, "clicked", G_CALLBACK(ao_confirmar_justificativa), app);
    gtk_box_pack_start(GTK_BOX(box_botoes), btn_confirmar, FALSE, FALSE, 0);

    gtk_widget_show_all(win);
}

static void preparar_acao_chamado(TiApp *app, Status novo_status) {
    const char *id_txt = gtk_entry_get_text(GTK_ENTRY(app->entry_id_acao));
    if (texto_esta_vazio(id_txt)) {
        mostrar_alerta(GTK_WINDOW(app->janela_ti), "Informe o ID do chamado.");
        return;
    }

    int id = atoi(id_txt);
    carregar_chamados(app->lista, &app->total);
    int idx = buscar_indice_por_id(app->lista, app->total, id);
    if (idx < 0) {
        mostrar_alerta(GTK_WINDOW(app->janela_ti), "Chamado com esse ID nao encontrado.");
        return;
    }

    abrir_janela_justificativa(app, id, novo_status);
}

static void ao_clicar_encerrar(GtkWidget *botao, gpointer user_data) {
    (void)botao;
    preparar_acao_chamado((TiApp *)user_data, STATUS_RESOLVIDO);
}

static void ao_clicar_cancelar_chamado(GtkWidget *botao, gpointer user_data) {
    (void)botao;
    preparar_acao_chamado((TiApp *)user_data, STATUS_CANCELADO);
}

static void ativar_ti(GtkApplication *gtk_app, gpointer user_data) {
    TiApp *app = (TiApp *)user_data;

    GtkWidget *janela = gtk_application_window_new(gtk_app);
    gtk_window_set_title(GTK_WINDOW(janela), "Atendimento TI - Encerrar ou Cancelar Chamados");
    gtk_window_set_default_size(GTK_WINDOW(janela), 680, 420);
    app->janela_ti = janela;

    GtkWidget *box_principal = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(box_principal), 14);
    gtk_container_add(GTK_CONTAINER(janela), box_principal);

    GtkWidget *box_acoes = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(box_principal), box_acoes, FALSE, FALSE, 0);

    GtkWidget *lbl_id = gtk_label_new("ID do chamado:");
    gtk_box_pack_start(GTK_BOX(box_acoes), lbl_id, FALSE, FALSE, 0);

    app->entry_id_acao = gtk_entry_new();
    gtk_entry_set_width_chars(GTK_ENTRY(app->entry_id_acao), 8);
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->entry_id_acao), "Ex: 1");
    gtk_box_pack_start(GTK_BOX(box_acoes), app->entry_id_acao, FALSE, FALSE, 0);

    GtkWidget *btn_encerrar = gtk_button_new_with_label("Encerrar chamado...");
    g_signal_connect(btn_encerrar, "clicked", G_CALLBACK(ao_clicar_encerrar), app);
    gtk_box_pack_start(GTK_BOX(box_acoes), btn_encerrar, FALSE, FALSE, 0);

    GtkWidget *btn_cancelar = gtk_button_new_with_label("Cancelar chamado...");
    g_signal_connect(btn_cancelar, "clicked", G_CALLBACK(ao_clicar_cancelar_chamado), app);
    gtk_box_pack_start(GTK_BOX(box_acoes), btn_cancelar, FALSE, FALSE, 0);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_box_pack_start(GTK_BOX(box_principal), scroll, TRUE, TRUE, 0);

    GtkWidget *text_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(text_view), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(text_view), FALSE);
    app->buffer_ti = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));
    gtk_container_add(GTK_CONTAINER(scroll), text_view);

    atualizar_lista_ti(app);
    g_timeout_add(1000, timer_sincronizar_ti, app);

    gtk_widget_show_all(janela);
}

int main(int argc, char **argv) {
    TiApp app = {0};
    GtkApplication *gtk_app = gtk_application_new("org.pedro.chamadoti.atendimento", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(gtk_app, "activate", G_CALLBACK(ativar_ti), &app);

    int status = g_application_run(G_APPLICATION(gtk_app), argc, argv);
    g_object_unref(gtk_app);
    return status;
}
