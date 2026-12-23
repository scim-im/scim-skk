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

/*
 * Based on scim_anthy_imengine_setup.
 *  Copyright (C) 2004 Hiroyuki Ikezoe
 *  Copyright (C) 2004 Takuro Ashie
 */

#define Uses_SCIM_CONFIG_BASE

#include <gtk/gtk.h>

#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <cstring>
#include <vector>

#include <scim.h>
#include <gtk/scimkeyselection.h>
#include "scim_skk_prefs.h"
#include "scim_skk_intl.h"
#include "scim_skk_setup_dictionaries.h"

using namespace scim;

namespace scim_skk {

#define scim_module_init skk_imengine_setup_LTX_scim_module_init
#define scim_module_exit skk_imengine_setup_LTX_scim_module_exit

#define scim_setup_module_create_ui       skk_imengine_setup_LTX_scim_setup_module_create_ui
#define scim_setup_module_get_category    skk_imengine_setup_LTX_scim_setup_module_get_category
#define scim_setup_module_get_name        skk_imengine_setup_LTX_scim_setup_module_get_name
#define scim_setup_module_get_description skk_imengine_setup_LTX_scim_setup_module_get_description
#define scim_setup_module_load_config     skk_imengine_setup_LTX_scim_setup_module_load_config
#define scim_setup_module_save_config     skk_imengine_setup_LTX_scim_setup_module_save_config
#define scim_setup_module_query_changed   skk_imengine_setup_LTX_scim_setup_module_query_changed

#define DATA_POINTER_KEY "scim-skk::ConfigPointer"

static GtkWidget * create_setup_window ();
static void        load_config (const ConfigPointer &config);
static void        save_config (const ConfigPointer &config);
static bool        query_changed ();

// Module Interface.
extern "C" {
    void scim_module_init (void)
    {
        bindtextdomain (GETTEXT_PACKAGE, SCIM_SKK_LOCALEDIR);
        bind_textdomain_codeset (GETTEXT_PACKAGE, "UTF-8");
    }

    void scim_module_exit (void)
    {
    }

    GtkWidget * scim_setup_module_create_ui (void)
    {
        return create_setup_window ();
    }

    String scim_setup_module_get_category (void)
    {
        return String ("IMEngine");
    }

    String scim_setup_module_get_name (void)
    {
        return String (_("SKK"));
    }

    String scim_setup_module_get_description (void)
    {
        return String (_("An SKK IMEngine Module."));
    }

    void scim_setup_module_load_config (const ConfigPointer &config)
    {
        load_config (config);
    }

    void scim_setup_module_save_config (const ConfigPointer &config)
    {
        save_config (config);
    }

    bool scim_setup_module_query_changed ()
    {
        return query_changed ();
    }
} // extern "C"


// Internal data structure
struct KeyboardConfigData
{
    const char *key;
    String      data;
    const char *label;
    const char *title;
    const char *tooltip;
    GtkWidget  *entry;
    GtkWidget  *button;
};

struct KeyboardConfigPage
{
    const char         *label;
    KeyboardConfigData *data;
};

struct FileConfigData
{
    const char *title;
    String      data;
    GtkWidget  *entry;
    GtkWidget  *button;
};

struct ComboConfigData
{
    const char *label;
    const char *data;
};

struct ColorConfigData
{
    const char *key;
    String      value;
    const char *label;
    const char *title;
    const char *tooltip;
    GtkWidget  *widget;
};

// Internal data declaration.
std::vector<String> __config_sysdicts;

static String __config_userdict     = SCIM_SKK_CONFIG_USERDICT_DEFAULT;
static int    __config_listsize     = SCIM_SKK_CONFIG_CANDVEC_SIZE_DEFAULT;
static bool   __config_annot_view   = SCIM_SKK_CONFIG_ANNOT_VIEW_DEFAULT;

static bool __config_annot_highlight = SCIM_SKK_CONFIG_ANNOT_HIGHLIGHT_DEFAULT;

static bool __config_ignore_return = SCIM_SKK_CONFIG_IGNORE_RETURN_DEFAULT;

static String __config_annot_pos    = SCIM_SKK_CONFIG_ANNOT_POS_DEFAULT;
static String __config_annot_target = SCIM_SKK_CONFIG_ANNOT_TARGET_DEFAULT;
static String __config_selection_style = SCIM_SKK_CONFIG_SELECTION_STYLE_DEFAULT;

bool __have_changed    = true;

GtkWidget           * __widget_sysdicts        = 0;
static GtkWidget    * __widget_userdict        = 0;
static GtkWidget    * __widget_listsize        = 0;
static GtkWidget    * __widget_annot_view      = 0;
static GtkWidget    * __widget_annot_pos       = 0;
static GtkWidget    * __widget_annot_target    = 0;
static GtkWidget    * __widget_annot_highlight = 0;
static GtkWidget    * __widget_ignore_return   = 0;
static GtkWidget    * __widget_selection_style = 0;

static KeyboardConfigData __config_keyboards_common [] =
{
    {
        SCIM_SKK_CONFIG_KAKUTEI_KEY,
        SCIM_SKK_CONFIG_KAKUTEI_KEY_DEFAULT,
        N_("Kakutei Keys:"),
        N_("Select Kakutei Keys"),
        N_("The key events to commit the preedit string. "),
        NULL,
        NULL,
    },
    {
        SCIM_SKK_CONFIG_CANCEL_KEY,
        SCIM_SKK_CONFIG_CANCEL_KEY_DEFAULT,
        N_("Cancel Keys:"),
        N_("Select Cancel Keys"),
        N_("The key events to cancel the some skk states. "),
        NULL,
        NULL,
    },
    {
        SCIM_SKK_CONFIG_UPCASE_KEY,
        SCIM_SKK_CONFIG_UPCASE_KEY_DEFAULT,
        N_("Upcase Keys:"),
        N_("Select Upcase Keys"),
        N_("The key events to toggle case of characters in preedit string. "),
        NULL,
        NULL,
    },
    {
        SCIM_SKK_CONFIG_COMPLETION_KEY,
        SCIM_SKK_CONFIG_COMPLETION_KEY_DEFAULT,
        N_("Completion Keys:"),
        N_("Select Completion Keys"),
        N_("The key events to complete preedit string. "),
        NULL,
        NULL,
    },
    {
        SCIM_SKK_CONFIG_COMPLETION_BACK_KEY,
        SCIM_SKK_CONFIG_COMPLETION_BACK_KEY_DEFAULT,
        N_("Completion Backward Keys:"),
        N_("Select Completion Backward Keys"),
        N_("The key events to turn back completion candidates of preedit string. "),
        NULL,
        NULL,
    },
    {
        NULL,
        "",
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
    },
};

static KeyboardConfigData __config_keyboards_conversion [] =
{
    {
        SCIM_SKK_CONFIG_CONVERT_KEY,
        SCIM_SKK_CONFIG_CONVERT_KEY_DEFAULT,
        N_("Convert Keys:"),
        N_("Select Convert Keys"),
        N_("The key events to start converting. "),
        NULL,
        NULL,
    },
    {
        SCIM_SKK_CONFIG_START_PREEDIT_KEY,
        SCIM_SKK_CONFIG_START_PREEDIT_KEY_DEFAULT,
        N_("Start-Preedit Keys:"),
        N_("Select Start-Preedit Keys"),
        N_("The key events to start preediting. "),
        NULL,
        NULL,
    },
    {
        SCIM_SKK_CONFIG_ASCII_CONVERT_KEY,
        SCIM_SKK_CONFIG_ASCII_CONVERT_KEY_DEFAULT,
        N_("ASCII-Convert Keys:"),
        N_("Select ASCII-Convert Keys"),
        N_("The key events to start ascii-converting mode. "),
        NULL,
        NULL,
    },
    {
        SCIM_SKK_CONFIG_PREVCAND_KEY,
        SCIM_SKK_CONFIG_PREVCAND_KEY_DEFAULT,
        N_("Previous Candidate Keys:"),
        N_("Select Previous Candidate Keys"),
        N_("The key events to turn back. "),
        NULL,
        NULL,
    },
    {
        NULL,
        "",
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
    },
};

static KeyboardConfigData __config_keyboards_mode [] =
{
    {
        SCIM_SKK_CONFIG_KATAKANA_KEY,
        SCIM_SKK_CONFIG_KATAKANA_KEY_DEFAULT,
        N_("Katakana Keys:"),
        N_("Select Katakana Keys"),
        N_("The key events to toggle the skkmode hiragana to katakana. "),
        NULL,
        NULL,
    },
    {
        SCIM_SKK_CONFIG_HALF_KATAKANA_KEY,
        SCIM_SKK_CONFIG_HALF_KATAKANA_KEY_DEFAULT,
        N_("Half-Katakana Keys:"),
        N_("Select Half-Katakana Keys"),
        N_("The key events to toggle the skkmode hiragana to half-katakana. "),
        NULL,
        NULL,
    },
    {
        SCIM_SKK_CONFIG_ASCII_KEY,
        SCIM_SKK_CONFIG_ASCII_KEY_DEFAULT,
        N_("ASCII Keys:"),
        N_("Select ASCII Keys"),
        N_("The key events to enter ASII mode. "),
        NULL,
        NULL,
    },
    {
        SCIM_SKK_CONFIG_WIDE_ASCII_KEY,
        SCIM_SKK_CONFIG_WIDE_ASCII_KEY_DEFAULT,
        N_("Wide-ASCII Keys:"),
        N_("Select Wide-ASCII Keys"),
        N_("The key events to enter Wide-ASCII mode. "),
        NULL,
        NULL,
    },
    {
        NULL,
        "",
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
    },
};

static KeyboardConfigData __config_keyboards_caret [] =
{
    {
        SCIM_SKK_CONFIG_BACKSPACE_KEY,
        SCIM_SKK_CONFIG_BACKSPACE_KEY_DEFAULT,
        N_("Backspace Keys:"),
        N_("Select Backspace Keys"),
        N_("The key events to backspace. "),
        NULL,
        NULL,
    },
    {
        SCIM_SKK_CONFIG_DELETE_KEY,
        SCIM_SKK_CONFIG_DELETE_KEY_DEFAULT,
        N_("Delete Keys:"),
        N_("Select Delete Keys"),
        N_("The key events to delete. "),
        NULL,
        NULL,
    },
    {
        SCIM_SKK_CONFIG_FORWARD_KEY,
        SCIM_SKK_CONFIG_FORWARD_KEY_DEFAULT,
        N_("Forward Keys:"),
        N_("Select Forward Keys"),
        N_("The key events to move the caret forward. "),
        NULL,
        NULL,
    },
    {
        SCIM_SKK_CONFIG_BACKWARD_KEY,
        SCIM_SKK_CONFIG_BACKWARD_KEY_DEFAULT,
        N_("Backward Keys:"),
        N_("Select Backward Keys"),
        N_("The key events to move the caret backward. "),
        NULL,
        NULL,
    },
    {
        SCIM_SKK_CONFIG_HOME_KEY,
        SCIM_SKK_CONFIG_HOME_KEY_DEFAULT,
        N_("Home Keys:"),
        N_("Select Home Keys"),
        N_("The key events to move the caret to the start of preedit. "),
        NULL,
        NULL,
    },
    {
        SCIM_SKK_CONFIG_END_KEY,
        SCIM_SKK_CONFIG_END_KEY_DEFAULT,
        N_("End Keys:"),
        N_("Select End Keys"),
        N_("The key events to move the caret to the end of preedit. "),
        NULL,
        NULL,
    },
    {
        NULL,
        "",
        NULL,
        NULL,
        NULL,
        NULL,
        NULL,
    },
};

static FileConfigData __config_style_filename = {
    N_("_FileName:"),
    String(),
    NULL,
    NULL,
};

static ComboConfigData selection_style[] =
{
    {N_("qwerty arrangement"), "Qwerty"},
    {N_("Dvorak arrangement"), "Dvorak"},
    {N_("number selection"),   "Number"},
    {NULL, NULL},
};

static ComboConfigData annot_position[] =
{
    {N_("Aux Window"), "AuxWindow"},
    {N_("Inline"), "Inline"},
    {NULL, NULL},
};

static ComboConfigData annot_target[] =
{
    {N_("all"), "all"},
    {N_("cursor position only"), "cursor"},
    {NULL, NULL},
};

static ColorConfigData annot_bgcolor =
{ SCIM_SKK_CONFIG_ANNOT_BGCOLOR,
  SCIM_SKK_CONFIG_ANNOT_BGCOLOR_DEFAULT,
  N_("Co_lor:"),
  N_("the color of annotation text"),
  N_("the color of annotation text in the candidate text."),
  NULL,
};

static struct KeyboardConfigPage __key_conf_pages[] =
{
    {N_("Common keys"),     __config_keyboards_common},
    {N_("Conversion keys"), __config_keyboards_conversion},
    {N_("Mode keys"),       __config_keyboards_mode},
    {N_("Caret keys"),      __config_keyboards_caret},
};
static unsigned int __key_conf_pages_num = sizeof (__key_conf_pages) / sizeof (KeyboardConfigPage);

static void on_default_editable_changed       (GtkEditable     *editable,
                                               gpointer         user_data);
static void on_default_spin_button_changed    (GtkSpinButton   *spin_button,
                                               gpointer         user_data);
static void on_default_toggle_button_toggled  (GtkCheckButton  *togglebutton,
                                               gpointer         user_data);
static void toggle_sensitivity                (GtkCheckButton  *togglebutton,
                                               gpointer         user_data);
static void on_default_color_button_set       (GtkColorButton  *button,
                                               gpointer         user_data);
static void on_default_file_selection_clicked (GtkButton       *button,
                                               gpointer         user_data);
static void on_default_key_selection_clicked  (GtkButton       *button,
                                               gpointer         user_data);
static void on_default_combo_changed          (GtkEditable     *editable,
                                               gpointer         user_data);
static void setup_widget_value ();



static GtkWidget *
create_combo_widget (const char *label_text, GtkWidget **widget,
                     gpointer data_p, gpointer candidates_p)
{
    GtkWidget *hbox, *label;

    hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);

