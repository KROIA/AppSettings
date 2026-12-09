# Settings

## Usage

### Key sequence settings
```cpp
AppSettings::Setting m_rotate = AppSettings::Setting("Rotate", QKeySequence("Ctrl+R"));
AppSettings::Setting m_comment = AppSettings::Setting("Comment", QKeySequence("Ctrl+K, Ctrl+C"));
```
A `QKeySequence` is saved as portable text, e.g. `"Ctrl+K, Ctrl+C"`. An empty sequence means "no shortcut".
The editor shows a key capture field with a clear button.

### Colour settings
```cpp
AppSettings::Setting m_wire = AppSettings::Setting("Colour", QColor("#1a73e8"));
AppSettings::Setting m_theme = AppSettings::Setting("Accent", QColor()); // "no colour" = use the theme's default
```
A `QColor` is saved as `"#rrggbb"`, or `"#aarrggbb"` if alpha is not 255. An invalid `QColor` is saved as `""` and loads back invalid.
The editor shows a colour button (opens `QColorDialog`), a text field for `#rrggbb` and a clear button. Their objectNames are `colour_button`, `colour_lineEdit` and `colour_clearButton`.

### Types are kept on load
```cpp
AppSettings::Setting m_count = AppSettings::Setting("Count", 5);
settings.load(); // m_count still holds an int, not a double
```
`load()` converts the stored value to the type of the setting's current value.
If that is not possible without losing data, the loaded value is kept as it is and a warning is logged.

### Default values and reset
```cpp
m_count.setValue(7);
m_count.isDefault();          // false
m_count.resetToDefault();     // back to 5, emits valueChanged()
m_group.resetToDefault();     // all settings of the group and its subgroups
m_group.resetToDefault(false);// only the settings of this group
```
The default is the value the setting was constructed with (also for `ListSetting` and `MapSetting`).
In the editor, every setting has a reset button and "Reset group" resets the shown group. The changes are applied on Save and discarded on Cancel.

### Validation before save
```cpp
m_shortcuts.setValidator([this](const AppSettings::SettingsGroup&) -> QString
{
    if (m_rotate.getValue() == m_comment.getValue())
        return "Rotate and Comment use the same shortcut";
    return QString(); // valid
});
QString message = m_shortcuts.validate(); // runs the validators of the group and its subgroups
```
On Save, the editor validates the edited values of all groups first.
If a validator returns a message, it is shown, nothing is saved and the editor stays open.

Warnings do not block saving:
```cpp
m_shortcuts.setWarningValidator([this](const AppSettings::SettingsGroup&) -> QString
{
    if (m_rotate.getValue().isEmpty())
        return "Rotate has no shortcut";
    return QString(); // no warning
});
QString warnings = m_shortcuts.validateWarnings(); // group and subgroups, messages joined by newline
```
`setWarningValidator` takes the same `Validator` type as `setValidator`. On Save, errors from `setValidator` still block. Otherwise the warnings are shown in an info box ("Hinweis", English "Notice") and the settings are saved.

### Limit the editor to some groups, saved/cancelled signals
```cpp
AppSettings::UI::UI_AppSettingsEditor editor(...);
editor.setGroups({&m_shortcuts, &m_general});   // show and validate only these root groups; getGroups() returns them
connect(&editor, &AppSettings::UI::UI_AppSettingsEditor::saved,     &dialog, &QDialog::accept);
connect(&editor, &AppSettings::UI::UI_AppSettingsEditor::cancelled, &dialog, &QDialog::reject);
```
An empty list (default) shows all root groups. The groups must outlive the editor.
`saved()` is emitted after Save succeeded, `cancelled()` on the Cancel button or the window close button.
Save writes only the `ApplicationSettings` files that own a shown group; other settings files are not touched.

### Filter in the editor
The filter field above the settings list shows only the settings whose name, description or saved value contains the typed text (case insensitive).

### Descriptions (tooltips)
```cpp
m_rotate.setDescription("edit.rotate: rotates the selection"); // ISetting::setDescription / getDescription
```
The editor shows the description as the tooltip of the row's label and input. It is not saved.

### Aligned rows
```cpp
editor.setInputMinimumWidth(220); // 0 (default) = default row layout
```
Labels are left-aligned and take the free space; every input gets this width and sits right-aligned with its reset button, so all rows line up.

