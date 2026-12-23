/* -*- Mode: C++; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */
/*
 *  Copyright (C) 2004 Jun Mukai
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2, or (at your option)
 *  any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 */


#include <gtk/gtk.h>
#include <vector>
#include <algorithm>

#include <scim.h>

#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include "scim_skk_intl.h"

using namespace scim;
using namespace std;

namespace scim_skk {

static void file_selection_clicked_cb (GtkButton *button,
                                       gpointer user_data);
static void dict_type_changed_cb (GtkComboBox *combo,
                                  gpointer user_data);
static void dict_add_dialog_response_cb (GtkDialog *dialog,
                                         gint response,
                                         gpointer userdata);
static void dict_list_add_clicked_cb (GtkButton *button,
                                      gpointer user_data);
static void dict_list_delete_clicked_cb (GtkButton *button,
                                         gpointer user_data);
static void dict_list_up_clicked_cb (GtkButton *button,
                                     gpointer user_data);
static void dict_list_down_clicked_cb (GtkButton *button,
                                       gpointer user_data);

extern bool __have_changed;
extern GtkWidget *__widget_sysdicts;
extern vector<String> __config_sysdicts;

enum DictColumnType {
    DICT_TYPE_COLUMN,  /* string: type of dictionary */
    DICT_NAME_COLUMN,  /* string: dictionary name */
    DICT_N_COLUMNS
};

struct DictionaryConfigWidgets {
    const gchar *title;
    GtkWidget *widget;
    GtkWidget *entry;
    GtkWidget *button;
    GtkWidget *entry2;
};

static String __dict_type_names [] = {
    "DictFile",
    "SKKServ",
    "CDBFile",
    ""
};

static DictionaryConfigWidgets __widgets_dicts [] = {
    {
        _("System Dictionary Path:"),
        NULL,
        NULL,
        NULL,
        NULL
    },
    {
        "",
        NULL,
        NULL,
        NULL,
        NULL
    },
    {
        _("CDB Dictionary Path:"),
        NULL,
        NULL,
        NULL,
        NULL
    },
    {
        "",
        NULL,
        NULL,
        NULL,
        NULL
    }
};

static GtkWidget *__combo_box_dict_types = NULL;

static GtkListStore *__dict_list_store = NULL;


GtkListStore*
dict_list_setup (vector<String> &data)
{
    if (__dict_list_store) {
        gtk_list_store_clear(__dict_list_store);
    } else {
        __dict_list_store = 
            gtk_list_store_new(DICT_N_COLUMNS,
                               G_TYPE_STRING,  /* dict type */
                               G_TYPE_STRING); /* dict name */
    }

    for (int i = 0; i < data.size(); i++) {
        GtkTreeIter treeiter;
        int colon_pos;
        gtk_list_store_append(__dict_list_store, &treeiter);
        colon_pos = data[i].find(':');
        gtk_list_store_set(__dict_list_store, &treeiter,
                           DICT_TYPE_COLUMN,
                           (colon_pos == String::npos)? "DictFile" : data[i].substr(0, colon_pos).data(),
                           DICT_NAME_COLUMN,
                           (colon_pos == String::npos)? data[i].data() : data[i].substr(colon_pos+1, String::npos).data(),
                           -1);
    }
    return __dict_list_store;
}

inline GtkWidget*
dict_list_model_setup (GtkTreeModel *model)
{
    GtkWidget *retval =
        gtk_tree_view_new_with_model(model);
    GtkTreeViewColumn *column;
    GtkCellRenderer *renderer;
    GtkTreeSelection *selection;

    renderer = gtk_cell_renderer_text_new();
    column =
        gtk_tree_view_column_new_with_attributes(_("type"),
                                                 renderer,
                                                 "text", DICT_TYPE_COLUMN,
                                                 NULL);
    gtk_tree_view_append_column(GTK_TREE_VIEW(retval), column);
    column =
        gtk_tree_view_column_new_with_attributes(_("dict name"),
                                                 renderer,
                                                 "text", DICT_NAME_COLUMN,
                                                 NULL);
    gtk_tree_view_append_column(GTK_TREE_VIEW(retval), column);

    selection = gtk_tree_view_get_selection (GTK_TREE_VIEW (retval));
    gtk_tree_selection_set_mode (selection, GTK_SELECTION_SINGLE);

    return retval;
}


inline void
dict_entry_widgets_dictfile_setup (DictionaryConfigWidgets *widgets)
{
    GtkWidget *label;
    widgets->widget = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
    label  = gtk_label_new(widgets->title);
    widgets->entry = gtk_entry_new();
    widgets->button = gtk_button_new_with_label ("...");
    gtk_box_append (GTK_BOX (widgets->widget), label);
    gtk_widget_set_margin_start (label, 4);
    gtk_widget_set_margin_end (label, 4);
    gtk_box_append (GTK_BOX (widgets->widget), widgets->entry);
    gtk_widget_set_hexpand (widgets->entry, TRUE);
    gtk_widget_set_margin_start (widgets->entry, 4);
    gtk_widget_set_margin_end (widgets->entry, 4);
    gtk_box_append (GTK_BOX (widgets->widget), widgets->button);
    gtk_widget_set_margin_start (widgets->button, 4);
    gtk_widget_set_margin_end (widgets->button, 4);
    gtk_label_set_mnemonic_widget (GTK_LABEL (label),
                                   widgets->entry);
    gtk_label_set_mnemonic_widget (GTK_LABEL (label),
                                   widgets->button);
    g_signal_connect ((gpointer) widgets->button, "clicked",
                      G_CALLBACK (file_selection_clicked_cb),
                      widgets);
}

inline void
dict_entry_widgets_skkserv_setup (DictionaryConfigWidgets *widgets)
{
    GtkWidget *hbox, *label;

    widgets->widget = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
    hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_visible(widgets->widget, FALSE);
    label = gtk_label_new(_("Server Name:"));
    gtk_box_append (GTK_BOX (hbox), label);
    gtk_widget_set_margin_start (label, 4);
    gtk_widget_set_margin_end (label, 4);
    widgets->entry = gtk_entry_new();
    gtk_box_append (GTK_BOX (hbox), widgets->entry);
    gtk_widget_set_hexpand (widgets->entry, TRUE);
    gtk_widget_set_margin_start (widgets->entry, 4);
    gtk_widget_set_margin_end (widgets->entry, 4);
    gtk_box_append (GTK_BOX (widgets->widget), hbox);
    gtk_widget_set_margin_top (hbox, 4);
    gtk_widget_set_margin_bottom (hbox, 4);
    hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
    label = gtk_label_new(_("Port Number:"));
    widgets->entry2 = gtk_entry_new();
    gtk_box_append (GTK_BOX (hbox), label);
    gtk_widget_set_margin_start (label, 4);
    gtk_widget_set_margin_end (label, 4);
    gtk_box_append (GTK_BOX (hbox), widgets->entry2);
    gtk_widget_set_hexpand (widgets->entry2, TRUE);
    gtk_widget_set_margin_start (widgets->entry2, 4);
    gtk_widget_set_margin_end (widgets->entry2, 4);
    gtk_box_append (GTK_BOX (widgets->widget), hbox);
    gtk_widget_set_margin_top (hbox, 4);
    gtk_widget_set_margin_bottom (hbox, 4);
}


GtkWidget*
dict_selection_widget_setup (void)
{
    GtkWidget *tree;

    __widget_sysdicts = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
    dict_list_setup(__config_sysdicts);

    /* setup container for dictionaries selection */
    gtk_widget_set_margin_start (__widget_sysdicts, 4);
    gtk_widget_set_margin_end (__widget_sysdicts, 4);
    gtk_widget_set_margin_top (__widget_sysdicts, 4);
    gtk_widget_set_margin_bottom (__widget_sysdicts, 4);

    tree = dict_list_model_setup(GTK_TREE_MODEL(__dict_list_store));


    {
        GtkWidget *hbox, *vbox, *button;
		hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
        gtk_box_append (GTK_BOX (hbox), tree);
        gtk_widget_set_hexpand (tree, TRUE);
        gtk_widget_set_margin_start (tree, 4);
        gtk_widget_set_margin_end (tree, 4);
		vbox = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
        button = gtk_button_new_from_icon_name("go-up-symbolic");
        gtk_box_append (GTK_BOX (vbox), button);
        gtk_widget_set_vexpand (button, TRUE);
        gtk_widget_set_margin_top (button, 4);
        gtk_widget_set_margin_bottom (button, 4);
        g_signal_connect((gpointer) button, "clicked",
                         G_CALLBACK(dict_list_up_clicked_cb),
                         (gpointer) tree);
        button = gtk_button_new_from_icon_name("go-down-symbolic");
        gtk_box_append (GTK_BOX (vbox), button);
        gtk_widget_set_vexpand (button, TRUE);
        gtk_widget_set_margin_top (button, 4);
        gtk_widget_set_margin_bottom (button, 4);
        g_signal_connect((gpointer) button, "clicked",
                         G_CALLBACK(dict_list_down_clicked_cb),
                         (gpointer) tree);
        button = gtk_button_new_with_label(_("Delete"));
        gtk_box_append (GTK_BOX (vbox), button);
        gtk_widget_set_vexpand (button, TRUE);
        gtk_widget_set_margin_top (button, 4);
        gtk_widget_set_margin_bottom (button, 4);
        g_signal_connect((gpointer) button, "clicked",
                         G_CALLBACK(dict_list_delete_clicked_cb),
                         (gpointer) GTK_TREE_VIEW(tree));
        button = gtk_button_new_with_label(_("Add"));
        gtk_box_append (GTK_BOX (vbox), button);
        gtk_widget_set_vexpand (button, TRUE);
        gtk_widget_set_margin_top (button, 12);
        gtk_widget_set_margin_bottom (button, 12);
        g_signal_connect((gpointer) button, "clicked",
                         G_CALLBACK(dict_list_add_clicked_cb),
                         (gpointer) GTK_TREE_VIEW(tree));
        gtk_box_append (GTK_BOX (hbox), vbox);
        gtk_widget_set_margin_start (vbox, 4);
        gtk_widget_set_margin_end (vbox, 4);
        gtk_box_append (GTK_BOX (__widget_sysdicts), hbox);
        gtk_widget_set_margin_top (hbox, 4);
        gtk_widget_set_margin_bottom (hbox, 4);
    }


    return __widget_sysdicts;
}


/* callback functions */

static void
file_dialog_open_finish_cb (GObject      *source,
                            GAsyncResult *result,
                            gpointer      user_data)
{
    GtkWidget *entry = GTK_WIDGET (user_data);
    GFile *file = gtk_file_dialog_open_finish (GTK_FILE_DIALOG (source), result, NULL);

    if (file) {
        char *filename = g_file_get_path (file);
        /* The dictionary dialog may have been closed meanwhile. */
        if (filename && gtk_widget_get_root (entry))
            gtk_editable_set_text (GTK_EDITABLE (entry), filename);
        g_free (filename);
        g_object_unref (file);
    }
    g_object_unref (entry);
}

static void
file_selection_clicked_cb (GtkButton *button,
                           gpointer   user_data)
{
    DictionaryConfigWidgets *data = static_cast <DictionaryConfigWidgets *> (user_data);

    if (data) {
        GtkFileDialog *dialog = gtk_file_dialog_new ();
        GtkRoot *root = gtk_widget_get_root (GTK_WIDGET (button));
        const char *current = gtk_editable_get_text (GTK_EDITABLE (data->entry));

        gtk_file_dialog_set_title (dialog, _(data->title));
        if (current && *current) {
            GFile *file = g_file_new_for_path (current);
            gtk_file_dialog_set_initial_file (dialog, file);
            g_object_unref (file);
        }

        gtk_file_dialog_open (dialog,
                              (root && GTK_IS_WINDOW (root)) ? GTK_WINDOW (root) : NULL,
                              NULL, file_dialog_open_finish_cb,
                              g_object_ref (data->entry));
        g_object_unref (dialog);
    }
}

static void
dict_type_changed_cb (GtkComboBox *combo,
                      gpointer userdata)
{
    gchar *typetext = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT (combo));
    for (int i = 0; __dict_type_names[i] != ""; i++) {
        gtk_widget_set_visible(__widgets_dicts[i].widget,
                               typetext && __dict_type_names[i] == typetext);
    }
    g_free(typetext);
    gtk_editable_set_text (GTK_EDITABLE (__widgets_dicts[0].entry), "");
    gtk_editable_set_text (GTK_EDITABLE (__widgets_dicts[1].entry), "");
    gtk_editable_set_text (GTK_EDITABLE (__widgets_dicts[1].entry2), "1178");
    gtk_editable_set_text (GTK_EDITABLE (__widgets_dicts[2].entry), "");
}