    label = gtk_label_new (label_text);
    gtk_box_append (GTK_BOX (hbox), label);
    gtk_widget_set_margin_start (label, 4);
    gtk_widget_set_margin_end (label, 4);

    *widget = gtk_combo_box_text_new_with_entry ();
    gtk_editable_set_editable (
        GTK_EDITABLE (gtk_combo_box_get_child (GTK_COMBO_BOX (*widget))), FALSE);
    gtk_box_append (GTK_BOX (hbox), *widget);
    gtk_widget_set_margin_start (*widget, 4);
    gtk_widget_set_margin_end (*widget, 4);
    g_object_set_data (G_OBJECT (gtk_combo_box_get_child (GTK_COMBO_BOX (*widget))), DATA_POINTER_KEY,
                       (gpointer) candidates_p);
    g_signal_connect ((gpointer) gtk_combo_box_get_child (GTK_COMBO_BOX (*widget)), "changed",
                      G_CALLBACK (on_default_combo_changed),
                      data_p);


    return hbox;
}

static GtkWidget *
create_color_button (ColorConfigData *entry)
{
    GtkWidget *hbox, *label = NULL;
    if (!entry) return NULL;

    hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);

    if (entry->label) {
        label = gtk_label_new_with_mnemonic(_(entry->label));
        gtk_box_append (GTK_BOX (hbox), label);
        gtk_widget_set_margin_start (label, 2);
        gtk_widget_set_margin_end (label, 2);
    }

    entry->widget = gtk_color_button_new();
    gtk_color_button_set_title(GTK_COLOR_BUTTON(entry->widget), entry->title);

    gtk_widget_set_margin_start (entry->widget, 4);
    gtk_widget_set_margin_end (entry->widget, 4);
    gtk_widget_set_margin_top (entry->widget, 4);
    gtk_widget_set_margin_bottom (entry->widget, 4);
    g_signal_connect(G_OBJECT(entry->widget), "color-set",
                     G_CALLBACK(on_default_color_button_set),
                     entry);
    gtk_box_append (GTK_BOX (hbox), entry->widget);
    gtk_widget_set_margin_start (entry->widget, 2);
    gtk_widget_set_margin_end (entry->widget, 2);

    if (label)
        gtk_label_set_mnemonic_widget(GTK_LABEL(label), entry->widget);

    if (entry->tooltip)
        gtk_widget_set_tooltip_text(entry->widget, _(entry->tooltip));

    return hbox;
}

