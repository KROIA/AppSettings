#include "ui/SettingsWidget.h"
#include "ui/DynamicInputWidget.h"

namespace AppSettings
{
	namespace UI
	{
		SettingsWidget::SettingsWidget(QWidget* parent)
			: ISettingsWidget(parent)
			, m_setting(nullptr)
		{
			m_layout = new QHBoxLayout(this);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
			m_layout->setMargin(0);
#else
			m_layout->setContentsMargins(0, 0, 0, 0);
#endif
			setLayout(m_layout);
			m_inputWidget = new DynamicInputWidget(this);
			m_nameLabel = new QLabel(this);
			m_layout->addWidget(m_nameLabel);
			m_layout->addWidget(m_inputWidget);
			m_resetButton = createResetButton();
			m_layout->addWidget(m_resetButton);

			connect(m_inputWidget, &DynamicInputWidget::valueChanged, this, &SettingsWidget::valueChanged);
			connect(m_inputWidget, &DynamicInputWidget::inputRebuilt, this, &SettingsWidget::inputRebuilt);
		}

		SettingsWidget::~SettingsWidget()
		{

		}

		void SettingsWidget::setSetting(Setting* setting)
		{
			m_setting = setting;
			m_filterSetting = setting;
			if (m_setting)
			{
				m_nameLabel->setText(m_setting->getName());
				m_inputWidget->setPlaceholder(m_setting->getPlaceholder());
				m_inputWidget->setColourAlpha(m_setting->hasColourAlpha());
				m_inputWidget->setValue(m_setting->getValue());
				m_nameLabel->setToolTip(m_setting->getDescription());
				m_inputWidget->setToolTip(m_setting->getDescription());
				retranslate();
			}
			else
			{
				m_nameLabel->setText("NULL");
				m_inputWidget->setValue(QVariant());
			}
		}

		void SettingsWidget::retranslate()
		{
			if (!m_setting || !m_resetButton)
			{
				ISettingsWidget::retranslate();
				return;
			}
			m_resetButton->setToolTip(tr("Auf Standardwert zurücksetzen: %1").arg(m_setting->getDefaultValue().toString()));
		}

		void SettingsWidget::setInputMinimumWidth(int width)
		{
			m_layout->setStretchFactor(m_nameLabel, width > 0 ? 1 : 0);
			if (width > 0)
				m_inputWidget->setFixedWidth(width);
			else
			{
				m_inputWidget->setMinimumWidth(0);
				m_inputWidget->setMaximumWidth(QWIDGETSIZE_MAX);
			}
		}

		void SettingsWidget::saveSetting() 
		{
			if (!m_setting)
				return;
			m_setting->setValue(m_inputWidget->getValue());
		}

		void SettingsWidget::resetToDefault()
		{
			if (!m_setting)
				return;
			m_inputWidget->setValue(m_setting->getDefaultValue());
			emit valueChanged();
		}

		void SettingsWidget::onValueChanged()
		{
			if (!m_setting)
				return;
			m_hasChanges = (m_setting->getValue() != m_inputWidget->getValue());
		}
	}
}