void
dict_list_add_clicked_cb (GtkButton *button,
                          gpointer userdata)
{
    GtkWidget *dialog = GTK_WIDGET(gtk_dialog_new());
    GtkWidget *hbox, *label;

    gtk_window_set_title(GTK_WINDOW(dialog),
                         _("Add new dictionary"));

    hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
    label = gtk_label_new(_("Dictionary Type: "));
    gtk_box_append (GTK_BOX (hbox), label);
    gtk_widget_set_margin_start (label, 4);
    gtk_widget_set_margin_end (label, 4);
    __combo_box_dict_types = gtk_combo_box_text_new();
    for (int i = 0; !__dict_type_names[i].empty(); i++) {
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT (__combo_box_dict_types),
                                  __dict_type_names[i].data());
    }
    g_signal_connect((gpointer) __combo_box_dict_types, "changed",
                     G_CALLBACK(dict_type_changed_cb),
                     NULL);
    gtk_box_append (GTK_BOX (hbox), __combo_box_dict_types);
    gtk_widget_set_margin_start (__combo_box_dict_types, 4);
    gtk_widget_set_margin_end (__combo_box_dict_types, 4);
	gtk_box_append (GTK_BOX (gtk_dialog_get_content_area (GTK_DIALOG (dialog))), hbox);
	gtk_widget_set_margin_top (hbox, 4);
	gtk_widget_set_margin_bottom (hbox, 4);

    /* dictionary file widgets */
    dict_entry_widgets_dictfile_setup(&(__widgets_dicts[0]));
	gtk_box_append (GTK_BOX (gtk_dialog_get_content_area (GTK_DIALOG (dialog))), __widgets_dicts[0].widget);
	gtk_widget_set_margin_top (__widgets_dicts[0].widget, 4);
	gtk_widget_set_margin_bottom (__widgets_dicts[0].widget, 4);

    /* skkserv widgets */
    dict_entry_widgets_skkserv_setup(&__widgets_dicts[1]);
	gtk_box_append (GTK_BOX (gtk_dialog_get_content_area (GTK_DIALOG (dialog))), __widgets_dicts[1].widget);
	gtk_widget_set_margin_top (__widgets_dicts[1].widget, 4);
	gtk_widget_set_margin_bottom (__widgets_dicts[1].widget, 4);

    /* dictionary file widgets */
    dict_entry_widgets_dictfile_setup(&__widgets_dicts[2]);
	gtk_box_append (GTK_BOX (gtk_dialog_get_content_area (GTK_DIALOG (dialog))), __widgets_dicts[2].widget);
	gtk_widget_set_margin_top (__widgets_dicts[2].widget, 4);
	gtk_widget_set_margin_bottom (__widgets_dicts[2].widget, 4);

    gtk_combo_box_set_active(GTK_COMBO_BOX(__combo_box_dict_types), 0);

    gtk_dialog_add_button(GTK_DIALOG(dialog), _("_Cancel"), GTK_RESPONSE_CANCEL);
    gtk_dialog_add_button(GTK_DIALOG(dialog), _("_Add"), GTK_RESPONSE_OK);
    gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_OK);

    GtkRoot *root = gtk_widget_get_root(GTK_WIDGET(button));
    if (root && GTK_IS_WINDOW(root))
        gtk_window_set_transient_for(GTK_WINDOW(dialog), GTK_WINDOW(root));
    gtk_window_set_modal(GTK_WINDOW(dialog), TRUE);
    gtk_window_set_destroy_with_parent(GTK_WINDOW(dialog), TRUE);

    // GTK4 removed gtk_dialog_run, so the result arrives in "response".
    g_signal_connect(dialog, "response",
                     G_CALLBACK(dict_add_dialog_response_cb), userdata);
    gtk_window_present(GTK_WINDOW(dialog));
}

