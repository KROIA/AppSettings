#include "ui/UI_AppSettingsEditor.h"
#include "ui_UI_AppSettingsEditor.h"
#include "SettingsGroup.h"
#include "Setting.h"
#include "MapSetting.h"
#include "ListSetting.h"

#include "ui/SettingsWidget.h"
#include "ui/MapSettingsWidget.h"
#include "ui/ListSettingsWidget.h"

#include "ApplicationSettings.h"

#include "Utilities.h"

#include <QMessageBox>
#include <QCloseEvent>
#include <QSignalBlocker>
#include <algorithm>
#include <functional>

namespace AppSettings
{
	namespace UI
	{
		UI_AppSettingsEditor::UI_AppSettingsEditor(QWidget* parent)
			: QWidget(parent)
			, ui(new Ui::UI_AppSettingsEditor)
		{
			ui->setupUi(this);
			m_treeWidget = ui->group_treeWidget;
			m_scrollArea = ui->scrollArea;

			QWidget* central = new QWidget;
			QVBoxLayout* layout = new QVBoxLayout(central);
			central->setLayout(layout);
			m_scrollArea->setWidget(central);
			m_scrollArea->setWidgetResizable(true);

			// Not inside applyFilter(): it runs again for section toggles and nested group switches
			connect(ui->filter_lineEdit, &QLineEdit::textChanged, this, [this]
				{
					applyFilter();
					emit filterChanged(filterText());
				});
			connect(m_treeWidget, &QTreeWidget::currentItemChanged, this, &UI_AppSettingsEditor::onTreeWidgetSelecionChanged);
		}

		UI_AppSettingsEditor::~UI_AppSettingsEditor()
		{
		}


		void UI_AppSettingsEditor::onTreeWidgetSelecionChanged(QTreeWidgetItem* current, QTreeWidgetItem* previous)
		{
			AS_UNUSED(previous);
			for (size_t i = 0; i < m_treeItems.size(); ++i)
			{
				if (m_treeItems[i].widgetItem == current)
				{
					showSettingsGroup(m_treeItems[i].settingsGroup);
					return;
				}
			}
		}

		void UI_AppSettingsEditor::setGroups(const std::vector<SettingsGroup*>& groups)
		{
			m_groups = groups;
			if (isVisible())
				applySettingGroupsToUI();
		}

		const std::vector<SettingsGroup*>& UI_AppSettingsEditor::getGroups() const
		{
			return m_groups;
		}

		std::vector<SettingsGroup*> UI_AppSettingsEditor::getEffectiveGroups() const
		{
			return m_groups.empty() ? SettingsGroup::getRootGroups() : m_groups;
		}

		std::vector<ApplicationSettings*> UI_AppSettingsEditor::getOwners(const std::vector<SettingsGroup*>& groups)
		{
			std::vector<ApplicationSettings*> owners;
			for (ApplicationSettings* instance : ApplicationSettings::getInstances())
			{
				for (SettingsGroup* group : groups)
				{
					if (std::find(instance->m_groups.begin(), instance->m_groups.end(), group) != instance->m_groups.end())
					{
						owners.push_back(instance);
						break;
					}
				}
			}
			return owners;
		}

		void UI_AppSettingsEditor::setInputMinimumWidth(int width)
		{
			m_inputMinimumWidth = std::max(0, width);
			for (const auto& it : m_listViewWidgets)
			{
				for (const auto& widget : it.second)
				{
					if (SettingsWidget* w = dynamic_cast<SettingsWidget*>(widget.get()))
						w->setInputMinimumWidth(m_inputMinimumWidth);
				}
			}
		}

		void UI_AppSettingsEditor::setGroupPage(SettingsGroup* group, QWidget* page, bool showFilter)
		{
			if (!group)
				return;
			auto it = m_groupPages.find(group);
			if (it != m_groupPages.end())
			{
				if (it->second.page)
				{
					ui->settingsLayout->removeWidget(it->second.page);
					it->second.page->hide();
					if (it->second.page != page)
						it->second.page->setParent(nullptr);
				}
				m_groupPages.erase(it);
			}
			if (page)
			{
				m_groupPages[group] = { page, showFilter };
				ui->settingsLayout->addWidget(page);
				page->hide();
			}
			if (m_currentVisibleGroup == group)
			{
				// Show the group again with the new page (or its rows)
				showSettingsGroup(group);
			}
		}