inline GtkWidget *
create_title_widget(gchar *str)
{
    GtkWidget *label = gtk_label_new("");
    gchar *markup = g_markup_printf_escaped("<b><big>%s</big></b>",
                                            str);
    gtk_label_set_markup(GTK_LABEL(label), markup);
    g_free(markup);
    gtk_widget_set_halign(label, GTK_ALIGN_START);
    return label;
}

static GtkWidget *
create_options_page ()
{
    GtkWidget *vbox, *hbox, *widget, *label;
    GtkWidget *annot_widgets, *bgcolor_widgets;
    gchar *markup;

    vbox = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);

    /* title 1 */
    widget = create_title_widget(_("Candidate Selection"));
    gtk_box_append (GTK_BOX (vbox), widget);
    gtk_widget_set_margin_top (widget, 4);
    gtk_widget_set_margin_bottom (widget, 4);

    /* selection style */
    widget = create_combo_widget (_("Selection Style:"),
                                  &__widget_selection_style,
                                  (gpointer) &__config_selection_style,
                                  (gpointer) &selection_style);
    gtk_box_append (GTK_BOX (vbox), widget);
    gtk_widget_set_margin_top (widget, 1);
    gtk_widget_set_margin_bottom (widget, 1);


    /* list size */
    widget            = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
    label             = gtk_label_new (_("List Size:"));
    __widget_listsize = gtk_spin_button_new_with_range(0, 100, 1);
    gtk_spin_button_set_digits(GTK_SPIN_BUTTON (__widget_listsize), 0);
    gtk_spin_button_set_update_policy(GTK_SPIN_BUTTON (__widget_listsize),
                                      GTK_UPDATE_IF_VALID);
    gtk_box_append (GTK_BOX (widget), label);
    gtk_widget_set_margin_start (label, 4);
    gtk_widget_set_margin_end (label, 4);
    gtk_box_append (GTK_BOX (widget), __widget_listsize);
    gtk_widget_set_margin_start (__widget_listsize, 4);
    gtk_widget_set_margin_end (__widget_listsize, 4);
    gtk_box_append (GTK_BOX (vbox), widget);
    gtk_widget_set_margin_top (widget, 1);
    gtk_widget_set_margin_bottom (widget, 1);

    __widget_ignore_return = gtk_check_button_new_with_mnemonic(_("Ignore Return at the commiting time."));
    gtk_box_append (GTK_BOX (vbox), __widget_ignore_return);
    gtk_widget_set_margin_top (__widget_ignore_return, 1);
    gtk_widget_set_margin_bottom (__widget_ignore_return, 1);

    /* title 2 */
    widget = create_title_widget(_("Annotation"));
    gtk_box_append (GTK_BOX (vbox), widget);
    gtk_widget_set_margin_top (widget, 4);
    gtk_widget_set_margin_bottom (widget, 4);

    /* view annot */
    __widget_annot_view = gtk_check_button_new_with_mnemonic (_("View Annotation."));
    gtk_box_append (GTK_BOX (vbox), __widget_annot_view);
    gtk_widget_set_margin_top (__widget_annot_view, 1);
    gtk_widget_set_margin_bottom (__widget_annot_view, 1);

    annot_widgets = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
    gtk_box_append (GTK_BOX (vbox), annot_widgets);
    gtk_widget_set_margin_top (annot_widgets, 1);
    gtk_widget_set_margin_bottom (annot_widgets, 1);
    widget = create_combo_widget (_("Position of Annotation:"),
                                  &__widget_annot_pos,
                                  (gpointer) &__config_annot_pos,
                                  (gpointer) &annot_position);
    gtk_box_append (GTK_BOX (annot_widgets), widget);
    gtk_widget_set_margin_top (widget, 1);
    gtk_widget_set_margin_bottom (widget, 1);

    widget = create_combo_widget (_("Printed Annotation:"),
                                  &__widget_annot_target,
                                  (gpointer) &__config_annot_target,
                                  (gpointer) &annot_target);
    gtk_box_append (GTK_BOX (annot_widgets), widget);
    gtk_widget_set_margin_top (widget, 1);
    gtk_widget_set_margin_bottom (widget, 1);

    /* annotation color */
    hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_append (GTK_BOX (vbox), hbox);
    gtk_widget_set_margin_top (hbox, 1);
    gtk_widget_set_margin_bottom (hbox, 1);
    __widget_annot_highlight = gtk_check_button_new_with_mnemonic(_("Highlight Annotation."));
    gtk_box_append (GTK_BOX (hbox), __widget_annot_highlight);
    bgcolor_widgets = create_color_button(&annot_bgcolor);
    gtk_box_append (GTK_BOX (hbox), bgcolor_widgets);
    gtk_widget_set_margin_start (bgcolor_widgets, 20);
    gtk_widget_set_margin_end (bgcolor_widgets, 20);

    // Connect all signals.
    g_signal_connect ((gpointer) __widget_listsize, "value-changed",
                      G_CALLBACK (on_default_spin_button_changed),
                      &__config_listsize);
    g_signal_connect ((gpointer) __widget_ignore_return, "toggled",
                      G_CALLBACK (on_default_toggle_button_toggled),
                      &__config_ignore_return);
    g_signal_connect ((gpointer) __widget_annot_highlight, "toggled",
                      G_CALLBACK (on_default_toggle_button_toggled),
                      &__config_annot_highlight);
    g_signal_connect ((gpointer) __widget_annot_highlight, "toggled",
                      G_CALLBACK (toggle_sensitivity),
                      bgcolor_widgets);
    g_signal_connect ((gpointer) __widget_annot_view, "toggled",
                      G_CALLBACK (on_default_toggle_button_toggled),
                      &__config_annot_view);
    g_signal_connect ((gpointer) __widget_annot_view, "toggled",
                      G_CALLBACK (toggle_sensitivity),
                      annot_widgets);
    return vbox;
}