static void
dict_add_dialog_response_cb (GtkDialog *dialog,
                             gint       response,
                             gpointer   userdata)
{
    if (response == GTK_RESPONSE_OK) {
        gchar *typetext = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(__combo_box_dict_types));
        String dict_type = typetext ? typetext : "";
        g_free(typetext);
        String dict_name;
        GtkTreeIter iter;
        GtkTreeModel *model = gtk_tree_view_get_model(GTK_TREE_VIEW(userdata));
        for (int i = 0; __dict_type_names[i] != ""; i++) {
            if (__dict_type_names[i] == dict_type) {
                dict_name =
                    gtk_editable_get_text (GTK_EDITABLE (__widgets_dicts[i].entry));
            }
            if (dict_type == "SKKServ" && !dict_name.empty()) {
                dict_name += ":";
                dict_name +=
                    gtk_editable_get_text (GTK_EDITABLE (__widgets_dicts[i].entry2));
            }
            if (!dict_name.empty()) {
                __config_sysdicts.push_back(dict_type+String(":")+dict_name);

                gtk_list_store_append(GTK_LIST_STORE(model), &iter);
                gtk_list_store_set(GTK_LIST_STORE(model), &iter,
                                   DICT_TYPE_COLUMN, dict_type.data(),
                                   DICT_NAME_COLUMN, dict_name.data(),
                                   -1);

                __have_changed = true;
                break;
            }
        }
    }
    gtk_window_destroy(GTK_WINDOW(dialog));
}