		void UI_AppSettingsEditor::setGroupFooter(SettingsGroup* group, QWidget* footer)
		{
			if (!group)
				return;
			QPointer<QWidget>& slot = m_groupFooters[group];
			if (slot && slot != footer)
			{
				m_scrollArea->widget()->layout()->removeWidget(slot);
				slot->hide();
				slot->setParent(nullptr);
			}
			slot = footer;
			if (footer)
			{
				footer->setParent(m_scrollArea->widget());
				footer->hide();
			}
			if (m_currentVisibleGroup == group)
				showSettingsGroup(group);
		}

		bool UI_AppSettingsEditor::hasGroupPage(const SettingsGroup* group) const
		{
			const auto it = m_groupPages.find(const_cast<SettingsGroup*>(group));
			return it != m_groupPages.end() && it->second.page;
		}

		bool UI_AppSettingsEditor::selectGroup(const SettingsGroup* group)
		{
			for (const TreeItem& item : m_treeItems)
			{
				if (item.settingsGroup == group)
				{
					m_treeWidget->setCurrentItem(item.widgetItem);
					return true;
				}
			}
			return false;
		}

		bool UI_AppSettingsEditor::selectGroup(const QString& key)
		{
			for (const TreeItem& item : m_treeItems)
			{
				if (item.settingsGroup->getKey() == key)
					return selectGroup(item.settingsGroup);
			}
			return false;
		}

		SettingsGroup* UI_AppSettingsEditor::currentGroup() const
		{
			return m_currentVisibleGroup;
		}

		QString UI_AppSettingsEditor::currentGroupKey() const
		{
			return m_currentVisibleGroup ? m_currentVisibleGroup->getKey() : QString();
		}

		int UI_AppSettingsEditor::getInputMinimumWidth() const
		{
			return m_inputMinimumWidth;
		}

		void UI_AppSettingsEditor::closeEvent(QCloseEvent* event)
		{
			// Save and Cancel hide the window without a close event, so this is the window's own close button
			QWidget::closeEvent(event);
			if (event->isAccepted() && isVisible())
				emit cancelled();
		}

		void UI_AppSettingsEditor::showMessage(const QString& message, bool isError)
		{
			if (isError)
				QMessageBox::warning(this, tr("Ungültige Einstellungen"), message);
			else
				QMessageBox::information(this, tr("Hinweis"), message);
		}

		void UI_AppSettingsEditor::changeEvent(QEvent* event)
		{
			QWidget::changeEvent(event);
			if (event->type() == QEvent::LanguageChange)
				ui->retranslateUi(this);
		}

		void UI_AppSettingsEditor::closeWindow()
		{
			hide();
			m_listViewWidgets.clear();
			m_sectionHeaders.clear();
			m_currentVisibleGroup = nullptr;
		}

		void UI_AppSettingsEditor::showEvent(QShowEvent* event)
		{
			QWidget::showEvent(event);
			applySettingGroupsToUI();
			
		}
		void UI_AppSettingsEditor::applySettingGroupsToUI()
		{
			m_treeWidget->clear();
			m_treeItems.clear();

			m_listViewWidgets.clear();
			m_sectionHeaders.clear();
			m_currentVisibleGroup = nullptr;

			const std::vector<SettingsGroup*> groups = getEffectiveGroups();
			for (size_t i = 0; i < groups.size(); ++i)
			{
				QTreeWidgetItem* settingGroupElement = new QTreeWidgetItem(m_treeWidget);
				settingGroupElement->setText(0, groups[i]->getName());
				settingGroupElement->setData(0, Qt::UserRole, groups[i]->getKey());
				settingGroupElement->setExpanded(true);
				TreeItem item;
				item.widgetItem = settingGroupElement;
				item.settingsGroup = groups[i];
				m_treeItems.push_back(item);
				
				addTreeWidgetRecursive(settingGroupElement, groups[i]->getGroups());
			}
			if (m_treeItems.size() > 0)
			{
				m_treeItems[0].widgetItem->setSelected(true);
				showSettingsGroup(m_treeItems[0].settingsGroup);
			}

		}
		std::vector<SettingsGroup*> UI_AppSettingsEditor::getSections(const SettingsGroup* group)
		{
			std::vector<SettingsGroup*> sections;
			for (SettingsGroup* child : group->getGroups())
			{
				if (child->isDisplayedAsSection())
					sections.push_back(child);
			}
			return sections;
		}

