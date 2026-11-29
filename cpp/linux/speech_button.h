#pragma once

#include "linux_settings.h"
#include "speech_dispatcher.h"
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextDocumentFragment>

inline QPushButton *speechButton(QPlainTextEdit *editor, QLabel *status, const QString &label,
                                 const QString &settingsFile = {}, bool translated = false) {
    auto *button = new QPushButton(label, status->parentWidget());
    auto *speech = new LinuxSpeechDispatcher(button);
    const auto refresh = [=] {
        const bool speaking = speech->isSpeaking();
        button->setText(speaking ? QStringLiteral("停止朗读") : label);
        button->setEnabled(speaking || !editor->toPlainText().trimmed().isEmpty());
    };
    QObject::connect(editor, &QPlainTextEdit::textChanged, button, refresh);
    QObject::connect(speech, &LinuxSpeechDispatcher::activeChanged, button, refresh);
    QObject::connect(button, &QPushButton::clicked, editor, [=] {
        if (speech->isSpeaking()) { speech->stop(); return; }
        const LinuxSettings settings(settingsFile);
        const auto cursor = editor->textCursor();
        const auto text = cursor.hasSelection() ? cursor.selection().toPlainText() : editor->toPlainText();
        if (!speech->speak(text, settings.speechVolume(), settings.speechRate(), settings.speechVoice(translated)))
            status->setText(QStringLiteral("无法朗读：%1").arg(speech->error()));
    });
    refresh();
    return button;
}