static GtkWidget *
create_dictionary_page ()
{
    GtkWidget *vbox, *widget, *label, *button;

    vbox = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);

    /* system dictionaries */
    __widget_sysdicts = dict_selection_widget_setup();
    gtk_box_append (GTK_BOX (vbox), __widget_sysdicts);
    gtk_widget_set_margin_top (__widget_sysdicts, 4);
    gtk_widget_set_margin_bottom (__widget_sysdicts, 4);
    widget = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_append (GTK_BOX (vbox), widget);

    /* user dictionary */
    widget            = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
    label             = gtk_label_new (_("User Dictionary Name:"));
    __widget_userdict = gtk_entry_new ();
    gtk_box_append (GTK_BOX (widget), label);
    gtk_widget_set_margin_start (label, 4);
    gtk_widget_set_margin_end (label, 4);
    gtk_box_append (GTK_BOX (widget), __widget_userdict);
    gtk_widget_set_hexpand (__widget_userdict, TRUE);
    gtk_widget_set_margin_start (__widget_userdict, 4);
    gtk_widget_set_margin_end (__widget_userdict, 4);
    gtk_label_set_mnemonic_widget (GTK_LABEL (label), __widget_userdict);
    gtk_box_append (GTK_BOX (vbox), widget);
    gtk_widget_set_margin_top (widget, 4);
    gtk_widget_set_margin_bottom (widget, 4);

    g_signal_connect ((gpointer) __widget_userdict, "changed",
                      G_CALLBACK (on_default_editable_changed),
                      &__config_userdict);

    return vbox;
}