### Collapsible sections
```cpp
m_bitStyle.setDisplayAsSection(true);  // a child group of m_wireStyles
m_intStyle.setDisplayAsSection(true);
```
A section has no node in the group tree. Its parent's page shows it as a collapsible header (objectName `section_<key>`) with its rows beneath, collapsed by default. A section shows its own settings only; root groups are always tree nodes.
The expanded state is kept while the editor is open. The filter also searches collapsed sections: a section with a match expands, one without is hidden. "Reset group" and Save include the section rows.

### Custom pages, select a group by key
```cpp
editor.setGroupPage(&m_scripts, new ScriptsPage, /*showFilter*/ false); // the editor owns the page
editor.show();
editor.selectGroup("scripts");     // by SettingsGroup::getKey(), independent of the translated name
editor.selectGroup(&m_scripts);    // or by pointer
```
While the group is selected, the page replaces the settings list (and the filter field unless `showFilter` is true); the group's own settings are not shown as rows.
`setGroupPage(group, nullptr)` removes the page and gives it back to the caller. Every tree item holds its group key as `Qt::UserRole` data.
`selectGroup` works while the editor is shown (the tree is built on show) and returns false for an unknown group.

### Stable keys (translated names)
A setting or group is saved under its name by default. If the name is translated, a saved file would no longer match after a language switch. Set a fixed key to avoid that:
```cpp
m_rotate.setKey("rotate");            // ISetting::setKey / getKey
m_shortcuts.setKey("shortcuts");      // SettingsGroup::setKey / getKey
m_rotate.setName(tr("Rotate"));       // display name may change per language
```
The key is the JSON key on save and load; the name is only displayed. An empty key (default) uses the name, so existing files stay unchanged.
`SettingsGroup::getSetting()`, `SettingsGroup::getGroup()` and `ApplicationSettings::getGroup()` find an entry by key or name.
Changing a key later has the same effect as renaming: values saved under the old key are not loaded.

### Selection with values and labels
A `Selection` has stable values (saved in the file) and labels (shown to the user), so labels can be translated:
```cpp
AppSettings::Selection sel({"low", "high"}, {tr("Low"), tr("High")}, 0); // values, labels, current index
sel.setLabels({tr("Low"), tr("High")});   // call on language change; returns false and changes nothing if the size differs
QString value = sel.getSelectedValue();   // "low" / "high"
QString label = sel.getSelected();        // translated label (getSelection() returns the labels too)
sel.select("high");                       // matches a value first, then a label
```
`getValues()` returns the values. `Selection(list)` and `Selection(list, index)` still work, labels are then equal to the values. If the label list has a different size than the values, the labels are set to the values.
The file stores only the selected value: `{"selected":"high"}`. On load the options and labels of the application are kept. Old files with `{"selection":[...],"selected":"x"}` still load. If the saved value is unknown, the current selection is kept and a warning is logged.

### Translations
The UI texts are German. Call `installTranslator()` after creating the `QApplication` to show them in another language:
```cpp
AppSettings::installTranslator();                           // system language
AppSettings::installTranslator(QLocale(QLocale::English)); // fixed language
```
For a German locale the German texts are shown. If there is no translation for the locale, English is used and `installTranslator()` returns false.
The translations are embedded in the library, nothing has to be deployed.

To add a language:
1. Copy `core/translations/appsettings_en.ts` to `appsettings_<language>.ts` (e.g. `appsettings_fr.ts`) and set `language="fr"` in the `TS` tag.
2. Translate it, e.g. with Qt Linguist.
3. Add the file to `TS_FILES` in `core/CMakeLists.txt`.

After changing UI texts, update the `.ts` files with the `AppSettings_lupdate` target (it never runs during a normal build):
```
cmake --build build/x64-Debug --target AppSettings_lupdate
```

## Changelog

| Version | Date | Notes |
|---|---|---|
| [1.3.0](changelogs/1.3.0.md) | 2026-12-09 | Colour settings, descriptions, aligned rows, collapsible sections, custom group pages (GitHub #6–#10) |
| [1.2.0](changelogs/1.2.0.md) | 2026-12-01 | Stable save keys, `Selection` values, editor group selection, `saved()`/`cancelled()` signals, validator warnings (GitHub #1–#5) |
| [1.1.0](changelogs/1.1.0.md) | included in 1.2.0 | Key sequences, default values and reset, validation, editor filter, translations |
