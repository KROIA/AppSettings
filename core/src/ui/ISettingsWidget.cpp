#include "ui/ISettingsWidget.h"
#include <QEvent>

namespace AppSettings
{
	QToolButton* ISettingsWidget::createResetButton()
	{
		QToolButton* button = new QToolButton(this);
		button->setIcon(style()->standardIcon(QStyle::SP_BrowserReload));
		m_resetButton = button;
		retranslate();
		connect(button, &QToolButton::clicked, this, &ISettingsWidget::resetToDefault);
		return button;
	}

	void ISettingsWidget::retranslate()
	{
		if (m_resetButton)
			m_resetButton->setToolTip(tr("Auf Standardwert zurücksetzen"));
	}

	void ISettingsWidget::changeEvent(QEvent* event)
	{
		QWidget::changeEvent(event);
		if (event->type() == QEvent::LanguageChange)
			retranslate();
	}
}