#define APPEND_ENTRY(text, widget, i) \
{ \
    label = gtk_label_new (NULL); \
    gtk_label_set_text_with_mnemonic (GTK_LABEL (label), text); \
    gtk_label_set_xalign (GTK_LABEL (label), 1.0); \
    gtk_label_set_yalign (GTK_LABEL (label), 0.5); \
    gtk_widget_set_margin_start (label, 8); \
    gtk_widget_set_margin_end (label, 8); \
    gtk_widget_set_margin_top (label, 4); \
    gtk_widget_set_margin_bottom (label, 4); \
    gtk_grid_attach (GTK_GRID (table), label, 0, i, 1, 1); \
 \
    widget = gtk_entry_new (); \
    gtk_widget_set_hexpand (widget, TRUE); \
    gtk_widget_set_margin_start (widget, 4); \
    gtk_widget_set_margin_end (widget, 4); \
    gtk_widget_set_margin_top (widget, 4); \
    gtk_widget_set_margin_bottom (widget, 4); \
    gtk_grid_attach (GTK_GRID (table), widget, 1, i, 1, 1); \
}


static GtkWidget *
create_keyboard_page (unsigned int page)
{
    GtkWidget *table;
    GtkWidget *label;

    if (page >= __key_conf_pages_num)
        return NULL;

    KeyboardConfigData *data = __key_conf_pages[page].data;

    table = gtk_grid_new ();

    // Create keyboard setting.
    for (unsigned int i = 0; data[i].key; ++ i) {
        APPEND_ENTRY(_(data[i].label), data[i].entry, i);
        gtk_editable_set_editable (GTK_EDITABLE (data[i].entry), FALSE);

        data[i].button = gtk_button_new_with_label ("...");
        gtk_grid_attach (GTK_GRID (table), data[i].button, 2, i, 1, 1);
        gtk_widget_set_margin_start (data[i].button, 4);
        gtk_widget_set_margin_end (data[i].button, 4);
        gtk_widget_set_margin_top (data[i].button, 4);
        gtk_widget_set_margin_bottom (data[i].button, 4);
        gtk_label_set_mnemonic_widget (GTK_LABEL (label), data[i].button);
    }

    for (unsigned int i = 0; data[i].key; ++ i) {
        g_signal_connect ((gpointer) data[i].button, "clicked",
                          G_CALLBACK (on_default_key_selection_clicked),
                          &(data[i]));
        g_signal_connect ((gpointer) data[i].entry, "changed",
                          G_CALLBACK (on_default_editable_changed),
                          &(data[i].data));
    }

    for (unsigned int i = 0; data[i].key; ++ i) {
        gtk_widget_set_tooltip_text (data[i].entry, _(data[i].tooltip));
    }

    return table;
}

