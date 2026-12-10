#pragma once

#include "AppSettings_base.h"

#include <QLabel>
#include <QHBoxLayout>

#include "Setting.h"
#include "ISettingsWidget.h"



namespace AppSettings
{
	
	namespace UI
	{
		class DynamicInputWidget;
		class APP_SETTINGS_API SettingsWidget : public ISettingsWidget
		{
			Q_OBJECT

		public:
			SettingsWidget(QWidget* parent = nullptr);
			~SettingsWidget();

			void setSetting(Setting* setting);
			Setting* getSetting() const{ return m_setting;}

			/// <summary>
			/// Lines up the row: if width > 0, the label takes the free space and the input gets this width,
			/// right-aligned with the reset button. 0 restores the default layout.
			/// </summary>
			/// <param name="width">Width of the input in pixels, 0 for the default layout</param>
			void setInputMinimumWidth(int width);

			/// <summary>
			/// Gets the input of the row. Its value is what saveSetting() stores.
			/// </summary>
			/// <returns>The input widget</returns>
			DynamicInputWidget* getInputWidget() const { return m_inputWidget; }

			/// <summary>
			/// Gets the row's layout: name label, input, reset button. Insert own widgets here,
			/// e.g. a folder button after the input (index 2).
			/// </summary>
			/// <returns>The row's layout</returns>
			QHBoxLayout* getLayout() const { return m_layout; }

		signals:
			void valueChanged();

			/// <summary>
			/// Forwards DynamicInputWidget::inputRebuilt() of getInputWidget(): the input field was
			/// replaced (reset, "Reset group", setValue()). Connect it in the editor's rowCreated handler.
			/// </summary>
			void inputRebuilt();

		public slots:
			void saveSetting() override;

			/// <summary>
			/// Shows the default value of the setting in the input field.
			/// The setting itself only changes when saveSetting() is called.
			/// </summary>
			void resetToDefault() override;

		protected:
			/// <summary>
			/// Reset tooltip with the default value of the setting.
			/// </summary>
			void retranslate() override;

		private slots:
			void onValueChanged();

		private:
			Setting* m_setting;

			QHBoxLayout* m_layout;
			QLabel *m_nameLabel;
			DynamicInputWidget *m_inputWidget;
			bool m_hasChanges = false;
			

		};
	}
}