		const std::vector<std::shared_ptr<ISettingsWidget>>& UI_AppSettingsEditor::getRows(SettingsGroup* group)
		{
			auto it = m_listViewWidgets.find(group);
			if (it != m_listViewWidgets.end())
				return it->second;
			std::vector<std::shared_ptr<ISettingsWidget>>& rows = m_listViewWidgets[group];
			for (ISetting* setting : group->getSettings())
			{
				if (ISettingsWidget* w = createSettingsWidget(setting))
				{
					rows.push_back(std::shared_ptr<ISettingsWidget>(w));
					emit rowCreated(setting, w);
				}
			}
			return rows;
		}

		QToolButton* UI_AppSettingsEditor::getSectionHeader(SettingsGroup* section)
		{
			std::shared_ptr<QToolButton>& header = m_sectionHeaders[section];
			if (!header)
			{
				header = std::make_shared<QToolButton>();
				header->setObjectName("section_" + section->getKey());
				// Style sheet hook for all headers: QToolButton[sectionHeader="true"]
				header->setProperty("sectionHeader", true);
				QFont font = header->font();
				font.setBold(true);
				header->setFont(font);
				// "&" would be a mnemonic
				header->setText(QString(section->getName()).replace("&", "&&"));
				header->setCheckable(true);
				header->setAutoRaise(true);
				header->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
				header->setChecked(section->isSectionExpanded());
				header->setArrowType(header->isChecked() ? Qt::DownArrow : Qt::RightArrow);
				QToolButton* button = header.get();
				connect(button, &QToolButton::toggled, this, [this, button](bool expanded)
					{
						button->setArrowType(expanded ? Qt::DownArrow : Qt::RightArrow);
						applyFilter();
					});
			}
			return header.get();
		}

		void UI_AppSettingsEditor::showSettingsGroup(SettingsGroup* group)
		{
			if (!group)
				return;
			SettingsGroup* const previous = m_currentVisibleGroup;
			// After the rows or page are shown and filtered. Not if a nested call (the whole-tree
			// filter selecting another group) switched the group meanwhile: that call emitted it.
			auto notify = [this, previous, group]
				{
					if (group != previous && m_currentVisibleGroup == group)
						emit currentGroupChanged(group->getKey());
				};
			QLayout* layout = m_scrollArea->widget()->layout();
			auto take = [layout](QWidget* w)
				{
					layout->removeWidget(w);
					w->hide();
				};
			auto put = [layout](QWidget* w)
				{
					layout->addWidget(w);
					w->show();
				};

			// Custom pages replace the row list while their group is shown
			for (const auto& it : m_groupPages)
			{
				if (it.second.page)
					it.second.page->hide();
			}
			for (const auto& it : m_groupFooters)
			{
				if (it.second)
					take(it.second);
			}
			const auto page = m_groupPages.find(group);
			const bool hasPage = page != m_groupPages.end() && page->second.page;
			m_scrollArea->setVisible(!hasPage);
			ui->filter_lineEdit->setVisible(!hasPage || page->second.showFilter);

			if (m_currentVisibleGroup)
			{
				// Remove the rows and section headers of the previous page from the layout.
				// Only existing widgets: a group shown as custom page has none.
				auto takeRows = [this, &take](SettingsGroup* g)
					{
						const auto rows = m_listViewWidgets.find(g);
						if (rows != m_listViewWidgets.end())
						{
							for (const auto& w : rows->second)
								take(w.get());
						}
					};
				takeRows(m_currentVisibleGroup);
				for (SettingsGroup* section : getSections(m_currentVisibleGroup))
				{
					const auto header = m_sectionHeaders.find(section);
					if (header != m_sectionHeaders.end())
						take(header->second.get());
					takeRows(section);
				}
			}
			delete m_spacer;
			m_spacer = nullptr;
			if (hasPage)
			{
				page->second.page->show();
				m_currentVisibleGroup = group;
				notify();
				return;
			}

			for (const auto& w : getRows(group))
				put(w.get());
			for (SettingsGroup* section : getSections(group))
			{
				put(getSectionHeader(section));
				for (const auto& w : getRows(section))
				{
					w->setContentsMargins(20, 0, 0, 0);
					put(w.get());
				}
			}
			const auto footer = m_groupFooters.find(group);
			if (footer != m_groupFooters.end() && footer->second)
				put(footer->second);

			m_spacer = new QWidget(this);
			m_spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
			layout->addWidget(m_spacer);
			m_currentVisibleGroup = group;
			applyFilter();
			notify();
		}
		ISettingsWidget* UI_AppSettingsEditor::createSettingsWidget(ISetting* setting)
		{
			if (Setting* s = dynamic_cast<Setting*>(setting))
			{
				UI::SettingsWidget* widget = new UI::SettingsWidget();
				widget->setSetting(s);
				widget->setInputMinimumWidth(m_inputMinimumWidth);
				return widget;
			}
			else if (MapSetting* ms = dynamic_cast<MapSetting*>(setting))
			{
				UI::MapSettingsWidget* widget = new UI::MapSettingsWidget();
				widget->setSetting(ms);
				return widget;
			}else if(ListSetting *ls = dynamic_cast<ListSetting*>(setting))
			{
				UI::ListSettingsWidget* widget = new UI::ListSettingsWidget();
				widget->setSetting(ls);
				return widget;
			}
			return nullptr;
		}