static GtkWidget *
create_romakana_page ()
{
    GtkWidget *hbox, *label;
    GtkWidget *vbox;

    vbox = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
    hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);

    label = gtk_label_new(NULL);
    gtk_label_set_text_with_mnemonic(GTK_LABEL (label),
                                     __config_style_filename.title);
    gtk_box_append (GTK_BOX (hbox), label);
    gtk_widget_set_margin_start (label, 4);
    gtk_widget_set_margin_end (label, 4);
    
    __config_style_filename.entry = gtk_entry_new();
    gtk_box_append (GTK_BOX (hbox), __config_style_filename.entry);
    gtk_widget_set_hexpand (__config_style_filename.entry, TRUE);
    gtk_widget_set_margin_start (__config_style_filename.entry, 4);
    gtk_widget_set_margin_end (__config_style_filename.entry, 4);

    __config_style_filename.button = gtk_button_new_with_label ("...");
    g_signal_connect ((gpointer) __config_style_filename.button, "clicked",
                      G_CALLBACK (on_default_file_selection_clicked),
                      &(__config_style_filename));
    gtk_box_append (GTK_BOX (hbox), __config_style_filename.button);
    gtk_widget_set_margin_start (__config_style_filename.button, 4);
    gtk_widget_set_margin_end (__config_style_filename.button, 4);
    

    gtk_box_append (GTK_BOX (vbox), hbox);

    return vbox;
}

static GtkWidget *
create_setup_window ()
{
    static GtkWidget *window = NULL;

    if (!window) {
        GtkWidget *notebook = gtk_notebook_new();
        GtkWidget *page;
        GtkWidget *label;
        window = notebook;
        gtk_notebook_set_scrollable (GTK_NOTEBOOK (notebook), TRUE);

        // Create the first page.
        page = create_options_page ();
        label = gtk_label_new (_("Options"));
        gtk_notebook_append_page (GTK_NOTEBOOK (notebook), page, label);

        // Create the dictionary page.
        page = create_dictionary_page ();
        label = gtk_label_new (_("Dictionary"));
        gtk_notebook_append_page (GTK_NOTEBOOK (notebook), page, label);

#if 0
        // Create the key2kana conversion page.
        page = create_romakana_page ();
        label = gtk_label_new(_("RomaKana Table"));
        gtk_notebook_append_page (GTK_NOTEBOOK (notebook), page, label);
#endif

        // Create the key bind pages.
        for (unsigned int i = 0; i < __key_conf_pages_num; i++) {
            page = create_keyboard_page (i);
            label = gtk_label_new (_(__key_conf_pages[i].label));
            gtk_notebook_append_page (GTK_NOTEBOOK (notebook), page, label);
        }

        // for preventing enabling left arrow.
        gtk_notebook_set_current_page (GTK_NOTEBOOK (notebook), 1);
        gtk_notebook_set_current_page (GTK_NOTEBOOK (notebook), 0);

        setup_widget_value ();
    }

    return window;
}

static void
setup_combo_value (GtkWidget *combo,
                   ComboConfigData *data, const String & str)
{
    gint default_index = -1;
    gtk_combo_box_text_remove_all (GTK_COMBO_BOX_TEXT (combo));
    for (gint i = 0; data[i].label; i++) {
        gtk_combo_box_text_append_text (GTK_COMBO_BOX_TEXT (combo), _(data[i].label));
        if (!strcmp (data[i].data, str.c_str ()))
            default_index = i;
    }
    if (default_index != -1)
        gtk_combo_box_set_active (GTK_COMBO_BOX (combo), default_index);
}

static void
setup_widget_value ()
{
    if (__widget_selection_style) {
        setup_combo_value (__widget_selection_style,
                           selection_style, __config_selection_style);
    }

    if (__widget_annot_pos) {
        setup_combo_value (__widget_annot_pos,
                           annot_position, __config_annot_pos);
    }

    if (__widget_annot_target) {
        setup_combo_value (__widget_annot_target,
                           annot_target, __config_annot_target);
    }

    if (__widget_sysdicts && __config_sysdicts.size() > 0) {
        dict_list_setup(__config_sysdicts);
    }
    
    if (__widget_annot_view) {
        gtk_check_button_set_active (GTK_CHECK_BUTTON (__widget_annot_view),
            __config_annot_view);
    }

    if (__widget_ignore_return) {
        gtk_check_button_set_active (GTK_CHECK_BUTTON (__widget_ignore_return),
            __config_ignore_return);
    }

    if (__widget_listsize) {
        gtk_spin_button_set_value (
            GTK_SPIN_BUTTON (__widget_listsize),
            __config_listsize);
    }

    if (__widget_userdict) {
        // GTK 4 emits "changed" mid-update and the handler rewrites the
        // source string, so pass a copy.
        const String text = __config_userdict;
        gtk_editable_set_text (GTK_EDITABLE (__widget_userdict), text.c_str ());
    }

    if (__widget_annot_highlight) {
        gtk_check_button_set_active (GTK_CHECK_BUTTON (__widget_annot_highlight),
            __config_annot_highlight);
    }

    if (annot_bgcolor.widget) {
        GdkRGBA color;
        if (gdk_rgba_parse(&color, annot_bgcolor.value.c_str()))
            gtk_color_chooser_set_rgba(GTK_COLOR_CHOOSER(annot_bgcolor.widget),
                                       &color);
    }

    if (__config_style_filename.entry) {
        const String text = __config_style_filename.data;
        gtk_editable_set_text (GTK_EDITABLE (__config_style_filename.entry),
                               text.c_str ());
    }

    for (unsigned int j = 0; j < __key_conf_pages_num; ++j) {
        for (unsigned int i = 0; __key_conf_pages[j].data[i].key; ++ i) {
            if (__key_conf_pages[j].data[i].entry) {
                const String text = __key_conf_pages[j].data[i].data;
                gtk_editable_set_text (GTK_EDITABLE (__key_conf_pages[j].data[i].entry),
                                       text.c_str ());
            }
        }
    }
}

