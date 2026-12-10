#pragma once

#include "AppSettings_base.h"

#include <QWidget>
#include <QVBoxLayout>
#include <QVariant>
#include <QPointer>
#include <QLineEdit>
#include <QKeySequenceEdit>


namespace AppSettings
{
	namespace UI
	{
        /// <summary>
        /// This widget is used to edit a QVariant
        /// It automaticly changes the input field, depending on the type of the QVariant
        /// A QKeySequence is edited with a QKeySequenceEdit and a clear button.
        /// </summary>
        class APP_SETTINGS_API DynamicInputWidget : public QWidget {
            Q_OBJECT

        public:
            DynamicInputWidget(QWidget* parent = nullptr);

            void setValue(const QVariant& value);
            QVariant getValue() const;

            /// <summary>
            /// Sets the placeholder of the text and colour fields. Empty = the library's default.
            /// Applies to the fields created by the next setValue().
            /// </summary>
            /// <param name="placeholder">Placeholder text, already translated by the caller</param>
            void setPlaceholder(const QString& placeholder);

            /// <summary>
            /// False: the colour dialog has no alpha channel and getValue() returns opaque colours.
            /// Applies to the fields created by the next setValue(). Default: true.
            /// </summary>
            /// <param name="allowed">False to force opaque colours</param>
            void setColourAlpha(bool allowed);

            /// <summary>
            /// Gets the current input field: the editor of the value, or the container of the
            /// key sequence / colour inputs. setValue() replaces it (see inputRebuilt()).
            /// </summary>
            /// <returns>The field, nullptr before the first setValue()</returns>
            QWidget* field() const;

        signals:
            void valueChanged();

            /// <summary>
            /// Emitted at the end of every setValue() (also by a reset), once the new input field exists.
            /// Widgets the application customised (object names, tooltips, event filters) were deleted:
            /// reapply the changes to field() here.
            /// </summary>
            void inputRebuilt();
        protected:
            void changeEvent(QEvent* event) override;

        private:
            void clearLayout();
            void retranslate();

            QVBoxLayout* m_layout;
            QVariant m_value;
            QString m_placeholder;
            bool m_colourAlpha = true;
            QPointer<QLineEdit> m_colourEdit;
            QPointer<QKeySequenceEdit> m_keyEdit;
        };
	}
}