		void UI_AppSettingsEditor::addTreeWidgetRecursive(QTreeWidgetItem* parent, std::vector<SettingsGroup*> groups)
		{
			for (size_t i = 0; i < groups.size(); ++i)
			{
				if (groups[i]->isDisplayedAsSection())
					continue;
				QTreeWidgetItem* settingGroupElement = new QTreeWidgetItem(parent);
				settingGroupElement->setText(0, groups[i]->getName());
				settingGroupElement->setData(0, Qt::UserRole, groups[i]->getKey());
				settingGroupElement->setExpanded(true);
				TreeItem item;
				item.widgetItem = settingGroupElement;
				item.settingsGroup = groups[i];
				m_treeItems.push_back(item);
				addTreeWidgetRecursive(settingGroupElement, groups[i]->getGroups());
			}
		}


		void UI_AppSettingsEditor::on_save_pushButton_clicked()
		{
			// Validate the edited values before anything is saved:
			// apply them with blocked signals, run the validators, then restore the old values.
			std::vector<ISetting*> touched;
			std::vector<std::function<void()>> restore;
			for (auto& it : m_listViewWidgets)
			{
				for (const auto& widget : it.second)
				{
					if (SettingsWidget* w = dynamic_cast<SettingsWidget*>(widget.get()))
					{
						if (Setting* s = w->getSetting())
						{
							touched.push_back(s);
							restore.push_back([s, old = s->getValue()] { s->setValue(old); });
						}
					}
					else if (ListSettingsWidget* lw = dynamic_cast<ListSettingsWidget*>(widget.get()))
					{
						if (ListSetting* s = lw->getSetting())
						{
							touched.push_back(s);
							restore.push_back([s, old = s->getData()] { s->setData(old); });
						}
					}
					else if (MapSettingsWidget* mw = dynamic_cast<MapSettingsWidget*>(widget.get()))
					{
						if (MapSetting* s = mw->getSetting())
						{
							touched.push_back(s);
							restore.push_back([s, old = s->getMap()] { s->setMap(old); });
						}
					}
				}
			}

			QString message;
			QString warnings;
			{
				std::vector<QSignalBlocker> blockers;
				blockers.reserve(touched.size());
				for (ISetting* s : touched)
					blockers.emplace_back(s);

				for (auto& it : m_listViewWidgets)
				{
					for (const auto& widget : it.second)
						widget->saveSetting();
				}
				for (const SettingsGroup* group : getEffectiveGroups())
				{
					message = group->validate();
					if (!message.isEmpty())
						break;
					const QString groupWarnings = group->validateWarnings();
					if (!groupWarnings.isEmpty())
						warnings += (warnings.isEmpty() ? "" : "\n") + groupWarnings;
				}
				for (const auto& r : restore)
					r();
			}
			if (!message.isEmpty())
			{
				showMessage(message, true);
				return;
			}
			if (!warnings.isEmpty())
				showMessage(warnings, false);

			for(auto& it : m_listViewWidgets)
			{
				for (size_t i = 0; i < it.second.size(); ++i)
				{
					it.second[i]->saveSetting();
				}
			}
			for (const ApplicationSettings* owner : getOwners(getEffectiveGroups()))
				owner->save();
			closeWindow();
			emit saved();
		}
		void UI_AppSettingsEditor::on_cancel_pushButton_clicked()
		{
			closeWindow();
			emit cancelled();
		}
		void UI_AppSettingsEditor::applyFilter()
		{
			// Hides the rows of the shown page which don't match the filter text.
			// Sections are searched even when collapsed: a section with a match expands,
			// one without a match is hidden while a filter is set.
			// A section whose title matches shows all its rows.
			const QString text = filterText();
			if (filterTree(text))
				return; // another group was selected, its page was filtered
			if (!m_currentVisibleGroup || hasGroupPage(m_currentVisibleGroup))
				return;
			for (const auto& widget : getRows(m_currentVisibleGroup))
				widget->setVisible(widget->matchesFilter(text));
			for (SettingsGroup* section : getSections(m_currentVisibleGroup))
			{
				const auto& rows = getRows(section);
				const bool titleMatch = !text.isEmpty() && section->getName().contains(text, Qt::CaseInsensitive);
				const bool match = titleMatch || std::any_of(rows.begin(), rows.end(),
					[&text](const std::shared_ptr<ISettingsWidget>& w) { return w->matchesFilter(text); });
				QToolButton* header = getSectionHeader(section);
				if (!text.isEmpty() && match && !header->isChecked())
				{
					header->setChecked(true); // calls applyFilter() again
					return;
				}
				header->setVisible(text.isEmpty() || match);
				for (const auto& widget : rows)
					widget->setVisible(header->isChecked() && (titleMatch || widget->matchesFilter(text)));
			}
		}