static void
load_config (const ConfigPointer &config)
{
    if (!config.null ()) {
        std::vector<String> sysdicts_default;
        scim_split_string_list (sysdicts_default,
                                String (SCIM_SKK_CONFIG_SYSDICT_DEFAULT));
        __config_sysdicts =
            config->read (String (SCIM_SKK_CONFIG_SYSDICT),
                          sysdicts_default);
        __config_userdict =
            config->read (String (SCIM_SKK_CONFIG_USERDICT),
                          __config_userdict);
        __config_listsize =
            config->read (String (SCIM_SKK_CONFIG_CANDVEC_SIZE),
                          __config_listsize);
        __config_annot_view =
            config->read (String (SCIM_SKK_CONFIG_ANNOT_VIEW),
                          __config_annot_view);
        __config_annot_pos =
            config->read (String (SCIM_SKK_CONFIG_ANNOT_POS),
                          __config_annot_pos);
        __config_annot_target =
            config->read (String (SCIM_SKK_CONFIG_ANNOT_TARGET),
                          __config_annot_target);
        __config_selection_style =
            config->read (String (SCIM_SKK_CONFIG_SELECTION_STYLE),
                          __config_selection_style);

        __config_annot_highlight =
            config->read (String (SCIM_SKK_CONFIG_ANNOT_HIGHLIGHT),
                          __config_annot_highlight);

        __config_ignore_return =
            config->read (String (SCIM_SKK_CONFIG_IGNORE_RETURN),
                          __config_ignore_return);

        annot_bgcolor.value = config->read(String(annot_bgcolor.key),
                                           annot_bgcolor.value);

        __config_style_filename.data =
            config->read (String (SCIM_SKK_CONFIG_STYLE_FILENAME),
                          __config_style_filename.data);

        for (unsigned int j = 0; j < __key_conf_pages_num; ++ j) {
            for (unsigned int i = 0; __key_conf_pages[j].data[i].key; ++ i) {
                __key_conf_pages[j].data[i].data =
                    config->read (String (__key_conf_pages[j].data[i].key),
                                  __key_conf_pages[j].data[i].data);
            }
        }

        setup_widget_value ();

        __have_changed = false;
    }
}

static void
save_config (const ConfigPointer &config)
{
    if (!config.null ()) {
        config->write (String (SCIM_SKK_CONFIG_SYSDICT),
                       __config_sysdicts);
        config->write (String (SCIM_SKK_CONFIG_USERDICT),
                       __config_userdict);
        config->write (String (SCIM_SKK_CONFIG_CANDVEC_SIZE),
                        __config_listsize);
        config->write (String (SCIM_SKK_CONFIG_ANNOT_VIEW),
                        __config_annot_view);
        config->write (String (SCIM_SKK_CONFIG_ANNOT_POS),
                        __config_annot_pos);
        config->write (String (SCIM_SKK_CONFIG_ANNOT_TARGET),
                       __config_annot_target);
        config->write (String (SCIM_SKK_CONFIG_SELECTION_STYLE),
                        __config_selection_style);
        config->write (String (SCIM_SKK_CONFIG_ANNOT_HIGHLIGHT),
                       __config_annot_highlight);
        config->write (String (SCIM_SKK_CONFIG_IGNORE_RETURN),
                       __config_ignore_return);

        config->write(String(annot_bgcolor.key),
                      annot_bgcolor.value);

        config->write (String (SCIM_SKK_CONFIG_STYLE_FILENAME),
                       __config_style_filename.data);

        for (unsigned int j = 0; j < __key_conf_pages_num; j++) {
            for (unsigned int i = 0; __key_conf_pages[j].data[i].key; ++ i) {
                config->write (String (__key_conf_pages[j].data[i].key),
                               __key_conf_pages[j].data[i].data);
            }
        }
        __have_changed = false;
    }
}

static bool
query_changed ()
{
    return __have_changed;
}


static void
on_default_spin_button_changed (GtkSpinButton *spin_button,
                                gpointer       user_data)
{
    gint *n = static_cast <gint*> (user_data);

    if (n) {
        *n = gtk_spin_button_get_value_as_int (GTK_SPIN_BUTTON (spin_button));
        __have_changed = true;
    }
}

