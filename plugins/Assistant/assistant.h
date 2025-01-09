/*
 * Copyright (C) 2024  Lorenzo Torracchi
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; version 3.
 *
 * yumi is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef ASSISTANT_H
#define ASSISTANT_H

#include <QObject>
#include <QAudioInput>
#include <QByteArray>
#include <QPointer>

#include "whisper.h"

class Assistant: public QObject {
    Q_OBJECT

public:
    Assistant();
    ~Assistant();

    Q_INVOKABLE QString transcribe();
    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();

private:
    QPointer<QAudioInput> m_audioInput;
    QByteArray m_audioData;
    struct whisper_context* ctx;
};

#endif