		bool UI_AppSettingsEditor::groupMatchesFilter(SettingsGroup* group, const QString& text)
		{
			if (text.isEmpty() || group->getName().contains(text, Qt::CaseInsensitive))
				return true;
			if (hasGroupPage(group))
				return false; // a custom page can't be searched
			auto anyRow = [this, &text](SettingsGroup* g)
				{
					const auto& rows = getRows(g);
					return std::any_of(rows.begin(), rows.end(),
						[&text](const std::shared_ptr<ISettingsWidget>& w) { return w->matchesFilter(text); });
				};
			if (anyRow(group))
				return true;
			for (SettingsGroup* section : getSections(group))
			{
				if (section->getName().contains(text, Qt::CaseInsensitive) || anyRow(section))
					return true;
			}
			return false;
		}

		bool UI_AppSettingsEditor::filterTree(const QString& text)
		{
			// m_treeItems is in tree order (parents first): a match unhides its parents
			const QTreeWidgetItem* firstMatch = nullptr;
			bool currentMatches = false;
			for (const TreeItem& item : m_treeItems)
			{
				const bool match = !m_filterWholeTree || groupMatchesFilter(item.settingsGroup, text);
				item.widgetItem->setHidden(!match);
				if (!match)
					continue;
				for (QTreeWidgetItem* parent = item.widgetItem->parent(); parent; parent = parent->parent())
					parent->setHidden(false);
				if (!firstMatch)
					firstMatch = item.widgetItem;
				currentMatches |= item.settingsGroup == m_currentVisibleGroup;
			}
			if (!m_filterWholeTree || text.isEmpty() || currentMatches || !firstMatch)
				return false;
			m_treeWidget->setCurrentItem(const_cast<QTreeWidgetItem*>(firstMatch)); // shows and filters its page
			return true;
		}

		void UI_AppSettingsEditor::setFilterWholeTree(bool wholeTree)
		{
			m_filterWholeTree = wholeTree;
			applyFilter();
		}

		bool UI_AppSettingsEditor::isFilterWholeTree() const
		{
			return m_filterWholeTree;
		}

		QString UI_AppSettingsEditor::filterText() const
		{
			return ui->filter_lineEdit->text().trimmed();
		}

		void UI_AppSettingsEditor::setFilterText(const QString& text)
		{
			ui->filter_lineEdit->setText(text);
		}
		void UI_AppSettingsEditor::on_resetGroup_pushButton_clicked()
		{
			// Only the displayed values change. Save applies them, Cancel discards them.
			if (!m_currentVisibleGroup || hasGroupPage(m_currentVisibleGroup))
				return;
			for (const auto& widget : getRows(m_currentVisibleGroup))
				widget->resetToDefault();
			for (SettingsGroup* section : getSections(m_currentVisibleGroup))
			{
				for (const auto& widget : getRows(section))
					widget->resetToDefault();
			}
		}
	}
}