static void
on_default_toggle_button_toggled (GtkCheckButton  *togglebutton,
                                  gpointer         user_data)
{
    bool *toggle = static_cast<bool*> (user_data);

    if (toggle) {
        *toggle = gtk_check_button_get_active (togglebutton);
        __have_changed = true;
    }
}

static void
toggle_sensitivity (GtkCheckButton  *togglebutton,
                    gpointer         user_data)
{
    GtkWidget *widget = static_cast<GtkWidget*> (user_data);

    if (widget) {
        gboolean toggle = gtk_check_button_get_active (togglebutton);
        gtk_widget_set_sensitive(widget, toggle);
    }
}

static void
on_default_color_button_set (GtkColorButton *colorbutton,
                             gpointer        user_data)
{
    ColorConfigData *entry = static_cast<ColorConfigData*> (user_data);

    if (entry) {
        GdkRGBA color;
        gchar color_str[8];
        gtk_color_chooser_get_rgba(GTK_COLOR_CHOOSER(colorbutton), &color);
        g_snprintf(color_str, G_N_ELEMENTS (color_str),
                   "#%02X%02X%02X",
                   (int) (color.red * 255 + 0.5),
                   (int) (color.green * 255 + 0.5),
                   (int) (color.blue * 255 + 0.5));
        entry->value = String(color_str);
        __have_changed = true;
    }
}

static void
on_default_editable_changed (GtkEditable *editable,
                             gpointer     user_data)
{
    String *str = static_cast <String *> (user_data);

    if (str) {
        *str = String (gtk_editable_get_text (GTK_EDITABLE (editable)));
        __have_changed = true;
    }
}

static void
on_file_dialog_open_finish (GObject      *source,
                            GAsyncResult *result,
                            gpointer      user_data)
{
    FileConfigData *data = static_cast <FileConfigData *> (user_data);
    GFile *file = gtk_file_dialog_open_finish (GTK_FILE_DIALOG (source), result, NULL);

    if (file) {
        char *filename = g_file_get_path (file);
        if (filename &&
            strcmp (filename, gtk_editable_get_text (GTK_EDITABLE (data->entry))) != 0) {
            gtk_editable_set_text (GTK_EDITABLE (data->entry), filename);
            data->data = filename;
            __have_changed = true;
        }
        g_free (filename);
        g_object_unref (file);
    }
}

static void
on_default_file_selection_clicked (GtkButton *button,
                                   gpointer   user_data)
{
    FileConfigData *data = static_cast <FileConfigData *> (user_data);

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
                              NULL, on_file_dialog_open_finish, data);
        g_object_unref (dialog);
    }
}

static void
on_key_selection_dialog_response (GtkWidget *dialog,
                                  gint       response,
                                  gpointer   user_data)
{
    KeyboardConfigData *data = static_cast <KeyboardConfigData *> (user_data);

    if (response == SCIM_KEY_SELECTION_RESPONSE_OK) {
        const gchar *keys = scim_key_selection_dialog_get_keys (
                        SCIM_KEY_SELECTION_DIALOG (dialog));

        if (!keys) keys = "";

        if (strcmp (keys, gtk_editable_get_text (GTK_EDITABLE (data->entry))) != 0)
            gtk_editable_set_text (GTK_EDITABLE (data->entry), keys);
    }

    gtk_window_destroy (GTK_WINDOW (dialog));
}

static void
on_default_key_selection_clicked (GtkButton *button,
                                  gpointer   user_data)
{
    KeyboardConfigData *data = static_cast <KeyboardConfigData *> (user_data);

    if (data) {
        GtkWidget *dialog = scim_key_selection_dialog_new (_(data->title));
        GtkRoot   *root   = gtk_widget_get_root (GTK_WIDGET (button));

        scim_key_selection_dialog_set_keys (
            SCIM_KEY_SELECTION_DIALOG (dialog),
            gtk_editable_get_text (GTK_EDITABLE (data->entry)));

        if (root && GTK_IS_WINDOW (root))
            gtk_window_set_transient_for (GTK_WINDOW (dialog), GTK_WINDOW (root));
        gtk_window_set_modal (GTK_WINDOW (dialog), TRUE);
        gtk_window_set_destroy_with_parent (GTK_WINDOW (dialog), TRUE);

        // GTK4 removed gtk_dialog_run, so the result arrives in "response".
        g_signal_connect (dialog, "response",
                          G_CALLBACK (on_key_selection_dialog_response), data);

        gtk_window_present (GTK_WINDOW (dialog));
    }
}

static void
on_default_combo_changed (GtkEditable *editable,
                          gpointer user_data)
{
    String *str = static_cast<String *> (user_data);
    ComboConfigData *data
        = static_cast<ComboConfigData *> (g_object_get_data (G_OBJECT (editable),
                                                             DATA_POINTER_KEY));

    if (!str) return;
    if (!data) return;

    const char *label =  gtk_editable_get_text (GTK_EDITABLE (editable));

    for (unsigned int i = 0; data[i].label; i++) {
        if (label && !strcmp (_(data[i].label), label)) {
            *str = data[i].data;
            __have_changed = true;
            break;
        }
    }
}

} /* namespace scim-skk */
/*
vi:ts=4:nowrap:ai:expandtab
*/
