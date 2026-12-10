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
The editor shows a colour button (opens `QColorDialog`), a text field for `#rrggbb` and a clear button. Their objectNames are `colour_button`, `colour_lineEdit` and `colour_clearButton` (for styling only; renaming them is safe).

### Opaque colours
```cpp
m_background.setColourAlpha(false); // default: true
```
The value, the default and loaded values are made opaque (alpha 255) and saved as `#rrggbb`. The colour dialog has no alpha channel, and a typed `#aarrggbb` is read as opaque.

### Placeholders
```cpp
m_accent.setPlaceholder(tr("Theme colour")); // empty (default) = the library's text
```
The editor shows the placeholder in an empty text or colour field. Pass a text translated by the application; it is read when the editor builds the row.

### Types are kept on load
```cpp
AppSettings::Setting m_count = AppSettings::Setting("Count", 5);
settings.load(); // m_count still holds an int, not a double
```
`load()` converts the stored value to the type of the setting's default value.
If that is not possible without losing data (e.g. `"abc"` for an int), the setting gets its default value, a warning is logged and `ISetting::loadFailed()` is emitted:
```cpp
connect(&m_count, &AppSettings::ISetting::loadFailed, this, [] { /* tell the user it was reset */ });
```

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
The filter field above the settings list shows only the settings whose name, description or saved value contains the typed text (case insensitive, surrounding spaces ignored). A section whose title matches shows all its rows.

To search all groups instead of only the shown page:
```cpp
editor.setFilterWholeTree(true); // default: false
```
Tree items of groups without a match are hidden (a parent stays if a child matches), and if the shown group has no match, the first matching group is selected. A group matches by its name, its rows, or a section title or row. Groups with a custom page match by their name only.

A custom page that keeps the filter field (`showFilter = true`) can filter itself:
```cpp
connect(&editor, &AppSettings::UI::UI_AppSettingsEditor::filterChanged, page, &ShortcutsPage::filter);
QString text = editor.filterText();  // trimmed, as the editor uses it
editor.setFilterText("zoom");        // filters and emits filterChanged
```
`filterChanged` is emitted once per change, after the editor filtered (and, with the whole-tree filter, after it selected another group).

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
m_intStyle.setSectionExpanded(true);   // starts open (default: collapsed)
```
A section has no node in the group tree. Its parent's page shows it as a collapsible header (objectName `section_<key>`, bold) with its rows beneath. A section shows its own settings only; root groups are always tree nodes.
All headers carry the property `sectionHeader=true`, so a style sheet can target them: `QToolButton[sectionHeader="true"] { color: #1a73e8; }`.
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

To react to the shown group:
```cpp
connect(&editor, &AppSettings::UI::UI_AppSettingsEditor::currentGroupChanged, this,
    [this](const QString& key) { m_resetButton->setEnabled(key == "shortcuts"); });
QString key = editor.currentGroupKey(); // or editor.currentGroup()
```
`currentGroupChanged` is emitted once per change after the group's rows or page are shown: on a tree click, `selectGroup()`, the first group when the editor opens, and when the whole-tree filter selects a match.

### Row hooks and footers
```cpp
connect(&editor, &AppSettings::UI::UI_AppSettingsEditor::rowCreated, this,
    [this](AppSettings::ISetting* setting, AppSettings::ISettingsWidget* row)
{
    auto* w = dynamic_cast<AppSettings::UI::SettingsWidget*>(row);
    if (setting != &m_folder || !w)
        return;
    auto* browse = new QPushButton("...", w);
    w->getLayout()->insertWidget(2, browse); // label, input, [browse], reset button
    connect(browse, &QPushButton::clicked, w, [w] { w->getInputWidget()->setValue(pickFolder()); });
});
editor.setGroupFooter(&m_shortcuts, new QPushButton(tr("Reset all shortcuts"))); // the editor owns it
```
`rowCreated` is emitted once per row when its page is first shown after the editor opened. To replace an input, hide `getInputWidget()` and put your own widget in the layout; write its value with `getInputWidget()->setValue()`, which is what Save stores.
A footer shows below the group's rows and sections and hides with its page. `setGroupFooter(group, nullptr)` gives it back to the caller.

`getInputWidget()->setValue()`, a row reset and "Reset group" replace the input field, so changes made to it are lost. Reapply them in `inputRebuilt`:
```cpp
connect(w, &AppSettings::UI::SettingsWidget::inputRebuilt, w, [w]
{
    w->getInputWidget()->field()->setObjectName("folder_lineEdit");
});
```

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
Calling `installTranslator()` again switches an open editor: its buttons, filter placeholder and row tooltips follow the new language.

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
| [1.5.0](changelogs/1.5.0.md) | 2026-12-10 | `currentGroupChanged`, `filterChanged`, `inputRebuilt` signals and getters; editor follows a language change (GitHub #18–#21) |
| [1.4.0](changelogs/1.4.0.md) | 2026-12-09 | Row hooks and group footers, whole-tree filter, section options, opaque colours, placeholders, type-safe load (GitHub #11–#17) |
| [1.3.0](changelogs/1.3.0.md) | 2026-12-09 | Colour settings, descriptions, aligned rows, collapsible sections, custom group pages (GitHub #6–#10) |
| [1.2.0](changelogs/1.2.0.md) | 2026-12-01 | Stable save keys, `Selection` values, editor group selection, `saved()`/`cancelled()` signals, validator warnings (GitHub #1–#5) |
| [1.1.0](changelogs/1.1.0.md) | included in 1.2.0 | Key sequences, default values and reset, validation, editor filter, translations |