static void
dict_list_delete_clicked_cb (GtkButton *button,
                             gpointer userdata)
{
    GtkTreeView *view = GTK_TREE_VIEW(userdata);
    GtkTreeModel *model = gtk_tree_view_get_model(view);
    GtkTreeSelection *selection = gtk_tree_view_get_selection(view);
    GtkTreeIter iter;
    if (gtk_tree_selection_get_selected(selection, NULL, &iter)) {
        gint i;
        GtkTreePath *path = gtk_tree_model_get_path(model, &iter);
        i = gtk_tree_path_get_indices(path)[0];
        gtk_list_store_remove(GTK_LIST_STORE(model), &iter);

        __config_sysdicts.erase(__config_sysdicts.begin()+i);
        __have_changed = true;
    }
}

static void
dict_list_up_clicked_cb (GtkButton *button,
                         gpointer userdata)
{
    GtkTreeView *view = GTK_TREE_VIEW(userdata);
    GtkTreeModel *model = gtk_tree_view_get_model(view);
    GtkTreeSelection *selection = gtk_tree_view_get_selection(view);
    GtkTreeIter iter;
    if (gtk_tree_selection_get_selected(selection, NULL, &iter)) {
        GtkTreePath *path;
        GtkTreeIter prev_iter;
        int i;
        path = gtk_tree_model_get_path(model, &iter);
        i = gtk_tree_path_get_indices(path)[0];
        if (i != 0) {
            vector<String>::iterator it  = __config_sysdicts.begin() + i;
            vector<String>::iterator it2 = it - 1;
            iter_swap(it, it2);
            __have_changed = true;
        }
        if (gtk_tree_path_prev(path) &&
            gtk_tree_model_get_iter(model, &prev_iter, path)) {
            gtk_list_store_move_before(GTK_LIST_STORE(model),
                                       &iter, &prev_iter);
        }
        gtk_tree_path_free(path);
    }
}

static void
dict_list_down_clicked_cb (GtkButton *button,
                           gpointer userdata)
{
    GtkTreeView *view = GTK_TREE_VIEW(userdata);
    GtkTreeModel *model = gtk_tree_view_get_model(view);
    GtkTreeSelection *selection = gtk_tree_view_get_selection(view);
    GtkTreeIter iter;
    if (gtk_tree_selection_get_selected(selection, NULL, &iter)) {
        GtkTreePath *path;
        GtkTreeIter next_iter;
        int i;
        path = gtk_tree_model_get_path(model, &iter);
        i = gtk_tree_path_get_indices(path)[0];
        if (i < __config_sysdicts.size() - 1) {
            vector<String>::iterator it  = __config_sysdicts.begin() + i;
            vector<String>::iterator it2 = it + 1;
            iter_swap(it, it2);
            __have_changed = true;
        }

        gtk_tree_path_next(path);
        if (gtk_tree_model_get_iter(model, &next_iter, path)) {
            gtk_list_store_move_after(GTK_LIST_STORE(model),
                                      &iter, &next_iter);
        }
        gtk_tree_path_free(path);
    }
}

}
